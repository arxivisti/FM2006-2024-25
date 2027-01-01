// ============================================================================
// perf_speedup_mod.h — v32–v43 Engine Speedup Suite & Startup/Runtime Profiler
//
// 1. Direct mimalloc fast-path for VC2003 operator new (0x00C4E070, 5,035 callers)
//    and CRT free (0x00D7E088, 12,688 callers via 0x00C4E060), bypassing VC2003
//    __SEH_prolog/__SEH_epilog and _lock(4) while keeping 100% foreign-pointer safety.
//    Kill-switch: [Speedup] direct_alloc=0 or FM2006_NO_DIRECT_ALLOC=1.
//
// 2. Lock-free 8,192-slot direct-mapped RTTI cache for __RTDynamicCast (0x00D7ED5D,
//    1,730 call sites). Caches immutable (vtable, src_type, dst_type) -> byte delta
//    (or miss) strictly for non-virtual-base classes ((chd->attributes & 2) == 0)
//    on the main thread. Eliminates SEH frames + RTTI descriptor walks + strcmp.
//    Kill-switch: [Speedup] rtti_cache=0 or FM2006_NO_RTTI_CACHE=1.
//
// 3. v36–v43 DB RAM-Cache, Persistent Mmap & Zero-Syscall Fast-Open for FILE_STREAM:
//    - First open of pl_hist*.dat maps file read-only into persistent g_mmap_cache
//      and records exact parsed FILE_STREAM header metadata.
//    - All subsequent main-thread binary-read opens (106k+ per season!) bypass
//      CreateFileW / fread / malloc(4096) / CloseHandle / memset(4096) completely!
//    Kill-switch: [Speedup] mmap_fast_open=0 or FM2006_NO_MMAP_FAST_OPEN=1.
//
// 4. v36 Fast Inline Primitive Stream Readers (0x00C59420/430/460/490/6E0).
//
// 5. v43 Hot Engine Function Fast-Paths (from full-season live EIP profile):
//    - PLAYER::get_attribute (0x00A3CB50, HOT #5: 5-10% weekly CPU): 256-entry LUT
//      replacing 6x redundant calls + 4x x87 fnstcw/fldcw pipeline flushes.
//    - PERSON::get_club_contract (0x00A537E0, HOT #3+#4: 10-14% weekly CPU): direct
//      TINY_ARRAY data indexing + single contract->get_type() call.
//    - STRING_POOL::intern (0x00C5AEA0, HOT #2 startup: 5.5%): inlined hash + fast
//      1st-char reject + memcmp/memcpy.
//    Kill-switches: [Speedup] fast_player_attr / fast_contract_lookup / fast_string_intern.
//
// 6. v36 Startup / New Game Phase Profiler + High-Resolution (40 Hz) Top-10 EIP Sampler.
// ============================================================================
#pragma once
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>
#include <emmintrin.h>

static bool g_speedup_rtti_cache      = true;
static bool g_speedup_direct_alloc    = true;
static bool g_speedup_eip_sampler     = true;
static bool g_speedup_db_ram_cache    = true;
static bool g_speedup_db_mmap_cache   = true;
static bool g_speedup_mmap_fast_open  = true;
static bool g_speedup_fast_stream     = true;
static bool g_speedup_fast_player_attr       = true;
static bool g_speedup_fast_attr_weighted     = true;
static bool g_speedup_fast_player_pos_get    = true;
static bool g_speedup_fast_plays_position    = true;
static bool g_speedup_fast_transfer_elig     = true;
static bool g_speedup_fast_contract          = true;
static bool g_speedup_fast_person_club       = true;
static bool g_speedup_fast_intern            = true;
static bool g_speedup_fast_special_folder    = true;
static bool g_speedup_fast_foreign_check     = true;
static bool g_speedup_fast_ai_transfer_scan  = true;
static bool g_speedup_fast_ai_bucket_index   = true;
static bool g_speedup_fast_save_read         = true;
static bool g_speedup_fast_find_files        = true;
static bool g_speedup_fast_string_ops        = true;
static bool g_speedup_fast_person_foreign    = true;
static bool g_speedup_fast_club_wants_player = true;
static bool g_speedup_fast_intern_index      = true;
static bool g_speedup_fast_sym_map           = true;
static bool g_speedup_fast_club_wants_person = true;
static bool g_speedup_fast_cmt_ramdisk       = true;
static bool g_speedup_fast_cmt_read_ramdisk  = true;
static bool g_speedup_fast_large_db_mmap     = true;
static bool g_speedup_fast_2d_blit_sse2      = true;
static bool g_speedup_fast_ai_club_helpers   = true;
static bool g_speedup_fast_ai_eval_helpers   = true;
static bool g_speedup_fast_staff_bucket_index = true;
static bool g_speedup_startup_profile        = true;

// ---- Telemetry counters (v50: non-volatile on hot single-thread paths to eliminate billions of forced RMW flushes) ----
static uint64_t g_stat_direct_new            = 0; // main thread only (match threads allocate too: a shared counter would be contended)
static uint64_t g_stat_direct_free           = 0; // main thread only
static uint64_t g_stat_rtti_calls            = 0;
static uint64_t g_stat_rtti_hits             = 0;
static uint64_t g_stat_rtti_misses           = 0;

static uint64_t g_stat_ram_bytes_read        = 0;
static uint64_t g_stat_ram_refills           = 0;
static uint64_t g_stat_ram_seeks             = 0;
static uint64_t g_stat_fast_prim_reads       = 0;
static uint32_t g_stat_ram_files_full        = 0;
static uint32_t g_stat_ram_files_win         = 0;
static uint32_t g_stat_mmap_maps             = 0;
static uint32_t g_stat_mmap_hits             = 0;
static uint64_t g_stat_mmap_fast_opens       = 0;
static uint32_t g_stat_mmap_vopen_diag       = 0;
static uint64_t g_stat_fast_attr_hits        = 0;
static uint64_t g_stat_fast_attr_weighted    = 0;
static uint64_t g_stat_fast_plays_pos_hits   = 0;
static uint64_t g_stat_fast_xfer_elig_hits   = 0;
static uint64_t g_stat_fast_contract_hits    = 0;
static uint64_t g_stat_fast_person_club_hits = 0;
static uint64_t g_stat_fast_intern_hits      = 0;
static uint64_t g_stat_fast_sfolder_hits     = 0;
static uint64_t g_stat_fast_sfolder_misses   = 0;
static uint64_t g_stat_fast_foreign_hits     = 0;
static uint64_t g_stat_fast_ai_loop1_skips   = 0;
static uint64_t g_stat_fast_ai_loop2_skips   = 0;
static uint32_t g_stat_save_stream_attaches  = 0;
static uint32_t g_stat_fast_find_ex_calls    = 0;
static uint32_t g_stat_fast_dir_skips        = 0;
static uint64_t g_stat_fast_streq_hits       = 0;
static uint64_t g_stat_fast_pforeign_hits    = 0;
static uint64_t g_stat_fast_cwants_hits      = 0;
static uint64_t g_stat_fast_setdate_hits     = 0;
static uint64_t g_stat_fast_intern_idx_hits  = 0;
static uint64_t g_stat_fast_intern_idx_ins   = 0;
static uint64_t g_stat_fast_sym_map_hits     = 0;
static uint64_t g_stat_fast_sym_map_ins      = 0;
static uint64_t g_stat_fast_cperson_hits     = 0;
static uint64_t g_stat_fast_loop2_club_skips = 0;
static uint64_t g_stat_cmt_vopens            = 0;
static uint64_t g_stat_cmt_rb_vopens         = 0;
static uint64_t g_stat_cmt_rw_ops            = 0;
static uint64_t g_stat_cmt_flushes           = 0;
static uint64_t g_stat_cmt_spills            = 0;
static uint32_t g_stat_cmt_rpb_pair_removed  = 0;
static uint32_t g_stat_cmt_neg_seek_blocked  = 0;
static uint32_t g_cmt_test_max_file_bytes_override = 0u; // 0 = use CMT_RAMDISK_MAX_FILE_BYTES (unit test only)
static uint64_t g_stat_fast_2d_blit_calls    = 0;
static uint64_t g_stat_fast_ai_helper_hits   = 0;
static uint64_t g_stat_bkt_builds            = 0;
static uint64_t g_stat_bkt_skips             = 0;
static uint64_t g_stat_bkt_qhits             = 0;
static uint32_t g_stat_bkt_entries           = 0;
static uint64_t g_stat_staff_builds          = 0;
static uint64_t g_stat_staff_skips           = 0;
static uint32_t g_stat_staff_entries         = 0;
static uint64_t g_stat_fast_eval_hits        = 0;
static bool     g_in_new_game_preseason      = false;
static uint64_t g_stat_ram_cur_bytes         = 0;
static uint64_t g_stat_ram_peak_bytes        = 0;
static uint64_t g_stat_mmap_cur_bytes        = 0;

// Fast x86 TEB TID read (fs:[0x24] = ClientId.UniqueThread, ~0.3 ns, no Win32 call)
static inline DWORD perf_fast_tid() {
    DWORD tid;
    __asm__ __volatile__("movl %%fs:0x24, %0" : "=r"(tid));
    return tid;
}

static uint64_t perf_qpc_now() {
    LARGE_INTEGER li;
    QueryPerformanceCounter(&li);
    return static_cast<uint64_t>(li.QuadPart);
}

static double perf_qpc_ms(uint64_t ticks) {
    static double inv_ms = 0.0;
    if (inv_ms == 0.0) {
        LARGE_INTEGER freq;
        QueryPerformanceFrequency(&freq);
        inv_ms = freq.QuadPart ? (1000.0 / static_cast<double>(freq.QuadPart)) : 0.0;
    }
    return static_cast<double>(ticks) * inv_ms;
}

static void perf_read_ini_flags() {
    char ini[MAX_PATH] = {};
    HMODULE self = nullptr;
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       reinterpret_cast<LPCSTR>(&perf_read_ini_flags), &self);
    if (self && GetModuleFileNameA(self, ini, MAX_PATH) > 0) {
        char* sl = strrchr(ini, '\\');
        if (sl) {
            strcpy(sl + 1, "fm2006_speedup.ini");
            g_speedup_rtti_cache         = GetPrivateProfileIntA("Speedup", "rtti_cache",         1, ini) != 0;
            g_speedup_direct_alloc       = GetPrivateProfileIntA("Speedup", "direct_alloc",       1, ini) != 0;
            g_speedup_lockfree_uid       = GetPrivateProfileIntA("Speedup", "lockfree_uid",       1, ini) != 0;
            g_speedup_adaptive_uid_cache = GetPrivateProfileIntA("Speedup", "adaptive_uid_cache", 1, ini) != 0;
            g_speedup_eip_sampler        = GetPrivateProfileIntA("Speedup", "eip_sampler",        1, ini) != 0;
            g_speedup_db_ram_cache       = GetPrivateProfileIntA("Speedup", "db_ram_cache",         1, ini) != 0;
            g_speedup_db_mmap_cache      = GetPrivateProfileIntA("Speedup", "db_mmap_cache",        1, ini) != 0;
            g_speedup_mmap_fast_open     = GetPrivateProfileIntA("Speedup", "mmap_fast_open",       1, ini) != 0;
            g_speedup_fast_stream        = GetPrivateProfileIntA("Speedup", "fast_stream_read",     1, ini) != 0;
            g_speedup_fast_player_attr   = GetPrivateProfileIntA("Speedup", "fast_player_attr",          1, ini) != 0;
            g_speedup_fast_attr_weighted = GetPrivateProfileIntA("Speedup", "fast_player_attr_weighted", 1, ini) != 0;
            g_speedup_fast_player_pos_get= GetPrivateProfileIntA("Speedup", "fast_player_pos_getters",   1, ini) != 0;
            g_speedup_fast_plays_position= GetPrivateProfileIntA("Speedup", "fast_plays_position",       1, ini) != 0;
            g_speedup_fast_transfer_elig = GetPrivateProfileIntA("Speedup", "fast_transfer_elig",        1, ini) != 0;
            g_speedup_fast_contract      = GetPrivateProfileIntA("Speedup", "fast_contract_lookup",      1, ini) != 0;
            g_speedup_fast_person_club     = GetPrivateProfileIntA("Speedup", "fast_person_club",          1, ini) != 0;
            g_speedup_fast_intern          = GetPrivateProfileIntA("Speedup", "fast_string_intern",        1, ini) != 0;
            g_speedup_fast_special_folder  = GetPrivateProfileIntA("Speedup", "fast_special_folder",       1, ini) != 0;
            g_speedup_fast_foreign_check   = GetPrivateProfileIntA("Speedup", "fast_foreign_check",        1, ini) != 0;
            g_speedup_fast_ai_transfer_scan= GetPrivateProfileIntA("Speedup", "fast_ai_transfer_scan",     1, ini) != 0;
            g_speedup_fast_ai_bucket_index = GetPrivateProfileIntA("Speedup", "fast_ai_bucket_index",      1, ini) != 0;
            g_speedup_fast_save_read       = GetPrivateProfileIntA("Speedup", "fast_save_read",            1, ini) != 0;
            g_speedup_fast_find_files      = GetPrivateProfileIntA("Speedup", "fast_find_files",           1, ini) != 0;
            g_speedup_fast_string_ops      = GetPrivateProfileIntA("Speedup", "fast_string_ops",           1, ini) != 0;
            g_speedup_fast_person_foreign  = GetPrivateProfileIntA("Speedup", "fast_person_foreign",       1, ini) != 0;
            g_speedup_fast_club_wants_player = GetPrivateProfileIntA("Speedup", "fast_club_wants_player",  1, ini) != 0;
            g_speedup_fast_intern_index    = GetPrivateProfileIntA("Speedup", "fast_intern_index",         1, ini) != 0;
            g_speedup_fast_sym_map         = GetPrivateProfileIntA("Speedup", "fast_sym_map",              1, ini) != 0;
            g_speedup_fast_club_wants_person = GetPrivateProfileIntA("Speedup", "fast_club_wants_person",  1, ini) != 0;
            g_speedup_fast_cmt_ramdisk       = GetPrivateProfileIntA("Speedup", "fast_cmt_ramdisk",        1, ini) != 0;
            g_speedup_fast_cmt_read_ramdisk  = GetPrivateProfileIntA("Speedup", "fast_cmt_read_ramdisk",   1, ini) != 0;
            g_speedup_fast_large_db_mmap     = GetPrivateProfileIntA("Speedup", "fast_large_db_mmap",      1, ini) != 0;
            g_speedup_fast_2d_blit_sse2      = GetPrivateProfileIntA("Speedup", "fast_2d_blit_sse2",       1, ini) != 0;
            g_speedup_fast_ai_club_helpers   = GetPrivateProfileIntA("Speedup", "fast_ai_club_helpers",    1, ini) != 0;
            g_speedup_fast_ai_eval_helpers   = GetPrivateProfileIntA("Speedup", "fast_ai_eval_helpers",    1, ini) != 0;
            g_speedup_fast_staff_bucket_index= GetPrivateProfileIntA("Speedup", "fast_staff_bucket_index", 1, ini) != 0;
            g_speedup_startup_profile      = GetPrivateProfileIntA("Speedup", "startup_profile",           1, ini) != 0;
            g_speedup_filestream_guard   = GetPrivateProfileIntA("Speedup", "filestream_guard",          1, ini) != 0;
            int zlv = GetPrivateProfileIntA("Speedup", "zlib_level", 0, ini);
            if (zlv >= 1 && zlv <= 9 && getenv("FM2006_ZLIB_LEVEL") == nullptr) g_fast_zlib_level = zlv;
        }
    }
    if (getenv("FM2006_NO_RTTI_CACHE")              != nullptr) g_speedup_rtti_cache         = false;
    if (getenv("FM2006_NO_DIRECT_ALLOC")            != nullptr) g_speedup_direct_alloc       = false;
    if (getenv("FM2006_NO_LOCKFREE_UID")            != nullptr) g_speedup_lockfree_uid       = false;
    if (getenv("FM2006_NO_ADAPTIVE_UID_CACHE")      != nullptr) g_speedup_adaptive_uid_cache = false;
    if (getenv("FM2006_NO_EIP_SAMPLER")             != nullptr) g_speedup_eip_sampler        = false;
    if (getenv("FM2006_NO_DB_RAM_CACHE")            != nullptr) g_speedup_db_ram_cache       = false;
    if (getenv("FM2006_NO_DB_MMAP_CACHE")           != nullptr) g_speedup_db_mmap_cache      = false;
    if (getenv("FM2006_NO_MMAP_FAST_OPEN")          != nullptr) g_speedup_mmap_fast_open     = false;
    if (getenv("FM2006_NO_FAST_STREAM_READ")        != nullptr) g_speedup_fast_stream        = false;
    if (getenv("FM2006_NO_FAST_PLAYER_ATTR")        != nullptr) g_speedup_fast_player_attr   = false;
    if (getenv("FM2006_NO_FAST_PLAYER_ATTR_WEIGHTED") != nullptr) g_speedup_fast_attr_weighted = false;
    if (getenv("FM2006_NO_FAST_PLAYER_POS_GETTERS") != nullptr) g_speedup_fast_player_pos_get= false;
    if (getenv("FM2006_NO_FAST_PLAYS_POSITION")     != nullptr) g_speedup_fast_plays_position= false;
    if (getenv("FM2006_NO_FAST_TRANSFER_ELIG")      != nullptr) g_speedup_fast_transfer_elig = false;
    if (getenv("FM2006_NO_FAST_CONTRACT")           != nullptr) g_speedup_fast_contract      = false;
    if (getenv("FM2006_NO_FAST_PERSON_CLUB")        != nullptr) g_speedup_fast_person_club     = false;
    if (getenv("FM2006_NO_FAST_INTERN")             != nullptr) g_speedup_fast_intern          = false;
    if (getenv("FM2006_NO_FAST_SPECIAL_FOLDER")     != nullptr) g_speedup_fast_special_folder  = false;
    if (getenv("FM2006_NO_FAST_FOREIGN_CHECK")      != nullptr) g_speedup_fast_foreign_check   = false;
    if (getenv("FM2006_NO_FAST_AI_TRANSFER_SCAN")   != nullptr) g_speedup_fast_ai_transfer_scan= false;
    if (getenv("FM2006_NO_FAST_AI_BUCKET_INDEX")    != nullptr) g_speedup_fast_ai_bucket_index = false;
    if (getenv("FM2006_NO_FAST_SAVE_READ")          != nullptr) g_speedup_fast_save_read       = false;
    if (getenv("FM2006_NO_FAST_FIND_FILES")         != nullptr) g_speedup_fast_find_files      = false;
    if (getenv("FM2006_NO_FAST_STRING_OPS")         != nullptr) g_speedup_fast_string_ops      = false;
    if (getenv("FM2006_NO_FAST_PERSON_FOREIGN")     != nullptr) g_speedup_fast_person_foreign  = false;
    if (getenv("FM2006_NO_FAST_CLUB_WANTS_PLAYER")  != nullptr) g_speedup_fast_club_wants_player = false;
    if (getenv("FM2006_NO_FAST_INTERN_INDEX")       != nullptr) g_speedup_fast_intern_index    = false;
    if (getenv("FM2006_NO_FAST_SYM_MAP")            != nullptr) g_speedup_fast_sym_map         = false;
    if (getenv("FM2006_NO_FAST_CLUB_WANTS_PERSON")  != nullptr) g_speedup_fast_club_wants_person = false;
    if (getenv("FM2006_NO_FAST_CMT_RAMDISK")        != nullptr) g_speedup_fast_cmt_ramdisk       = false;
    if (getenv("FM2006_NO_FAST_CMT_READ_RAMDISK")   != nullptr) g_speedup_fast_cmt_read_ramdisk  = false;
    if (getenv("FM2006_NO_FAST_LARGE_DB_MMAP")      != nullptr) g_speedup_fast_large_db_mmap     = false;
    if (getenv("FM2006_NO_FAST_2D_BLIT_SSE2")       != nullptr) g_speedup_fast_2d_blit_sse2      = false;
    if (getenv("FM2006_NO_FAST_AI_CLUB_HELPERS")    != nullptr) g_speedup_fast_ai_club_helpers   = false;
    if (getenv("FM2006_NO_FAST_AI_EVAL_HELPERS")    != nullptr) g_speedup_fast_ai_eval_helpers   = false;
    if (getenv("FM2006_NO_FAST_STAFF_BUCKET_INDEX") != nullptr) g_speedup_fast_staff_bucket_index= false;
    if (getenv("FM2006_NO_STARTUP_PROFILE")         != nullptr) g_speedup_startup_profile      = false;
    if (getenv("FM2006_NO_FILESTREAM_GUARD")   != nullptr) g_speedup_filestream_guard   = false;
    if (!g_speedup_db_ram_cache) { g_speedup_fast_stream = false; g_speedup_db_mmap_cache = false; g_speedup_fast_save_read = false; g_speedup_fast_large_db_mmap = false; }
    if (!g_speedup_db_mmap_cache) { g_speedup_mmap_fast_open = false; g_speedup_fast_large_db_mmap = false; }
    if (!g_speedup_fast_ai_transfer_scan) { g_speedup_fast_ai_bucket_index = false; }
    if (!g_speedup_fast_cmt_ramdisk)      { g_speedup_fast_cmt_read_ramdisk = false; }
}

// ============================================================================
// 1. Direct mimalloc fast-path for operator new (0x00C4E070) & free (0x00D7E088)
// ============================================================================
using OpNewFn   = void* (__cdecl*)(size_t);
using CrtFreeFn = void  (__cdecl*)(void*);
static OpNewFn   g_orig_op_new   = nullptr;
static CrtFreeFn g_orig_crt_free = nullptr;

static void* __cdecl hook_fast_op_new(size_t n) {
    if (g_mem_mimalloc && g_mem_crt_heap) {
        void* p = mi_malloc(n ? n : 1u);
        if (p) {
            if (perf_fast_tid() == g_main_tid) ++g_stat_direct_new;
            return p;
        }
    }
    return g_orig_op_new ? g_orig_op_new(n) : nullptr;
}

static void __cdecl hook_fast_crt_free(void* p) {
    if (!p) return;
    if (g_mem_mimalloc && g_mem_crt_heap && mi_is_in_heap_region(p)) {
        if (perf_fast_tid() == g_main_tid) ++g_stat_direct_free;
        mi_free(p);
        return;
    }
    if (g_orig_crt_free) g_orig_crt_free(p);
}

// ============================================================================
// 2. Lock-free 8,192-slot direct-mapped RTTI Cache for __RTDynamicCast (0x00D7ED5D)
// ============================================================================
using RtDynCastFn = void* (__cdecl*)(void* inptr, int32_t vfdelta, void* src_type, void* dst_type, int32_t is_ref);
static RtDynCastFn g_orig_rtdynamic_cast = nullptr;

static constexpr uint32_t RTTI_CACHE_SZ   = 8192u;
static constexpr uint32_t RTTI_CACHE_MASK = RTTI_CACHE_SZ - 1u;
static constexpr int32_t  RTTI_MISS_DELTA = static_cast<int32_t>(0x80000000u);

struct RttiCacheSlot {
    uintptr_t vt;
    void*     src;
    void*     dst;
    int32_t   delta; // byte offset from inptr to result, or RTTI_MISS_DELTA for cached nullptr
};
static RttiCacheSlot g_rtti_cache[RTTI_CACHE_SZ] = {};

// v51: 1-multiply Knuth mix hash (replaces 4 multiplies + 3 shifts on 24.5M+ weekly RTTI casts)
static inline uint32_t rtti_hash_key(uintptr_t vt, void* src, void* dst) {
    uint32_t x = (static_cast<uint32_t>(vt) >> 2) ^
                 (static_cast<uint32_t>(reinterpret_cast<uintptr_t>(dst)) >> 1) ^
                 (static_cast<uint32_t>(reinterpret_cast<uintptr_t>(src)) << 3);
    return (x * 0x9E3779B1u) >> 19; // 32 - 13 = 19 -> exact [0..8191]
}

static inline bool rtti_vtable_has_no_virtual_bases(uintptr_t vt) {
    if (vt < 0x00E00000u || vt >= 0x01380000u) return false;
    uintptr_t col = *reinterpret_cast<const uintptr_t*>(vt - 4u);
    if (col < 0x00E00000u || col >= 0x01380000u) return false;
    uintptr_t chd = *reinterpret_cast<const uintptr_t*>(col + 0x10u);
    if (chd < 0x00E00000u || chd >= 0x01380000u) return false;
    uint32_t attrs = *reinterpret_cast<const uint32_t*>(chd + 4u);
    return (attrs & 2u) == 0u;
}

static void* __cdecl hook_fast_rtdynamic_cast(void* inptr, int32_t vfdelta,
                                              void* src_type, void* dst_type, int32_t is_ref) {
    if (!inptr) return nullptr;
    ++g_stat_rtti_calls;

    if (vfdelta == 0 && perf_fast_tid() == g_main_tid) {
        uintptr_t vt = *reinterpret_cast<const uintptr_t*>(inptr);
        uint32_t idx = rtti_hash_key(vt, src_type, dst_type);
        RttiCacheSlot& e = g_rtti_cache[idx];
        if (__builtin_expect(e.vt == vt && e.dst == dst_type && e.src == src_type, 1)) {
            if (e.delta != RTTI_MISS_DELTA) {
                ++g_stat_rtti_hits;
                return reinterpret_cast<uint8_t*>(inptr) + e.delta;
            }
            if (!is_ref) {
                ++g_stat_rtti_hits;
                return nullptr;
            }
        }
        ++g_stat_rtti_misses;
        void* res = g_orig_rtdynamic_cast(inptr, vfdelta, src_type, dst_type, is_ref);
        if (rtti_vtable_has_no_virtual_bases(vt)) {
            e.vt    = vt;
            e.src   = src_type;
            e.dst   = dst_type;
            e.delta = res ? static_cast<int32_t>(reinterpret_cast<intptr_t>(res) - reinterpret_cast<intptr_t>(inptr))
                          : RTTI_MISS_DELTA;
        }
        return res;
    }
    return g_orig_rtdynamic_cast(inptr, vfdelta, src_type, dst_type, is_ref);
}

static int32_t rtti_cache_probe_or_store(RttiCacheSlot* table, uint32_t mask,
                                         uintptr_t vt, void* src, void* dst,
                                         int32_t computed_delta, bool* out_hit) {
    uint32_t h = (static_cast<uint32_t>(vt) >> 2) * 0x9E3779B1u;
    h ^= (static_cast<uint32_t>(reinterpret_cast<uintptr_t>(dst)) >> 2) * 0x85EBCA6Bu;
    h ^= (static_cast<uint32_t>(reinterpret_cast<uintptr_t>(src)) >> 2) * 0xC2B2AE35u;
    h ^= (h >> 16);
    h *= 0x7FEB352Du;
    h ^= (h >> 15);
    RttiCacheSlot& e = table[h & mask];
    if (e.vt == vt && e.src == src && e.dst == dst) {
        if (out_hit) *out_hit = true;
        return e.delta;
    }
    if (out_hit) *out_hit = false;
    e.vt = vt; e.src = src; e.dst = dst; e.delta = computed_delta;
    return computed_delta;
}

// ============================================================================
// 3. v36 DB RAM-Cache & 4 MB Streaming Window for FILE_STREAM
// ============================================================================
static constexpr uint32_t MAX_RAM_STREAMS      = 16u;
static constexpr uint32_t RAM_MIN_FILE_BYTES   = 64u * 1024u;           // 64 KB
static constexpr uint32_t RAM_FULL_PRELOAD_MAX = 80u * 1024u * 1024u;   // 80 MB (legacy non-mmap preload cap)
static constexpr uint32_t RAM_LARGE_MMAP_MAX   = 256u * 1024u * 1024u;  // 256 MB (v55: read-only MapViewOfFile for lang_db/people_db, 0 private RAM!)
static constexpr uint32_t RAM_WINDOW_BYTES     = 4u  * 1024u * 1024u;   // 4 MB streaming window fallback
static constexpr uint64_t RAM_TOTAL_CAP_BYTES  = 192ull * 1024ull * 1024ull;

static volatile LONG g_startup_active_depth    = 0;

struct DbRamStream {
    volatile uint32_t active;
    void*             fs;           // FILE_STREAM* (INPUT_STREAM subobject @ +0)
    DWORD             owner_tid;
    HANDLE            hFile;        // INVALID_HANDLE_VALUE in full-RAM / mmap mode
    uint8_t*          buf;          // VirtualAlloc buffer or read-only MapViewOfFile pointer
    uint32_t          buf_alloc_sz; // private VirtualAlloc size (0 for read-only mmap)
    int32_t           file_size;
    int32_t           header_base;  // [fs + 0x38]
    int32_t           win_base;     // absolute file offset of buf[0]
    int32_t           win_pos;      // current read offset inside buf [0..win_len]
    int32_t           win_len;      // valid bytes currently loaded in buf
    int32_t           win_cap;      // capacity of buf
    int32_t           hfile_pos;    // tracked Win32 file pointer (-1 if unknown)
    bool              is_full_ram;
    bool              is_mmap;            // true => MapViewOfFile(FILE_MAP_READ), 0 private commit
    bool              is_persistent_mmap; // true => cached in g_mmap_cache, do NOT unmap on close
    bool              is_virtual_open;    // v43: bypassed CreateFileW/fclose; [fs+0x10] holds sentinel
    bool              big_endian;
};

static constexpr uint32_t MAX_PERSISTENT_MMAPS = 8u;
struct PersistentMmapEntry {
    wchar_t     norm_path[512];
    wchar_t     name_w[96];
    wchar_t     ext_w[32];
    uint16_t    name_len;
    uint16_t    ext_len;
    const void* last_dir;
    const void* last_name;
    const void* last_ext;
    const void* last_name_sd;
    const void* last_ext_node;
    uint8_t*    view;
    int32_t     file_size;
    int32_t     header_base;
    int32_t     raw_pos;
    uint32_t    ext_hash;
    uint32_t    flags_54;
    uint16_t    file_ver;
    bool        big_endian;
    bool        meta_ready;
    bool        startup_only; // v55: e.g. lang_db.dat mapped across 4x startup opens, then immediately unmapped
};
static PersistentMmapEntry g_mmap_cache[MAX_PERSISTENT_MMAPS] = {};
static uint32_t            g_mmap_cache_cnt                   = 0;
static uint32_t            g_virtual_mmap_fp_sentinel         = 0x4D4D4150u; // non-null sentinel for [fs+0x10]

static DbRamStream            g_ram_slots[MAX_RAM_STREAMS] = {};
static DbRamStream* volatile  g_mru_ram                    = nullptr;
static volatile LONG          g_ram_active_cnt             = 0;
static CRITICAL_SECTION       g_ram_cs;
static bool                   g_ram_cs_init                = false;

static void ram_ensure_cs() {
    if (!g_ram_cs_init) {
        InitializeCriticalSection(&g_ram_cs);
        g_ram_cs_init = true;
    }
}

static void ram_norm_wpath(const wchar_t* src, wchar_t* dst, size_t cap) {
    size_t n = 0;
    while (src && src[n] && n + 1 < cap) {
        wchar_t c = static_cast<wchar_t>(towlower(src[n]));
        if (c == L'/') c = L'\\';
        dst[n++] = c;
    }
    dst[n] = L'\0';
}

// Persistent read-only mapping policy: keep pl_hist*.dat mapped across repeated
// PLAYER_HISTORY_MANAGER::load_player_history (0x00A57050) opens (~70 MB shared OS pages,
// 0 private commit RAM, 0 ReadFile copies, unmapped cleanly on DATABASE::clear & detach).
static bool is_persistent_mmap_wpath(const wchar_t* wpath) {
    if (!wpath || !wpath[0]) return false;
    const wchar_t* base = wpath;
    for (const wchar_t* p = wpath; *p; ++p) {
        if (*p == L'\\' || *p == L'/') base = p + 1;
    }
    return (_wcsnicmp(base, L"pl_hist", 7) == 0);
}

// v55: Keep lang_db.dat (124 MB) mapped across its 4 consecutive load_lang_one opens during
// New Game / DB Creation, then unmap immediately on perf_flush_startup_profile (0 MB gameplay VA).
static bool is_startup_persistent_mmap_wpath(const wchar_t* wpath) {
    if (!g_speedup_fast_large_db_mmap || g_startup_active_depth <= 0 || !wpath || !wpath[0]) return false;
    const wchar_t* base = wpath;
    for (const wchar_t* p = wpath; *p; ++p) {
        if (*p == L'\\' || *p == L'/') base = p + 1;
    }
    return (_wcsicmp(base, L"lang_db.dat") == 0 || _wcsicmp(base, L"language_database.dat") == 0);
}

// v50: wchar_t* buffers inside FM 2006 STRING_BUFFER_POOL ([0x1322b2c]) are 2-byte aligned
// (e.g. L".dat\0" = 10 bytes -> next wbuf is 2 mod 4). Using 4-byte is_plausible_ptr(wbuf)
// rejected ~50% of all string buffers, keeping vopen=0 across 94,188+ pl_hist opens!
static inline bool perf_is_plausible_wptr(const void* p) {
    uintptr_t v = reinterpret_cast<uintptr_t>(p);
    return v >= 0x00010000u && v < 0xFFFE0000u && (v & 1u) == 0u;
}

static inline wchar_t perf_fast_tolower_w(wchar_t c) {
    if (c >= L'A' && c <= L'Z') return static_cast<wchar_t>(c + (L'a' - L'A'));
    return (c < 0x80u) ? c : static_cast<wchar_t>(towlower(c));
}

// ABA-safe O(len) inline FM_STRING verifier (~3ns for 13-char names, 0 heap/stack allocs).
// Compares backward first so trailing numeric suffixes (fixtures_2025 vs fixtures_2026,
// pl_hist_id vs pl_hist_dt) reject in 1 character check even when StringData* is mutated in place
// or recycled by mimalloc at the identical pointer address!
static inline bool perf_fm_wstr_equals_lower(const void* fm_str, const wchar_t* lower_w, uint16_t lower_len,
                                             bool allow_empty = false, bool allow_opt_dot = false) {
    if (!fm_str) return allow_empty && lower_len == 0u;
    if (!is_plausible_ptr(fm_str)) return false;
    const uint8_t* sd = *reinterpret_cast<const uint8_t* const*>(reinterpret_cast<const uint8_t*>(fm_str) + 8);
    if (!is_plausible_ptr(sd)) return false;
    const uint16_t len = *reinterpret_cast<const uint16_t*>(sd + 4);
    if (len == 0u) return allow_empty && lower_len == 0u;
    const wchar_t* wbuf = *reinterpret_cast<const wchar_t* const*>(sd + 8);
    if (!perf_is_plausible_wptr(wbuf)) return false;

    const wchar_t* p1 = wbuf;
    uint16_t l1 = len;
    const wchar_t* p2 = lower_w;
    uint16_t l2 = lower_len;
    if (allow_opt_dot) {
        if (l1 > 0u && p1[0] == L'.') { ++p1; --l1; }
        if (l2 > 0u && p2[0] == L'.') { ++p2; --l2; }
    }
    if (l1 != l2) return false;
    for (int i = static_cast<int>(l1) - 1; i >= 0; --i) {
        if (perf_fast_tolower_w(p1[i]) != p2[i]) return false;
    }
    return true;
}

static bool perf_extract_fm_wstr_lower(const void* fm_str, wchar_t* dst, size_t cap, bool allow_empty = false) {
    if (!dst || cap < 2) return false;
    if (!fm_str) {
        if (!allow_empty) return false;
        dst[0] = L'\0';
        return true;
    }
    if (!is_plausible_ptr(fm_str)) return false;
    const uint8_t* sd = *reinterpret_cast<const uint8_t* const*>(reinterpret_cast<const uint8_t*>(fm_str) + 8);
    if (!is_plausible_ptr(sd)) return false;
    uint16_t len = *reinterpret_cast<const uint16_t*>(sd + 4);
    if (len == 0) {
        if (!allow_empty) return false;
        dst[0] = L'\0';
        return true;
    }
    const wchar_t* wbuf = *reinterpret_cast<const wchar_t* const*>(sd + 8);
    if (len >= cap || !perf_is_plausible_wptr(wbuf)) return false;
    for (uint16_t i = 0; i < len; ++i) {
        dst[i] = static_cast<wchar_t>(towlower(wbuf[i]));
    }
    dst[len] = L'\0';
    return true;
}

static void perf_split_wpath_base_ext(const wchar_t* wpath, wchar_t* name_w, size_t name_cap,
                                      wchar_t* ext_w, size_t ext_cap) {
    if (name_w && name_cap) name_w[0] = L'\0';
    if (ext_w  && ext_cap)  ext_w[0]  = L'\0';
    if (!wpath || !wpath[0]) return;
    const wchar_t* base = wpath;
    for (const wchar_t* p = wpath; *p; ++p) {
        if (*p == L'\\' || *p == L'/') base = p + 1;
    }
    const wchar_t* dot = wcsrchr(base, L'.');
    size_t nlen = dot ? static_cast<size_t>(dot - base) : wcslen(base);
    if (name_w && name_cap > 1) {
        if (nlen >= name_cap) nlen = name_cap - 1;
        for (size_t i = 0; i < nlen; ++i) name_w[i] = static_cast<wchar_t>(towlower(base[i]));
        name_w[nlen] = L'\0';
    }
    if (dot && ext_w && ext_cap > 1) {
        size_t elen = wcslen(dot);
        if (elen >= ext_cap) elen = ext_cap - 1;
        for (size_t i = 0; i < elen; ++i) ext_w[i] = static_cast<wchar_t>(towlower(dot[i]));
        ext_w[elen] = L'\0';
    }
}

static inline void perf_reset_closed_fs_fields(void* fs, uint32_t closed_mode_val) {
    uint8_t* p = reinterpret_cast<uint8_t*>(fs);
    *reinterpret_cast<void**>(p + 0x10)    = nullptr;
    p[0x36]                                = 0u;
    *reinterpret_cast<uint32_t*>(p + 0x18) = closed_mode_val;
    p[0x1C]                                = 0u;
    p[0x1D]                                = 0u;
    *reinterpret_cast<uint32_t*>(p + 0x20) = 0u;
    *reinterpret_cast<uint32_t*>(p + 0x24) = 0u;
    *reinterpret_cast<int32_t*>(p + 0x2C)  = -1;
    *reinterpret_cast<int32_t*>(p + 0x38)  = 0;
}

static void ram_mmap_cache_clear() {
    if (!g_ram_cs_init) return;
    EnterCriticalSection(&g_ram_cs);
    // Detach any lingering persistent-mmap stream slots first
    for (uint32_t i = 0; i < MAX_RAM_STREAMS; ++i) {
        if (g_ram_slots[i].active && g_ram_slots[i].is_persistent_mmap) {
            if (g_mru_ram == &g_ram_slots[i]) g_mru_ram = nullptr;
            void* old_fs = g_ram_slots[i].fs;
            bool  was_v  = g_ram_slots[i].is_virtual_open;
            g_ram_slots[i].active = 0u;
            MemoryBarrier();
            g_ram_slots[i].fs = nullptr;
            g_ram_slots[i].buf = nullptr;
            g_ram_slots[i].is_virtual_open = false;
            InterlockedDecrement(&g_ram_active_cnt);
            if (was_v && is_plausible_ptr(old_fs)) {
                *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(old_fs) + 0x10) = nullptr;
            }
        }
    }
    for (uint32_t i = 0; i < g_mmap_cache_cnt; ++i) {
        if (g_mmap_cache[i].view) {
            UnmapViewOfFile(g_mmap_cache[i].view);
            g_mmap_cache[i].view = nullptr;
        }
        g_mmap_cache[i].norm_path[0]  = L'\0';
        g_mmap_cache[i].name_w[0]     = L'\0';
        g_mmap_cache[i].ext_w[0]      = L'\0';
        g_mmap_cache[i].name_len      = 0u;
        g_mmap_cache[i].ext_len       = 0u;
        g_mmap_cache[i].last_dir      = nullptr;
        g_mmap_cache[i].last_name     = nullptr;
        g_mmap_cache[i].last_ext      = nullptr;
        g_mmap_cache[i].last_name_sd  = nullptr;
        g_mmap_cache[i].last_ext_node = nullptr;
        g_mmap_cache[i].file_size     = 0;
        g_mmap_cache[i].meta_ready    = false;
        g_mmap_cache[i].startup_only  = false;
    }
    g_mmap_cache_cnt = 0;
    g_stat_mmap_cur_bytes = 0;
    LeaveCriticalSection(&g_ram_cs);
}

// v55: Unmap startup-only persistent mmaps (lang_db.dat) once New Game DB Creation completes
// so zero 32-bit virtual address space is held during normal gameplay.
static void ram_unmap_startup_only_mmaps() {
    if (!g_ram_cs_init) return;
    EnterCriticalSection(&g_ram_cs);
    uint32_t w = 0u;
    for (uint32_t i = 0u; i < g_mmap_cache_cnt; ++i) {
        if (g_mmap_cache[i].startup_only && g_mmap_cache[i].view) {
            bool in_use = false;
            for (uint32_t s = 0u; s < MAX_RAM_STREAMS; ++s) {
                if (g_ram_slots[s].active && g_ram_slots[s].buf == g_mmap_cache[i].view) {
                    in_use = true;
                    break;
                }
            }
            if (!in_use) {
                UnmapViewOfFile(g_mmap_cache[i].view);
                if (g_stat_mmap_cur_bytes >= static_cast<uint64_t>(g_mmap_cache[i].file_size)) {
                    g_stat_mmap_cur_bytes -= static_cast<uint64_t>(g_mmap_cache[i].file_size);
                } else {
                    g_stat_mmap_cur_bytes = 0;
                }
                memset(&g_mmap_cache[i], 0, sizeof(g_mmap_cache[i]));
                continue;
            }
        }
        if (w != i) {
            g_mmap_cache[w] = g_mmap_cache[i];
            memset(&g_mmap_cache[i], 0, sizeof(g_mmap_cache[i]));
        }
        ++w;
    }
    g_mmap_cache_cnt = w;
    LeaveCriticalSection(&g_ram_cs);
}

// Pure path eligibility filter (unit-tested in fm2006_test_v36_modules):
// Accepts DB .dat files (server_db.dat, client_db.dat, lang_db.dat, people_db.dat,
// pl_hist_*.dat, or any .dat inside \db\), rejecting skin caches, saves, PNGs, etc.
static bool is_db_dat_wpath(const wchar_t* wpath) {
    if (!wpath || !wpath[0]) return false;
    size_t len = wcslen(wpath);
    if (len < 5) return false;
    // Must end with ".dat" (case-insensitive)
    if (towlower(wpath[len - 4]) != L'.' ||
        towlower(wpath[len - 3]) != L'd' ||
        towlower(wpath[len - 2]) != L'a' ||
        towlower(wpath[len - 1]) != L't') {
        return false;
    }
    // Extract lowercased basename & check if path contains "\db\" or "/db/"
    wchar_t low[512];
    size_t n = (len < 511) ? len : 511;
    const wchar_t* base = low;
    for (size_t i = 0; i < n; ++i) {
        wchar_t c = static_cast<wchar_t>(towlower(wpath[i]));
        if (c == L'/') c = L'\\';
        low[i] = c;
        if (c == L'\\') base = low + i + 1;
    }
    low[n] = L'\0';
    if (wcsstr(low, L"\\cache\\") != nullptr) return false;
    if (wcsstr(low, L"\\db\\") != nullptr) return true;
    if (wcscmp(base, L"server_db.dat") == 0 ||
        wcscmp(base, L"client_db.dat") == 0 ||
        wcscmp(base, L"lang_db.dat") == 0 ||
        wcscmp(base, L"language_database.dat") == 0 ||
        wcscmp(base, L"people_db.dat") == 0 ||
        wcsncmp(base, L"pl_hist", 7) == 0) {
        return true;
    }
    return false;
}

// v52: Eligibility filter for read-only .fm save files (uses temporary 4 MB streaming ReadFile window,
// 0 persistent RAM, 0 full-file preload/mmap so 200MB+ saves never consume 32-bit virtual address space).
static bool is_save_fm_wpath(const wchar_t* wpath) {
    if (!wpath || !wpath[0]) return false;
    size_t len = wcslen(wpath);
    if (len < 4) return false;
    if (towlower(wpath[len - 3]) != L'.' ||
        towlower(wpath[len - 2]) != L'f' ||
        towlower(wpath[len - 1]) != L'm') {
        return false;
    }
    wchar_t low[512];
    size_t n = (len < 511) ? len : 511;
    for (size_t i = 0; i < n; ++i) {
        wchar_t c = static_cast<wchar_t>(towlower(wpath[i]));
        if (c == L'/') c = L'\\';
        low[i] = c;
    }
    low[n] = L'\0';
    if (wcsstr(low, L"\\cache\\") != nullptr) return false;
    return true;
}

static inline DbRamStream* ram_stream_find(void* fs) {
    if (g_ram_active_cnt <= 0 || !fs) return nullptr;
    DbRamStream* mru = g_mru_ram;
    if (mru && mru->active && mru->fs == fs) return mru;
    for (uint32_t i = 0; i < MAX_RAM_STREAMS; ++i) {
        if (g_ram_slots[i].active && g_ram_slots[i].fs == fs) {
            g_mru_ram = &g_ram_slots[i];
            return &g_ram_slots[i];
        }
    }
    return nullptr;
}

static bool ram_stream_attach_ex(void* fs, const wchar_t* wpath, int32_t header_base,
                                 int32_t raw_pos, bool big_endian,
                                 uint32_t full_preload_max, uint32_t window_bytes) {
    if (!fs || !wpath || !wpath[0] || raw_pos < 0 || header_base < 0) return false;
    ram_ensure_cs();

    uint8_t* buf = nullptr;
    uint32_t alloc_sz = 0;
    int32_t  fsz = 0;
    HANDLE   h = INVALID_HANDLE_VALUE;
    bool     is_full = false;
    bool     is_mmap = false;
    bool     is_persist = false;

    // v37/v55 Fast-Path 0: Instant O(1) hit in persistent read-only MapViewOfFile cache
    // (pl_hist*.dat across gameplay; lang_db.dat across its 4x startup opens).
    wchar_t norm[512];
    const bool startup_persist = is_startup_persistent_mmap_wpath(wpath);
    const bool want_persist = g_speedup_db_mmap_cache && (full_preload_max >= RAM_MIN_FILE_BYTES) &&
                              (is_persistent_mmap_wpath(wpath) || startup_persist);
    if (want_persist) {
        ram_norm_wpath(wpath, norm, 512);
        EnterCriticalSection(&g_ram_cs);
        for (uint32_t i = 0; i < g_mmap_cache_cnt; ++i) {
            if (g_mmap_cache[i].view && wcscmp(g_mmap_cache[i].norm_path, norm) == 0) {
                buf        = g_mmap_cache[i].view;
                fsz        = g_mmap_cache[i].file_size;
                is_full    = true;
                is_mmap    = true;
                is_persist = true;
                ++g_stat_mmap_hits;
                break;
            }
        }
        LeaveCriticalSection(&g_ram_cs);
        if (buf && raw_pos > fsz) return false;
    }

    if (!buf) {
        h = CreateFileW(wpath, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                        nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
        if (h == INVALID_HANDLE_VALUE) return false;

        LARGE_INTEGER li{};
        if (!GetFileSizeEx(h, &li) || li.QuadPart < static_cast<LONGLONG>(RAM_MIN_FILE_BYTES) ||
            li.QuadPart > 512LL * 1024LL * 1024LL || raw_pos > li.QuadPart) {
            CloseHandle(h);
            return false;
        }
        fsz = static_cast<int32_t>(li.QuadPart);
        const uint32_t mmap_cap = (g_speedup_fast_large_db_mmap && full_preload_max >= RAM_FULL_PRELOAD_MAX)
                                      ? RAM_LARGE_MMAP_MAX
                                      : full_preload_max;
        const bool within_mmap = (static_cast<uint32_t>(fsz) <= mmap_cap);
        const bool within_full = (static_cast<uint32_t>(fsz) <= full_preload_max);

        // v37/v55 Fast-Path 1: Read-only CreateFileMappingW + MapViewOfFile (0 private RAM, 0 ReadFile copy!)
        if (within_mmap && g_speedup_db_mmap_cache) {
            HANDLE hMap = CreateFileMappingW(h, nullptr, PAGE_READONLY, 0, 0, nullptr);
            if (hMap) {
                void* view = MapViewOfFile(hMap, FILE_MAP_READ, 0, 0, 0);
                CloseHandle(hMap); // Windows keeps section alive until UnmapViewOfFile
                if (view) {
                    CloseHandle(h);
                    h = INVALID_HANDLE_VALUE;
                    buf = reinterpret_cast<uint8_t*>(view);
                    is_full = true;
                    is_mmap = true;
                    alloc_sz = 0; // shared read-only file pages, 0 private commit!
                    ++g_stat_mmap_maps;
                    if (want_persist) {
                        EnterCriticalSection(&g_ram_cs);
                        // Re-check in case another call raced
                        bool already = false;
                        for (uint32_t i = 0; i < g_mmap_cache_cnt; ++i) {
                            if (g_mmap_cache[i].view && wcscmp(g_mmap_cache[i].norm_path, norm) == 0) {
                                UnmapViewOfFile(buf);
                                buf = g_mmap_cache[i].view;
                                fsz = g_mmap_cache[i].file_size;
                                is_persist = true;
                                already = true;
                                break;
                            }
                        }
                        if (!already && g_mmap_cache_cnt < MAX_PERSISTENT_MMAPS) {
                            wcsncpy(g_mmap_cache[g_mmap_cache_cnt].norm_path, norm, 511);
                            g_mmap_cache[g_mmap_cache_cnt].norm_path[511] = L'\0';
                            g_mmap_cache[g_mmap_cache_cnt].view         = buf;
                            g_mmap_cache[g_mmap_cache_cnt].file_size    = fsz;
                            g_mmap_cache[g_mmap_cache_cnt].startup_only = startup_persist;
                            ++g_mmap_cache_cnt;
                            g_stat_mmap_cur_bytes += static_cast<uint64_t>(fsz);
                            is_persist = true;
                        }
                        LeaveCriticalSection(&g_ram_cs);
                    }
                }
            }
        }

        // Legacy v36 Full-RAM preload fallback (when db_mmap_cache=0)
        if (!buf && within_full && !g_speedup_db_mmap_cache &&
            (g_stat_ram_cur_bytes + static_cast<uint64_t>(fsz) <= RAM_TOTAL_CAP_BYTES)) {
            buf = reinterpret_cast<uint8_t*>(VirtualAlloc(nullptr, static_cast<SIZE_T>(fsz),
                                                          MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
            if (buf) {
                int32_t off = 0;
                bool rd_ok = true;
                while (off < fsz) {
                    DWORD want = static_cast<DWORD>((fsz - off > static_cast<int32_t>(RAM_WINDOW_BYTES))
                                                    ? static_cast<int32_t>(RAM_WINDOW_BYTES) : (fsz - off));
                    DWORD got = 0;
                    if (!ReadFile(h, buf + off, want, &got, nullptr) || got == 0) {
                        rd_ok = false;
                        break;
                    }
                    off += static_cast<int32_t>(got);
                    ++g_stat_ram_refills;
                }
                if (rd_ok && off == fsz) {
                    is_full = true;
                    alloc_sz = static_cast<uint32_t>(fsz);
                    CloseHandle(h);
                    h = INVALID_HANDLE_VALUE;
                } else {
                    VirtualFree(buf, 0, MEM_RELEASE);
                    buf = nullptr;
                    SetFilePointer(h, 0, nullptr, FILE_BEGIN);
                }
            }
        }

        // Streaming 4 MB Win32 ReadFile window (> 80 MB: people_db, lang_db, or fallback)
        if (!buf) {
            uint32_t wcap = window_bytes ? window_bytes : RAM_WINDOW_BYTES;
            if (static_cast<uint32_t>(fsz) < wcap) wcap = static_cast<uint32_t>(fsz);
            buf = reinterpret_cast<uint8_t*>(VirtualAlloc(nullptr, static_cast<SIZE_T>(wcap),
                                                          MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
            if (!buf) {
                CloseHandle(h);
                return false;
            }
            alloc_sz = wcap;
        }
    }

    EnterCriticalSection(&g_ram_cs);
    DbRamStream* slot = nullptr;
    for (uint32_t i = 0; i < MAX_RAM_STREAMS; ++i) {
        if (!g_ram_slots[i].active) { slot = &g_ram_slots[i]; break; }
    }
    if (!slot) {
        LeaveCriticalSection(&g_ram_cs);
        if (is_mmap) {
            if (!is_persist && buf) UnmapViewOfFile(buf);
        } else if (buf) {
            VirtualFree(buf, 0, MEM_RELEASE);
        }
        if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
        return false;
    }
    slot->fs                 = fs;
    slot->owner_tid          = perf_fast_tid();
    slot->hFile              = h;
    slot->buf                = buf;
    slot->buf_alloc_sz       = alloc_sz;
    slot->file_size          = fsz;
    slot->header_base        = header_base;
    slot->win_base           = is_full ? 0 : raw_pos;
    slot->win_pos            = is_full ? raw_pos : 0;
    slot->win_len            = is_full ? fsz : 0;
    slot->win_cap            = is_full ? fsz : static_cast<int32_t>(alloc_sz);
    slot->hfile_pos          = is_full ? -1 : 0;
    slot->is_full_ram        = is_full;
    slot->is_mmap            = is_mmap;
    slot->is_persistent_mmap = is_persist;
    slot->is_virtual_open    = false;
    slot->big_endian         = big_endian;
    MemoryBarrier();
    slot->active             = 1u;
    InterlockedIncrement(&g_ram_active_cnt);
    g_mru_ram = slot;

    g_stat_ram_cur_bytes += alloc_sz;
    if (g_stat_ram_cur_bytes > g_stat_ram_peak_bytes) g_stat_ram_peak_bytes = g_stat_ram_cur_bytes;
    if (is_full) ++g_stat_ram_files_full; else ++g_stat_ram_files_win;
    LeaveCriticalSection(&g_ram_cs);
    return true;
}

static void ram_record_persistent_meta_ex(const wchar_t* wpath, const wchar_t* name_w, const wchar_t* ext_w,
                                          const void* dir, const void* name, const void* ext,
                                          const void* name_sd, const void* ext_node,
                                          int32_t header_base, int32_t raw_pos, uint32_t ext_hash,
                                          uint32_t flags_54, uint16_t file_ver, bool big_endian) {
    if (!wpath || !name_w || !name_w[0] || !ext_w) return;
    wchar_t norm[512];
    ram_norm_wpath(wpath, norm, 512);
    ram_ensure_cs();
    EnterCriticalSection(&g_ram_cs);
    for (uint32_t i = 0; i < g_mmap_cache_cnt; ++i) {
        if (g_mmap_cache[i].view && wcscmp(g_mmap_cache[i].norm_path, norm) == 0) {
            wcsncpy(g_mmap_cache[i].name_w, name_w, 95); g_mmap_cache[i].name_w[95] = L'\0';
            wcsncpy(g_mmap_cache[i].ext_w,  ext_w,  31); g_mmap_cache[i].ext_w[31]  = L'\0';
            g_mmap_cache[i].name_len      = static_cast<uint16_t>(wcslen(g_mmap_cache[i].name_w));
            g_mmap_cache[i].ext_len       = static_cast<uint16_t>(wcslen(g_mmap_cache[i].ext_w));
            g_mmap_cache[i].last_dir      = dir;
            g_mmap_cache[i].last_name     = name;
            g_mmap_cache[i].last_ext      = ext;
            g_mmap_cache[i].last_name_sd  = name_sd;
            g_mmap_cache[i].last_ext_node = ext_node;
            g_mmap_cache[i].header_base   = header_base;
            g_mmap_cache[i].raw_pos       = raw_pos;
            g_mmap_cache[i].ext_hash      = ext_hash;
            g_mmap_cache[i].flags_54      = flags_54;
            g_mmap_cache[i].file_ver      = file_ver;
            g_mmap_cache[i].big_endian    = big_endian;
            g_mmap_cache[i].meta_ready    = true;
            break;
        }
    }
    LeaveCriticalSection(&g_ram_cs);
}

static void ram_record_persistent_meta(const wchar_t* wpath, const wchar_t* name_w, const wchar_t* ext_w,
                                       int32_t header_base, int32_t raw_pos, uint32_t ext_hash,
                                       uint32_t flags_54, uint16_t file_ver, bool big_endian) {
    ram_record_persistent_meta_ex(wpath, name_w, ext_w, nullptr, nullptr, nullptr, nullptr, nullptr,
                                  header_base, raw_pos, ext_hash, flags_54, file_ver, big_endian);
}

static bool ram_finish_fast_virtual_open_locked(void* fs, const PersistentMmapEntry* hit, uint32_t bin_rd_mode) {
    DbRamStream* slot = nullptr;
    for (uint32_t i = 0; i < MAX_RAM_STREAMS; ++i) {
        if (!g_ram_slots[i].active) { slot = &g_ram_slots[i]; break; }
    }
    if (!slot) return false;
    slot->fs                 = fs;
    slot->owner_tid          = perf_fast_tid();
    slot->hFile              = INVALID_HANDLE_VALUE;
    slot->buf                = hit->view;
    slot->buf_alloc_sz       = 0;
    slot->file_size          = hit->file_size;
    slot->header_base        = hit->header_base;
    slot->win_base           = 0;
    slot->win_pos            = hit->raw_pos;
    slot->win_len            = hit->file_size;
    slot->win_cap            = hit->file_size;
    slot->hfile_pos          = -1;
    slot->is_full_ram        = true;
    slot->is_mmap            = true;
    slot->is_persistent_mmap = true;
    slot->is_virtual_open    = true;
    slot->big_endian         = hit->big_endian;
    MemoryBarrier();
    slot->active             = 1u;
    InterlockedIncrement(&g_ram_active_cnt);
    g_mru_ram = slot;
    ++g_stat_mmap_fast_opens;
    ++g_stat_mmap_hits;
    ++g_stat_ram_files_full;

    uint8_t* p = reinterpret_cast<uint8_t*>(fs);
    *reinterpret_cast<void**>(p + 0x10)    = &g_virtual_mmap_fp_sentinel;
    p[0x14]                                = 0u;
    *reinterpret_cast<uint32_t*>(p + 0x18) = bin_rd_mode;
    *reinterpret_cast<uint32_t*>(p + 0x20) = 0u;
    *reinterpret_cast<uint32_t*>(p + 0x24) = 0u;
    *reinterpret_cast<uint32_t*>(p + 0x30) = hit->ext_hash;
    *reinterpret_cast<uint16_t*>(p + 0x34) = hit->file_ver;
    p[0x36]                                = 0u;
    *reinterpret_cast<int32_t*>(p + 0x38)  = hit->header_base;
    p[0x3C]                                = 1u;
    *reinterpret_cast<uint32_t*>(p + 0x54) = hit->flags_54;
    return true;
}

// v43/v50 Zero-Syscall Persistent-Mmap Fast-Open (eliminates 94k+/week CreateFileW + _alloc_osfhnd + CloseHandle!)
// v50 Fast-Path A: O(1) (dir, name, ext, name_sd, ext_node) pointer-tuple match (0 towlower, 0 wcscmp!).
// v50 Fast-Path B: Fixed 2-byte-aligned string extraction fallback for stack-copied FM_STRINGs.
static bool ram_try_fast_virtual_open_ex(void* fs, const void* dir, const void* name, const void* ext,
                                         uint32_t ver, uint32_t bin_rd_mode) {
    if (!fs || !name || !ext || g_mmap_cache_cnt == 0) return false;
    const uint16_t want_ver = static_cast<uint16_t>(ver & 0xFFFFu);
    const void* cur_name_sd  = is_plausible_ptr(name) ? *reinterpret_cast<const void* const*>(reinterpret_cast<const uint8_t*>(name) + 8) : nullptr;
    const void* cur_ext_node = is_plausible_ptr(ext)  ? *reinterpret_cast<const void* const*>(ext) : nullptr;

    ram_ensure_cs();
    EnterCriticalSection(&g_ram_cs);
    // Fast-Path A: O(1) pointer-tuple + ABA-safe inline wchar content verification!
    if (dir && cur_name_sd) {
        for (uint32_t i = 0; i < g_mmap_cache_cnt; ++i) {
            const PersistentMmapEntry& e = g_mmap_cache[i];
            if (e.view && e.meta_ready && e.name_len > 0u &&
                e.last_dir == dir && e.last_name == name && e.last_ext == ext &&
                e.last_name_sd == cur_name_sd && e.last_ext_node == cur_ext_node &&
                perf_fm_wstr_equals_lower(name, e.name_w, e.name_len, false, false) &&
                (e.ext_len == 0u || perf_fm_wstr_equals_lower(cur_ext_node, e.ext_w, e.ext_len, true, true))) {
                bool ok = (want_ver == 0u || want_ver == e.file_ver)
                              ? ram_finish_fast_virtual_open_locked(fs, &e, bin_rd_mode)
                              : false;
                LeaveCriticalSection(&g_ram_cs);
                return ok;
            }
        }
    }
    LeaveCriticalSection(&g_ram_cs);

    // Fast-Path B: string extraction with fixed 2-byte-aligned is_plausible_wptr
    wchar_t name_w[96];
    wchar_t ext_w[32];
    if (!perf_extract_fm_wstr_lower(name, name_w, 96, false)) return false;
    if (wcsncmp(name_w, L"pl_hist", 7) != 0 &&
        wcscmp(name_w, L"lang_db") != 0 &&
        wcscmp(name_w, L"language_database") != 0) return false;
    if (!perf_extract_fm_wstr_lower(cur_ext_node, ext_w, 32, true)) {
        ext_w[0] = L'\0';
    }

    EnterCriticalSection(&g_ram_cs);
    const PersistentMmapEntry* hit = nullptr;
    for (uint32_t i = 0; i < g_mmap_cache_cnt; ++i) {
        const PersistentMmapEntry& e = g_mmap_cache[i];
        if (e.view && e.meta_ready && wcscmp(e.name_w, name_w) == 0 &&
            (ext_w[0] == L'\0' || e.ext_w[0] == L'\0' || wcscmp(e.ext_w, ext_w) == 0 ||
             (ext_w[0] == L'.' && wcscmp(e.ext_w, ext_w + 1) == 0) ||
             (e.ext_w[0] == L'.' && wcscmp(e.ext_w + 1, ext_w) == 0))) {
            if (want_ver == 0u || want_ver == e.file_ver) hit = &e;
            break;
        }
    }
    bool ok = hit ? ram_finish_fast_virtual_open_locked(fs, hit, bin_rd_mode) : false;
    LeaveCriticalSection(&g_ram_cs);
    return ok;
}

static bool ram_try_fast_virtual_open(void* fs, const wchar_t* name_w, const wchar_t* ext_w,
                                      uint32_t ver, uint32_t bin_rd_mode) {
    if (!fs || !name_w || !ext_w || wcsncmp(name_w, L"pl_hist", 7) != 0) return false;
    ram_ensure_cs();
    EnterCriticalSection(&g_ram_cs);
    const PersistentMmapEntry* hit = nullptr;
    for (uint32_t i = 0; i < g_mmap_cache_cnt; ++i) {
        const PersistentMmapEntry& e = g_mmap_cache[i];
        if (e.view && e.meta_ready && wcscmp(e.name_w, name_w) == 0 && wcscmp(e.ext_w, ext_w) == 0) {
            uint16_t want_ver = static_cast<uint16_t>(ver & 0xFFFFu);
            if (want_ver == 0u || want_ver == e.file_ver) hit = &e;
            break;
        }
    }
    bool ok = hit ? ram_finish_fast_virtual_open_locked(fs, hit, bin_rd_mode) : false;
    LeaveCriticalSection(&g_ram_cs);
    return ok;
}

static bool ram_stream_detach(void* fs, int32_t* out_abs_pos = nullptr, bool* out_was_virtual = nullptr) {
    if (out_was_virtual) *out_was_virtual = false;
    if (g_ram_active_cnt <= 0 || !fs) return false;
    ram_ensure_cs();
    EnterCriticalSection(&g_ram_cs);
    DbRamStream* slot = nullptr;
    for (uint32_t i = 0; i < MAX_RAM_STREAMS; ++i) {
        if (g_ram_slots[i].active && g_ram_slots[i].fs == fs) { slot = &g_ram_slots[i]; break; }
    }
    if (!slot) {
        LeaveCriticalSection(&g_ram_cs);
        return false;
    }
    if (out_abs_pos) *out_abs_pos = slot->win_base + slot->win_pos;
    if (out_was_virtual) *out_was_virtual = slot->is_virtual_open;
    uint8_t* buf      = slot->buf;
    uint32_t alloc_sz = slot->buf_alloc_sz;
    HANDLE   h        = slot->hFile;
    bool     is_mmap  = slot->is_mmap;
    bool     is_pers  = slot->is_persistent_mmap;

    if (g_mru_ram == slot) g_mru_ram = nullptr;
    slot->active = 0u;
    MemoryBarrier();
    slot->fs                 = nullptr;
    slot->buf                = nullptr;
    slot->hFile              = INVALID_HANDLE_VALUE;
    slot->buf_alloc_sz       = 0;
    slot->win_len            = 0;
    slot->win_pos            = 0;
    slot->is_mmap            = false;
    slot->is_persistent_mmap = false;
    slot->is_virtual_open    = false;
    InterlockedDecrement(&g_ram_active_cnt);
    if (g_stat_ram_cur_bytes >= alloc_sz) g_stat_ram_cur_bytes -= alloc_sz;
    else g_stat_ram_cur_bytes = 0;
    LeaveCriticalSection(&g_ram_cs);

    if (is_mmap) {
        if (!is_pers && buf) UnmapViewOfFile(buf);
    } else if (buf) {
        VirtualFree(buf, 0, MEM_RELEASE);
    }
    if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
    return true;
}

static bool ram_stream_refill_window(DbRamStream* rs) {
    if (rs->is_full_ram || rs->hFile == INVALID_HANDLE_VALUE) return false;
    int32_t abs_pos = rs->win_base + rs->win_pos;
    if (abs_pos >= rs->file_size) return false;
    if (rs->hfile_pos != abs_pos) {
        DWORD res = SetFilePointer(rs->hFile, static_cast<LONG>(abs_pos), nullptr, FILE_BEGIN);
        if (res == INVALID_SET_FILE_POINTER && GetLastError() != NO_ERROR) return false;
        rs->hfile_pos = abs_pos;
    }
    int32_t rem = rs->file_size - abs_pos;
    DWORD want = static_cast<DWORD>((rem > rs->win_cap) ? rs->win_cap : rem);
    DWORD got = 0;
    if (!ReadFile(rs->hFile, rs->buf, want, &got, nullptr) || got == 0) return false;
    rs->win_base   = abs_pos;
    rs->win_pos    = 0;
    rs->win_len    = static_cast<int32_t>(got);
    rs->hfile_pos += static_cast<int32_t>(got);
    ++g_stat_ram_refills;
    return true;
}

static bool ram_stream_read_impl(DbRamStream* rs, void* dst, int32_t n, int32_t* out_got) {
    if (n <= 0) {
        if (out_got) *out_got = 0;
        return true;
    }
    uint8_t* d = reinterpret_cast<uint8_t*>(dst);
    int32_t rem = n;
    int32_t total = 0;
    while (rem > 0) {
        int32_t avail = rs->win_len - rs->win_pos;
        if (avail <= 0) {
            if (!ram_stream_refill_window(rs)) break;
            avail = rs->win_len - rs->win_pos;
            if (avail <= 0) break;
        }
        int32_t take = (rem < avail) ? rem : avail;
        const uint8_t* s = rs->buf + rs->win_pos;
        if (take == 1)      { d[0] = s[0]; }
        else if (take == 2) { memcpy(d, s, 2); }
        else if (take == 4) { memcpy(d, s, 4); }
        else                { memcpy(d, s, static_cast<size_t>(take)); }
        rs->win_pos += take;
        d           += take;
        total       += take;
        rem         -= take;
    }
    if (out_got) *out_got = total;
    g_stat_ram_bytes_read += static_cast<uint64_t>(total);
    return total > 0;
}

static bool ram_stream_seek_impl(DbRamStream* rs, int32_t rel_off) {
    ++g_stat_ram_seeks;
    int32_t target = rs->header_base + rel_off;
    if (target < 0) target = 0;
    if (target > rs->file_size) target = rs->file_size;
    if (target >= rs->win_base && target <= rs->win_base + rs->win_len) {
        rs->win_pos = target - rs->win_base;
    } else {
        rs->win_base = target;
        rs->win_pos  = 0;
        rs->win_len  = 0;
    }
    return true;
}

static inline int32_t ram_stream_tell_impl(const DbRamStream* rs) {
    return (rs->win_base + rs->win_pos) - rs->header_base;
}

static inline bool ram_stream_eof_impl(const DbRamStream* rs) {
    return (rs->win_base + rs->win_pos) >= rs->file_size;
}

// ---- FILE_STREAM & INPUT_STREAM Detour Trampolines -------------------------
using FsOpenFn      = bool    (__thiscall*)(void* fs, void* dir, void* name, void* ext, void* mode_ptr, uint32_t ver);
using FsReadFn      = bool    (__thiscall*)(void* fs, void* dst, int32_t n, int32_t* out_got);
using FsCloseFn     = void    (__thiscall*)(void* stream_sub);
using FsSeekFn      = bool    (__thiscall*)(void* stream_sub, int32_t offset);
using FsTellFn      = int32_t (__thiscall*)(void* stream_sub);
using FsResetBufFn  = void    (__thiscall*)(void* fs);
using FsIsEofFn     = bool    (__thiscall*)(void* fs);
using FsGetSizeFn   = int32_t (__thiscall*)(void* fs);
using FsRawIoFn     = uint32_t(__thiscall*)(void* fs, void* buf, uint32_t size, uint32_t count);
using CrtFtellFn    = int32_t (__cdecl*)(void* fp);
using CrtFseekFn    = int32_t (__cdecl*)(void* fp, int32_t offset, int32_t origin);

using ReadU8Fn      = bool    (__thiscall*)(void* stream, uint8_t* out);
using ReadU16Fn     = bool    (__thiscall*)(void* stream, uint16_t* out);
using ReadI16Fn     = bool    (__thiscall*)(void* stream, int16_t* out);
using ReadI32Fn     = bool    (__thiscall*)(void* stream, int32_t* out);
using ReadExactFn   = bool    (__thiscall*)(void* stream, void* dst, int32_t n);

static FsOpenFn     g_orig_fs_open      = nullptr;
static FsReadFn     g_orig_fs_read      = nullptr;
static FsCloseFn    g_orig_fs_close     = nullptr;
static FsSeekFn     g_orig_fs_seek      = nullptr;
static FsTellFn     g_orig_fs_tell      = nullptr;
static FsResetBufFn g_orig_fs_reset_buf = nullptr;
static FsIsEofFn    g_orig_fs_is_eof    = nullptr;
static FsGetSizeFn  g_orig_fs_get_size  = nullptr;
static FsRawIoFn    g_orig_fs_raw_fwrite= nullptr;
static FsRawIoFn    g_orig_fs_raw_fread = nullptr;
using CrtFcloseFn = int32_t (__cdecl*)(void* fp);

// ============================================================================
// 3a-v55. In-Memory Read/Write RAM-Disk for Temp DATA_FILE .cmt Streams
//   Eliminates 39,000+ New-Game & 6,400–15,000+/week CreateFileW/WriteFile/CloseHandle
//   cycles on injury_histories_id/dt.cmt, player_stats_hist_id/dt.cmt, etc. (HOT #1 New Game
//   = 9.2%, HOT #3 weekly = 7%, HANG_WATCH 0x00D8F8A4/0x00D8AB09).
//   100% coherent: flushes dirty entries automatically on Save Game (deflateInit_),
//   external _wfsopen, CopyFileW/MoveFileW, and clears cleanly on DeleteFileW,
//   DATABASE::clear, New Game, RGM::load, and DLL_PROCESS_DETACH.
// ============================================================================
static constexpr uint32_t CMT_RAMDISK_MAX_FILES        = 64u;
static constexpr uint32_t CMT_RAMDISK_MAX_STREAMS      = 16u;
static constexpr uint32_t CMT_RAMDISK_ATTACH_MAX_BYTES = 24u * 1024u * 1024u;
static constexpr uint32_t CMT_RAMDISK_MAX_FILE_BYTES   = 32u * 1024u * 1024u;
static constexpr uint64_t CMT_RAMDISK_MAX_TOTAL_BYTES  = 64ull * 1024ull * 1024ull;

static inline uint32_t cmt_ramdisk_effective_max_file_bytes() {
    return (g_cmt_test_max_file_bytes_override != 0u) ? g_cmt_test_max_file_bytes_override : CMT_RAMDISK_MAX_FILE_BYTES;
}

struct CmtRamFile {
    bool        active;
    bool        dirty;
    bool        evicted;
    bool        big_endian;
    int32_t     open_count;
    uint32_t    lru_seq;
    wchar_t     norm_path[512];
    wchar_t     name_w[96];
    wchar_t     ext_w[32];
    uint16_t    name_len;
    uint16_t    ext_len;
    const void* last_dir;
    const void* last_name;
    const void* last_ext;
    const void* last_name_sd;
    const void* last_ext_node;
    uint8_t*    buf;
    int32_t     size;
    int32_t     cap;
    int32_t     header_base;
    uint32_t    ext_hash;
    uint32_t    flags_54;
    uint16_t    file_ver;
};

struct CmtOpenStream {
    volatile uint32_t active;
    void*             fs;
    DWORD             owner_tid;
    CmtRamFile*       file;
    int32_t           pos;       // absolute file byte offset [0..]
    bool              read_only; // v58: true for virtual "rb" opens (prevents accidental writes)
};

static CmtRamFile               g_cmt_files[CMT_RAMDISK_MAX_FILES]     = {};
static CmtOpenStream            g_cmt_streams[CMT_RAMDISK_MAX_STREAMS] = {};
static CmtOpenStream* volatile  g_mru_cmt                              = nullptr;
static volatile LONG            g_cmt_open_cnt                         = 0;
static volatile LONG            g_cmt_file_cnt                         = 0;
static uint64_t                 g_cmt_total_bytes                      = 0;
static uint32_t                 g_cmt_lru_clock                        = 0;
static uint32_t                 g_virtual_cmt_fp_sentinel              = 0x434D5452u; // "CMTR"

static bool cmt_ramdisk_flush_entry_force_locked(CmtRamFile* f, bool force) {
    if (!f || !f->active || (!force && !f->dirty)) return true;
    if (!f->norm_path[0]) { f->dirty = false; return true; }
    fs_ensure_parent_dirs_w(f->norm_path);
    HANDLE h = CreateFileW(f->norm_path, GENERIC_WRITE, FILE_SHARE_READ, nullptr,
                           CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        fs_clear_readonly_w(f->norm_path);
        h = CreateFileW(f->norm_path, GENERIC_WRITE, FILE_SHARE_READ, nullptr,
                        CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    }
    if (h == INVALID_HANDLE_VALUE) return false;
    bool ok = true;
    int32_t off = 0;
    while (off < f->size) {
        DWORD chunk = static_cast<DWORD>((f->size - off > 1048576) ? 1048576 : (f->size - off));
        DWORD written = 0;
        if (!WriteFile(h, f->buf + off, chunk, &written, nullptr) || written == 0) {
            ok = false;
            break;
        }
        off += static_cast<int32_t>(written);
    }
    CloseHandle(h);
    if (ok && off == f->size) {
        f->dirty = false;
        ++g_stat_cmt_flushes;
        return true;
    }
    return false;
}

static bool cmt_ramdisk_flush_entry_locked(CmtRamFile* f) {
    return cmt_ramdisk_flush_entry_force_locked(f, false);
}

static void cmt_ramdisk_free_entry_locked(CmtRamFile* f) {
    if (!f || !f->active) return;
    if (f->buf) {
        if (g_cmt_total_bytes >= static_cast<uint64_t>(f->cap)) {
            g_cmt_total_bytes -= static_cast<uint64_t>(f->cap);
        } else {
            g_cmt_total_bytes = 0;
        }
        HeapFree(GetProcessHeap(), 0, f->buf);
    }
    memset(f, 0, sizeof(*f));
    InterlockedDecrement(&g_cmt_file_cnt);
}

static void cmt_ramdisk_evict_lru_idle_locked(uint64_t need_bytes, bool need_slot) {
    for (;;) {
        bool over_mem  = (g_cmt_total_bytes + need_bytes > CMT_RAMDISK_MAX_TOTAL_BYTES);
        bool over_slot = need_slot && (g_cmt_file_cnt >= static_cast<LONG>(CMT_RAMDISK_MAX_FILES));
        if (!over_mem && !over_slot) break;
        CmtRamFile* victim = nullptr;
        for (uint32_t i = 0u; i < CMT_RAMDISK_MAX_FILES; ++i) {
            CmtRamFile& e = g_cmt_files[i];
            if (!e.active || e.open_count > 0) continue;
            if (!victim || e.lru_seq < victim->lru_seq) victim = &e;
        }
        if (!victim) break;
        cmt_ramdisk_flush_entry_locked(victim);
        cmt_ramdisk_free_entry_locked(victim);
    }
}

static bool cmt_ramdisk_grow_locked(CmtRamFile* f, int32_t min_size) {
    if (!f || !f->active || min_size < 0) return false;
    if (min_size <= f->cap) return true;
    const uint32_t max_bytes = cmt_ramdisk_effective_max_file_bytes();
    if (static_cast<uint32_t>(min_size) > max_bytes) return false;
    int32_t base_cap = (max_bytes < 4096u) ? static_cast<int32_t>(max_bytes) : 4096;
    if (base_cap < 1) base_cap = 1;
    int32_t new_cap = (f->cap >= base_cap) ? f->cap : base_cap;
    while (new_cap < min_size) {
        if (static_cast<uint32_t>(new_cap) >= (max_bytes / 2u)) {
            new_cap = static_cast<int32_t>(max_bytes);
            break;
        }
        new_cap *= 2;
    }
    const uint64_t delta = static_cast<uint64_t>(new_cap - f->cap);
    if (g_cmt_total_bytes + delta > CMT_RAMDISK_MAX_TOTAL_BYTES) {
        cmt_ramdisk_evict_lru_idle_locked(delta, false);
    }
    uint8_t* nb = f->buf
        ? reinterpret_cast<uint8_t*>(HeapReAlloc(GetProcessHeap(), 0, f->buf, static_cast<SIZE_T>(new_cap)))
        : reinterpret_cast<uint8_t*>(HeapAlloc(GetProcessHeap(), 0, static_cast<SIZE_T>(new_cap)));
    if (!nb) return false;
    g_cmt_total_bytes += delta;
    f->buf = nb;
    f->cap = new_cap;
    return true;
}

static inline CmtOpenStream* cmt_stream_find(void* fs) {
    if (g_cmt_open_cnt <= 0 || !fs) return nullptr;
    CmtOpenStream* mru = g_mru_cmt;
    if (mru && mru->active && mru->fs == fs) return mru;
    for (uint32_t i = 0u; i < CMT_RAMDISK_MAX_STREAMS; ++i) {
        if (g_cmt_streams[i].active && g_cmt_streams[i].fs == fs) {
            g_mru_cmt = &g_cmt_streams[i];
            return &g_cmt_streams[i];
        }
    }
    return nullptr;
}

static bool cmt_stream_detach(void* fs) {
    if (g_cmt_open_cnt <= 0 || !fs) return false;
    ram_ensure_cs();
    EnterCriticalSection(&g_ram_cs);
    CmtOpenStream* slot = nullptr;
    for (uint32_t i = 0u; i < CMT_RAMDISK_MAX_STREAMS; ++i) {
        if (g_cmt_streams[i].active && g_cmt_streams[i].fs == fs) { slot = &g_cmt_streams[i]; break; }
    }
    if (!slot) {
        LeaveCriticalSection(&g_ram_cs);
        return false;
    }
    CmtRamFile* f = slot->file;
    if (g_mru_cmt == slot) g_mru_cmt = nullptr;
    slot->active = 0u;
    MemoryBarrier();
    slot->fs   = nullptr;
    slot->file = nullptr;
    slot->pos  = 0;
    InterlockedDecrement(&g_cmt_open_cnt);
    if (f && f->active) {
        if (f->open_count > 0) --f->open_count;
        if (f->evicted && f->open_count <= 0) {
            cmt_ramdisk_free_entry_locked(f);
        }
    }
    LeaveCriticalSection(&g_ram_cs);
    return true;
}

static CmtOpenStream* cmt_attach_stream_locked(void* fs, CmtRamFile* f, int32_t start_pos,
                                               uint32_t mode_val, bool write_fs_fields, bool read_only = false) {
    CmtOpenStream* slot = nullptr;
    for (uint32_t i = 0u; i < CMT_RAMDISK_MAX_STREAMS; ++i) {
        if (!g_cmt_streams[i].active) { slot = &g_cmt_streams[i]; break; }
    }
    if (!slot) return nullptr;
    slot->fs        = fs;
    slot->owner_tid = perf_fast_tid();
    slot->file      = f;
    slot->pos       = start_pos;
    slot->read_only = read_only;
    ++f->open_count;
    f->lru_seq      = ++g_cmt_lru_clock;
    MemoryBarrier();
    slot->active    = 1u;
    InterlockedIncrement(&g_cmt_open_cnt);
    g_mru_cmt = slot;

    uint8_t* p = reinterpret_cast<uint8_t*>(fs);
    if (write_fs_fields) {
        *reinterpret_cast<void**>(p + 0x10)    = &g_virtual_cmt_fp_sentinel;
        p[0x14]                                = 0u;
        *reinterpret_cast<uint32_t*>(p + 0x18) = mode_val;
        *reinterpret_cast<uint32_t*>(p + 0x20) = 0u;
        *reinterpret_cast<uint32_t*>(p + 0x24) = 0u;
        *reinterpret_cast<uint32_t*>(p + 0x30) = f->ext_hash;
        *reinterpret_cast<uint16_t*>(p + 0x34) = f->file_ver;
        p[0x36]                                = 0u;
        *reinterpret_cast<int32_t*>(p + 0x38)  = f->header_base;
        p[0x3C]                                = 0u; // unbuffered -> routes all reads/writes through hooks
        *reinterpret_cast<uint32_t*>(p + 0x54) = f->flags_54;
    } else {
        *reinterpret_cast<void**>(p + 0x10)    = &g_virtual_cmt_fp_sentinel;
        *reinterpret_cast<uint32_t*>(p + 0x20) = 0u;
        *reinterpret_cast<uint32_t*>(p + 0x24) = 0u;
        p[0x3C]                                = 0u;
    }
    return slot;
}

static bool cmt_ramdisk_attach_buffer(void* fs, const void* dir, const void* name, const void* ext,
                                      const void* name_sd, const void* ext_node,
                                      const wchar_t* wpath, const wchar_t* name_w, const wchar_t* ext_w,
                                      const uint8_t* init_data, int32_t init_size, int32_t cur_pos,
                                      int32_t header_base, uint32_t ext_hash, uint16_t file_ver,
                                      uint32_t flags_54, bool big_endian, uint32_t mode_val,
                                      bool write_fs_fields, bool read_only = false) {
    if (!fs || !wpath || !wpath[0] || init_size < 0 || cur_pos < 0 || header_base < 0) return false;
    const uint32_t max_bytes = cmt_ramdisk_effective_max_file_bytes();
    if (static_cast<uint32_t>(init_size) > max_bytes) return false;
    wchar_t norm[512];
    ram_norm_wpath(wpath, norm, 512);
    int32_t init_cap = (max_bytes < 4096u) ? static_cast<int32_t>(max_bytes) : 4096;
    if (init_cap < 1) init_cap = 1;
    while (init_cap < init_size) {
        if (static_cast<uint32_t>(init_cap) >= (max_bytes / 2u)) {
            init_cap = static_cast<int32_t>(max_bytes);
            break;
        }
        init_cap *= 2;
    }

    ram_ensure_cs();
    EnterCriticalSection(&g_ram_cs);
    // Reuse existing entry with same norm_path if present (shouldn't happen normally, defensive)
    CmtRamFile* slot = nullptr;
    for (uint32_t i = 0u; i < CMT_RAMDISK_MAX_FILES; ++i) {
        if (g_cmt_files[i].active && !g_cmt_files[i].evicted && wcscmp(g_cmt_files[i].norm_path, norm) == 0) {
            slot = &g_cmt_files[i];
            if (slot->open_count == 0 && !slot->dirty) {
                if (init_size > slot->cap && !cmt_ramdisk_grow_locked(slot, init_size)) {
                    LeaveCriticalSection(&g_ram_cs);
                    return false;
                }
                if (init_size > 0 && init_data) memcpy(slot->buf, init_data, static_cast<size_t>(init_size));
                slot->size = init_size;
                slot->dirty = false;
            }
            if (name_w && name_w[0]) {
                wcsncpy(slot->name_w, name_w, 95); slot->name_w[95] = L'\0';
                slot->name_len = static_cast<uint16_t>(wcslen(slot->name_w));
            }
            if (ext_w && ext_w[0]) {
                wcsncpy(slot->ext_w, ext_w, 31); slot->ext_w[31] = L'\0';
                slot->ext_len = static_cast<uint16_t>(wcslen(slot->ext_w));
            }
            slot->last_dir      = dir;
            slot->last_name     = name;
            slot->last_ext      = ext;
            slot->last_name_sd  = name_sd;
            slot->last_ext_node = ext_node;
            CmtOpenStream* st = cmt_attach_stream_locked(fs, slot, cur_pos, mode_val, write_fs_fields, read_only);
            LeaveCriticalSection(&g_ram_cs);
            return st != nullptr;
        }
    }

    cmt_ramdisk_evict_lru_idle_locked(static_cast<uint64_t>(init_cap), true);
    for (uint32_t i = 0u; i < CMT_RAMDISK_MAX_FILES; ++i) {
        if (!g_cmt_files[i].active) { slot = &g_cmt_files[i]; break; }
    }
    if (!slot) {
        LeaveCriticalSection(&g_ram_cs);
        return false;
    }
    uint8_t* buf = reinterpret_cast<uint8_t*>(HeapAlloc(GetProcessHeap(), 0, static_cast<SIZE_T>(init_cap)));
    if (!buf) {
        LeaveCriticalSection(&g_ram_cs);
        return false;
    }
    if (init_size > 0 && init_data) memcpy(buf, init_data, static_cast<size_t>(init_size));

    memset(slot, 0, sizeof(*slot));
    slot->active        = true;
    slot->dirty         = false;
    slot->evicted       = false;
    slot->big_endian    = big_endian;
    slot->open_count    = 0;
    slot->lru_seq       = ++g_cmt_lru_clock;
    wcsncpy(slot->norm_path, norm, 511); slot->norm_path[511] = L'\0';
    if (name_w && name_w[0]) { wcsncpy(slot->name_w, name_w, 95); slot->name_w[95] = L'\0'; slot->name_len = static_cast<uint16_t>(wcslen(slot->name_w)); }
    if (ext_w  && ext_w[0])  { wcsncpy(slot->ext_w,  ext_w,  31); slot->ext_w[31]  = L'\0'; slot->ext_len  = static_cast<uint16_t>(wcslen(slot->ext_w));  }
    slot->last_dir      = dir;
    slot->last_name     = name;
    slot->last_ext      = ext;
    slot->last_name_sd  = name_sd;
    slot->last_ext_node = ext_node;
    slot->buf           = buf;
    slot->size          = init_size;
    slot->cap           = init_cap;
    slot->header_base   = header_base;
    slot->ext_hash      = ext_hash;
    slot->flags_54      = flags_54;
    slot->file_ver      = file_ver;
    g_cmt_total_bytes  += static_cast<uint64_t>(init_cap);
    InterlockedIncrement(&g_cmt_file_cnt);

    CmtOpenStream* st = cmt_attach_stream_locked(fs, slot, cur_pos, mode_val, write_fs_fields, read_only);
    if (!st) {
        cmt_ramdisk_free_entry_locked(slot);
        LeaveCriticalSection(&g_ram_cs);
        return false;
    }
    LeaveCriticalSection(&g_ram_cs);
    return true;
}

static bool cmt_ramdisk_try_virtual_open(void* fs, const void* dir, const void* name, const void* ext,
                                         uint32_t ver, uint32_t mode_val, bool read_only = false) {
    if (!fs || !name || !ext || g_cmt_file_cnt <= 0) return false;
    const uint16_t want_ver  = static_cast<uint16_t>(ver & 0xFFFFu);
    const void* cur_name_sd  = is_plausible_ptr(name) ? *reinterpret_cast<const void* const*>(reinterpret_cast<const uint8_t*>(name) + 8) : nullptr;
    const void* cur_ext_node = is_plausible_ptr(ext)  ? *reinterpret_cast<const void* const*>(ext) : nullptr;

    ram_ensure_cs();
    EnterCriticalSection(&g_ram_cs);
    // Fast-Path A: O(1) pointer-tuple + ABA-safe inline wchar content verification!
    // Prevents catastrophic aliasing when FM 2006 mutates a ref_cnt==1 FM_STRING in place
    // or mimalloc recycles the same StringData* address (e.g. "fixtures_2025" -> "fixtures_2026")!
    if (dir && cur_name_sd) {
        for (uint32_t i = 0u; i < CMT_RAMDISK_MAX_FILES; ++i) {
            CmtRamFile& e = g_cmt_files[i];
            if (e.active && !e.evicted && e.name_len > 0u &&
                e.last_dir == dir && e.last_name == name && e.last_ext == ext &&
                e.last_name_sd == cur_name_sd && e.last_ext_node == cur_ext_node &&
                perf_fm_wstr_equals_lower(name, e.name_w, e.name_len, false, false) &&
                perf_fm_wstr_equals_lower(cur_ext_node, e.ext_w, e.ext_len, true, true)) {
                const int32_t start_pos = read_only ? e.header_base : e.size;
                bool ok = (want_ver == 0u || want_ver == e.file_ver)
                              ? (cmt_attach_stream_locked(fs, &e, start_pos, mode_val, true, read_only) != nullptr)
                              : false;
                if (ok) {
                    ++g_stat_cmt_vopens;
                    if (read_only) ++g_stat_cmt_rb_vopens;
                }
                LeaveCriticalSection(&g_ram_cs);
                return ok;
            }
        }
    }
    LeaveCriticalSection(&g_ram_cs);

    // Fast-Path B: string match strictly for .cmt extension + matching dir or unique name
    wchar_t name_w[96];
    wchar_t ext_w[32];
    if (!perf_extract_fm_wstr_lower(cur_ext_node, ext_w, 32, true)) return false;
    if (wcscmp(ext_w, L"cmt") != 0 && wcscmp(ext_w, L".cmt") != 0) return false;
    if (!perf_extract_fm_wstr_lower(name, name_w, 96, false)) return false;

    EnterCriticalSection(&g_ram_cs);
    CmtRamFile* hit = nullptr;
    int match_cnt = 0;
    for (uint32_t i = 0u; i < CMT_RAMDISK_MAX_FILES; ++i) {
        CmtRamFile& e = g_cmt_files[i];
        if (!e.active || e.evicted) continue;
        if (wcscmp(e.name_w, name_w) == 0) {
            if (e.last_dir == dir) { hit = &e; match_cnt = 1; break; }
            hit = &e;
            ++match_cnt;
        }
    }
    bool ok = false;
    if (hit && match_cnt == 1 && (want_ver == 0u || want_ver == hit->file_ver)) {
        const int32_t start_pos = read_only ? hit->header_base : hit->size;
        ok = (cmt_attach_stream_locked(fs, hit, start_pos, mode_val, true, read_only) != nullptr);
        if (ok) {
            hit->last_dir      = dir;
            hit->last_name     = name;
            hit->last_ext      = ext;
            hit->last_name_sd  = cur_name_sd;
            hit->last_ext_node = cur_ext_node;
            ++g_stat_cmt_vopens;
            if (read_only) ++g_stat_cmt_rb_vopens;
        }
    }
    LeaveCriticalSection(&g_ram_cs);
    return ok;
}

static bool cmt_stream_read_impl(CmtOpenStream* cs, void* dst, int32_t n, int32_t* out_got) {
    if (n <= 0) {
        if (out_got) *out_got = 0;
        return true;
    }
    ram_ensure_cs();
    EnterCriticalSection(&g_ram_cs);
    CmtRamFile* f = cs->file;
    int32_t take = 0;
    if (f && f->active && cs->pos >= 0 && cs->pos < f->size) {
        int32_t avail = f->size - cs->pos;
        take = (n < avail) ? n : avail;
        if (take == 1)      { *reinterpret_cast<uint8_t*>(dst) = f->buf[cs->pos]; }
        else if (take == 2) { memcpy(dst, f->buf + cs->pos, 2); }
        else if (take == 4) { memcpy(dst, f->buf + cs->pos, 4); }
        else                { memcpy(dst, f->buf + cs->pos, static_cast<size_t>(take)); }
        cs->pos += take;
        f->lru_seq = ++g_cmt_lru_clock;
        ++g_stat_cmt_rw_ops;
    }
    LeaveCriticalSection(&g_ram_cs);
    if (out_got) *out_got = take;
    return take > 0;
}

static uint32_t cmt_stream_raw_fread_impl(CmtOpenStream* cs, void* dst, uint32_t size, uint32_t count) {
    if (!cs || !dst || size == 0u || count == 0u) return 0u;
    ram_ensure_cs();
    EnterCriticalSection(&g_ram_cs);
    CmtRamFile* f = cs->file;
    uint32_t elems = 0u;
    if (f && f->active && cs->pos >= 0 && cs->pos < f->size) {
        uint32_t avail = static_cast<uint32_t>(f->size - cs->pos);
        elems = avail / size;
        if (elems > count) elems = count;
        uint32_t bytes = elems * size;
        if (bytes > 0u) {
            memcpy(dst, f->buf + cs->pos, static_cast<size_t>(bytes));
            cs->pos += static_cast<int32_t>(bytes);
            f->lru_seq = ++g_cmt_lru_clock;
            ++g_stat_cmt_rw_ops;
        }
    }
    LeaveCriticalSection(&g_ram_cs);
    return elems;
}

// v59: Seamless spill-to-disk when a .cmt file grows beyond cmt_ramdisk_effective_max_file_bytes()
// (e.g. player_stats_hist_dt.cmt crossing 24/32 MB in multi-season huge-DB saves).
// Flushes full RAM buffer to disk, reopens EVERY active CmtOpenStream with a real FILE* positioned at
// its exact byte offset, detaches all streams from RAM-disk, and frees the RAM entry so the pending
// write and all subsequent reads/writes proceed natively on disk with zero truncation!
static bool cmt_stream_spill_file_to_disk_locked(CmtRamFile* f) {
    if (!f || !f->active || !f->norm_path[0]) return false;
    if (g_in_fm2006_host && !g_orig_crt_wfsopen) return false;
    if (!cmt_ramdisk_flush_entry_force_locked(f, true)) return false;

    CmtOpenStream* refs[CMT_RAMDISK_MAX_STREAMS] = {};
    void*          fps[CMT_RAMDISK_MAX_STREAMS]  = {};
    uint32_t       n_refs = 0u;
    for (uint32_t i = 0u; i < CMT_RAMDISK_MAX_STREAMS; ++i) {
        if (g_cmt_streams[i].active && g_cmt_streams[i].file == f) {
            refs[n_refs++] = &g_cmt_streams[i];
        }
    }

    auto close_fp = [](void* fp) {
        if (!fp) return;
        if (g_in_fm2006_host) reinterpret_cast<CrtFcloseFn>(0x00D7F129u)(fp);
        else fclose(static_cast<FILE*>(fp));
    };

    for (uint32_t i = 0u; i < n_refs; ++i) {
        const wchar_t* mode_w = refs[i]->read_only ? L"rb" : L"r+b";
        void* fp = g_in_fm2006_host
            ? g_orig_crt_wfsopen(f->norm_path, mode_w)
            : static_cast<void*>(_wfopen(f->norm_path, mode_w));
        if (!fp) {
            for (uint32_t j = 0u; j < i; ++j) close_fp(fps[j]);
            return false;
        }
        int seek_rc = g_in_fm2006_host
            ? reinterpret_cast<CrtFseekFn>(0x00D80CA4u)(fp, refs[i]->pos, 0 /*SEEK_SET*/)
            : fseek(static_cast<FILE*>(fp), refs[i]->pos, SEEK_SET);
        if (seek_rc != 0) {
            close_fp(fp);
            for (uint32_t j = 0u; j < i; ++j) close_fp(fps[j]);
            return false;
        }
        fps[i] = fp;
    }

    const int32_t old_size = f->size;
    wchar_t spilled_path[512];
    wcsncpy(spilled_path, f->norm_path, 511);
    spilled_path[511] = L'\0';

    for (uint32_t i = 0u; i < n_refs; ++i) {
        CmtOpenStream* st = refs[i];
        void* fs = st->fs;
        if (is_plausible_ptr(fs)) {
            *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(fs) + 0x10) = fps[i];
        }
        if (g_mru_cmt == st) g_mru_cmt = nullptr;
        st->active = 0u;
        MemoryBarrier();
        st->fs        = nullptr;
        st->file      = nullptr;
        st->pos       = 0;
        st->read_only = false;
        InterlockedDecrement(&g_cmt_open_cnt);
    }

    f->open_count = 0;
    cmt_ramdisk_free_entry_locked(f);
    const uint64_t spills = ++g_stat_cmt_spills;
    if (spills <= 32u) {
        char p8[300] = {};
        fs_wpath_to_utf8(spilled_path, p8, sizeof(p8));
        log_newgame_diag("CMT_RAMDISK_SPILL_TO_DISK #%llu: size=%d streams=%u path='%s'",
                         static_cast<unsigned long long>(spills), old_size, n_refs, p8);
    }
    return true;
}

static uint32_t cmt_stream_raw_fwrite_impl(CmtOpenStream* cs, const void* src, uint32_t size, uint32_t count,
                                           bool* out_spilled = nullptr) {
    if (out_spilled) *out_spilled = false;
    if (!cs || !src || size == 0u || count == 0u) return 0u;
    const uint64_t total64 = static_cast<uint64_t>(size) * static_cast<uint64_t>(count);
    ram_ensure_cs();
    EnterCriticalSection(&g_ram_cs);
    CmtRamFile* f = cs->file;
    uint32_t ret = 0u;
    bool spilled = false;
    if (f && f->active && cs->pos >= 0) {
        const uint32_t max_bytes = cmt_ramdisk_effective_max_file_bytes();
        const uint64_t end64 = static_cast<uint64_t>(cs->pos) + total64;
        bool need_spill = (end64 > static_cast<uint64_t>(max_bytes)) || (end64 > 0x7FFFFFFFull);
        if (!need_spill) {
            const int32_t end_pos = static_cast<int32_t>(end64);
            if (cmt_ramdisk_grow_locked(f, end_pos)) {
                if (cs->pos > f->size) {
                    memset(f->buf + f->size, 0, static_cast<size_t>(cs->pos - f->size));
                }
                memcpy(f->buf + cs->pos, src, static_cast<size_t>(total64));
                cs->pos = end_pos;
                if (end_pos > f->size) f->size = end_pos;
                f->dirty   = true;
                f->lru_seq = ++g_cmt_lru_clock;
                ++g_stat_cmt_rw_ops;
                ret = count;
            } else {
                need_spill = true;
            }
        }
        if (need_spill) {
            spilled = cmt_stream_spill_file_to_disk_locked(f);
        }
    }
    LeaveCriticalSection(&g_ram_cs);
    if (out_spilled) *out_spilled = spilled;
    return ret;
}

static void cmt_ramdisk_flush_all(bool evict_idle) {
    if (!g_ram_cs_init || g_cmt_file_cnt <= 0) return;
    EnterCriticalSection(&g_ram_cs);
    for (uint32_t i = 0u; i < CMT_RAMDISK_MAX_FILES; ++i) {
        CmtRamFile& e = g_cmt_files[i];
        if (!e.active) continue;
        if (e.dirty) cmt_ramdisk_flush_entry_locked(&e);
        if (evict_idle && e.open_count <= 0) {
            cmt_ramdisk_free_entry_locked(&e);
        }
    }
    LeaveCriticalSection(&g_ram_cs);
}

static void cmt_ramdisk_clear_all(bool flush_dirty) {
    if (!g_ram_cs_init) return;
    EnterCriticalSection(&g_ram_cs);
    for (uint32_t i = 0u; i < CMT_RAMDISK_MAX_STREAMS; ++i) {
        if (g_cmt_streams[i].active) {
            if (g_mru_cmt == &g_cmt_streams[i]) g_mru_cmt = nullptr;
            void* old_fs = g_cmt_streams[i].fs;
            g_cmt_streams[i].active = 0u;
            MemoryBarrier();
            g_cmt_streams[i].fs   = nullptr;
            g_cmt_streams[i].file = nullptr;
            g_cmt_streams[i].pos  = 0;
            InterlockedDecrement(&g_cmt_open_cnt);
            if (is_plausible_ptr(old_fs)) {
                *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(old_fs) + 0x10) = nullptr;
            }
        }
    }
    for (uint32_t i = 0u; i < CMT_RAMDISK_MAX_FILES; ++i) {
        CmtRamFile& e = g_cmt_files[i];
        if (!e.active) continue;
        e.open_count = 0;
        if (flush_dirty && e.dirty) cmt_ramdisk_flush_entry_locked(&e);
        cmt_ramdisk_free_entry_locked(&e);
    }
    LeaveCriticalSection(&g_ram_cs);
}

static void cmt_ramdisk_sync_path(const wchar_t* wpath, bool flush_if_dirty, bool evict_entry) {
    if (!g_ram_cs_init || g_cmt_file_cnt <= 0 || !wpath || !wpath[0] || !fs_is_cmt_wpath(wpath)) return;
    wchar_t norm[512];
    ram_norm_wpath(wpath, norm, 512);
    EnterCriticalSection(&g_ram_cs);
    for (uint32_t i = 0u; i < CMT_RAMDISK_MAX_FILES; ++i) {
        CmtRamFile& e = g_cmt_files[i];
        if (!e.active || e.evicted) continue;
        if (wcscmp(e.norm_path, norm) == 0) {
            if (flush_if_dirty && e.dirty) cmt_ramdisk_flush_entry_locked(&e);
            if (evict_entry) {
                if (e.open_count <= 0) cmt_ramdisk_free_entry_locked(&e);
                else e.evicted = true;
            }
            break;
        }
    }
    LeaveCriticalSection(&g_ram_cs);
}

static void cmt_ramdisk_on_external_wfsopen(const wchar_t* filename, const wchar_t* mode) {
    if (g_cmt_file_cnt <= 0 || !filename || !fs_is_cmt_wpath(filename)) return;
    const bool is_trunc = (mode && wcschr(mode, L'w') != nullptr);
    const bool is_mut   = (mode && (is_trunc || wcschr(mode, L'+') != nullptr || wcschr(mode, L'a') != nullptr));
    // For truncating 'w' open: evict without flushing old data; for '+'/'a': flush then evict; for 'rb': flush only!
    cmt_ramdisk_sync_path(filename, !is_trunc, is_mut);
}

// MSLU (.data function-pointer slot) coherency wrappers for DeleteFileW / CopyFileW / MoveFileW
// v0.5.9-fix: Strictly chain to any previously installed hook (e.g. Save Armor hook_sa_DeleteFileW /
// hook_sa_MoveFileW!) instead of clobbering 0x0131F0B8 / 0x0131F110 and calling raw Win32 APIs!
using FnCmtDeleteFileW_t = BOOL (WINAPI*)(LPCWSTR);
using FnCmtCopyFileW_t   = BOOL (WINAPI*)(LPCWSTR, LPCWSTR, BOOL);
using FnCmtMoveFileW_t   = BOOL (WINAPI*)(LPCWSTR, LPCWSTR);

static FnCmtDeleteFileW_t g_orig_cmt_delete_file_w = nullptr;
static FnCmtCopyFileW_t   g_orig_cmt_copy_file_w   = nullptr;
static FnCmtMoveFileW_t   g_orig_cmt_move_file_w   = nullptr;

static BOOL WINAPI hook_cmt_delete_file_w(LPCWSTR lpFileName) {
    if (lpFileName) hdb_stat_cache_invalidate_path(lpFileName);
    if (g_cmt_file_cnt > 0 && lpFileName) cmt_ramdisk_sync_path(lpFileName, false, true);
    return g_orig_cmt_delete_file_w ? g_orig_cmt_delete_file_w(lpFileName) : DeleteFileW(lpFileName);
}
static BOOL WINAPI hook_cmt_copy_file_w(LPCWSTR lpExistingFileName, LPCWSTR lpNewFileName, BOOL bFailIfExists) {
    if (lpNewFileName) hdb_stat_cache_invalidate_path(lpNewFileName);
    if (g_cmt_file_cnt > 0) {
        if (lpExistingFileName) cmt_ramdisk_sync_path(lpExistingFileName, true, false);
        if (lpNewFileName)      cmt_ramdisk_sync_path(lpNewFileName, false, true);
    }
    return g_orig_cmt_copy_file_w
        ? g_orig_cmt_copy_file_w(lpExistingFileName, lpNewFileName, bFailIfExists)
        : CopyFileW(lpExistingFileName, lpNewFileName, bFailIfExists);
}
static BOOL WINAPI hook_cmt_move_file_w(LPCWSTR lpExistingFileName, LPCWSTR lpNewFileName) {
    if (lpExistingFileName) hdb_stat_cache_invalidate_path(lpExistingFileName);
    if (lpNewFileName)      hdb_stat_cache_invalidate_path(lpNewFileName);
    if (g_cmt_file_cnt > 0) {
        if (lpExistingFileName) cmt_ramdisk_sync_path(lpExistingFileName, true, true);
        if (lpNewFileName)      cmt_ramdisk_sync_path(lpNewFileName, false, true);
    }
    return g_orig_cmt_move_file_w
        ? g_orig_cmt_move_file_w(lpExistingFileName, lpNewFileName)
        : MoveFileW(lpExistingFileName, lpNewFileName);
}

static inline int cmt_patch_mslu_slot_chained_pure(uintptr_t* slot, uintptr_t exp_stub,
                                                   void* fn_ptr, void** out_prev_fn) {
    if (!slot || !fn_ptr) return 0;
    uintptr_t cur = *slot;
    if (cur == reinterpret_cast<uintptr_t>(fn_ptr)) return 1; // already installed
    if (cur != exp_stub && cur < 0x10000000u) return 0;        // accept resolver stub or resolved/hooked addr
    if (out_prev_fn) {
        *out_prev_fn = (cur != exp_stub && cur >= 0x10000000u) ? reinterpret_cast<void*>(cur) : nullptr;
    }
    DWORD old = 0;
    if (!VirtualProtect(slot, 4, PAGE_READWRITE, &old)) return 0;
    *slot = reinterpret_cast<uintptr_t>(fn_ptr);
    VirtualProtect(slot, 4, old, &old);
    return 1;
}

static int cmt_install_mslu_coherency_hooks() {
    int ok = 0;
    ok += cmt_patch_mslu_slot_chained_pure(reinterpret_cast<uintptr_t*>(0x0131F0B8u), 0x00D90EEBu,
                                           reinterpret_cast<void*>(&hook_cmt_delete_file_w),
                                           reinterpret_cast<void**>(&g_orig_cmt_delete_file_w));
    ok += cmt_patch_mslu_slot_chained_pure(reinterpret_cast<uintptr_t*>(0x0131F0A4u), 0x00D90FEEu,
                                           reinterpret_cast<void*>(&hook_cmt_copy_file_w),
                                           reinterpret_cast<void**>(&g_orig_cmt_copy_file_w));
    ok += cmt_patch_mslu_slot_chained_pure(reinterpret_cast<uintptr_t*>(0x0131F110u), 0x00D9105Du,
                                           reinterpret_cast<void*>(&hook_cmt_move_file_w),
                                           reinterpret_cast<void**>(&g_orig_cmt_move_file_w));
    return ok;
}

// v46: Clean up cached unopened FILE_STREAM* in DATA_FILE<T> (+0x5C for _id, +0x60 for _dt).
// All 16 DATA_FILE<T> template instantiations store [dir+0x5C/0x60]=fs BEFORE calling fs->open(dir, name, ext, 0x014EDB30, ver)
// and forget to clear/delete it when open() returns false, causing a guaranteed NULL-FILE* crash on the very next call!
static bool perf_cleanup_failed_datafile_stream(void* fs, void* dir, void* name, void* ext, bool destroy_native_fs) {
    if (!is_plausible_ptr(fs) || !is_plausible_ptr(dir)) return false;
    const uintptr_t d = reinterpret_cast<uintptr_t>(dir);
    const uintptr_t n = reinterpret_cast<uintptr_t>(name);
    const uintptr_t e = reinterpret_cast<uintptr_t>(ext);
    if (e != d + 0x40u) return false;
    size_t slot_off = 0;
    if (n == d + 0x28u)      slot_off = 0x5Cu;
    else if (n == d + 0x34u) slot_off = 0x60u;
    else return false;

    void** slot_ptr = reinterpret_cast<void**>(d + slot_off);
    if (*slot_ptr != fs) return false;
    void* cur_fp = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(fs) + 0x10);
    if (cur_fp != nullptr) return false;

    // Clear cached slot FIRST so DATA_FILE never reuses a dead FILE_STREAM* on subsequent calls.
    *slot_ptr = nullptr;
    uint32_t cnt = ++g_stat_datafile_leak_cleared;

    // Destroy & free native heap-allocated FILE_STREAM via exact scalar deleting dtor (0x00C5FE50),
    // matching DATA_FILE::close_streams @ 0x007A31A0.
    if (destroy_native_fs) {
        const uint32_t vt0   = *reinterpret_cast<const uint32_t*>(fs);
        const uint32_t vt_sb = *reinterpret_cast<const uint32_t*>(reinterpret_cast<const uint8_t*>(fs) + 0x48);
        if (vt0 == 0x01164C00u && vt_sb == 0x01164BCCu) {
            using FsDeletingDtorFn = void (__thiscall*)(void* stream_sub, uint32_t flags);
            reinterpret_cast<FsDeletingDtorFn>(0x00C5FE50u)(reinterpret_cast<uint8_t*>(fs) + 0x48, 1u);
        }
    }
    if (cnt <= 32u) {
        char p8[300] = {};
        fs_wpath_to_utf8(g_fs_open_last_attempted_wpath, p8, sizeof(p8));
        log_newgame_diag("DATA_FILE_OPEN_FAIL_CLEARED #%u: dir=%p slot=+0x%02X fs=%p path='%s'",
                         cnt, dir, static_cast<unsigned>(slot_off), fs, p8);
    }
    return true;
}

static void __fastcall hook_fs_close(void* stream_sub, void* /*edx*/);

// v59: Derive paired DATA_FILE .cmt path (*_dt.cmt <-> *_id.cmt, case-insensitive).
// Removing only one file leaves stale byte offsets in _id.cmt that later seek mid-record into a
// regrown _dt.cmt -> corrupted DB indices -> Warning: array access out of bounds.
static bool perf_derive_paired_cmt_wpath(const wchar_t* path, wchar_t* out_pair, size_t cap) {
    if (!path || !out_pair || cap < 8u) return false;
    out_pair[0] = L'\0';
    const size_t len = wcslen(path);
    if (len < 7u || len + 1u > cap) return false;
    const wchar_t* suf = path + (len - 7u);
    if (suf[0] != L'_' || suf[3] != L'.') return false;
    auto low = [](wchar_t c) -> wchar_t {
        return (c >= L'A' && c <= L'Z') ? static_cast<wchar_t>(c + (L'a' - L'A')) : c;
    };
    if (low(suf[4]) != L'c' || low(suf[5]) != L'm' || low(suf[6]) != L't') return false;
    const wchar_t c1 = low(suf[1]);
    const wchar_t c2 = low(suf[2]);
    wchar_t r1 = 0, r2 = 0;
    if (c1 == L'd' && c2 == L't')      { r1 = L'i'; r2 = L'd'; }
    else if (c1 == L'i' && c2 == L'd') { r1 = L'd'; r2 = L't'; }
    else return false;
    memcpy(out_pair, path, (len + 1u) * sizeof(wchar_t));
    out_pair[len - 6u] = r1;
    out_pair[len - 5u] = r2;
    return true;
}

static bool perf_rpb_remove_corrupt_cmt_pair_w(const wchar_t* retry_path, bool* out_removed_pair) {
    if (out_removed_pair) *out_removed_pair = false;
    if (!retry_path || !retry_path[0]) return false;
    auto remove_one = [](const wchar_t* p) -> bool {
        if (!p || !p[0]) return false;
        hdb_stat_cache_invalidate_path(p);
        cmt_ramdisk_sync_path(p, false, true);
        DWORD attr = GetFileAttributesW(p);
        if (attr == INVALID_FILE_ATTRIBUTES || (attr & FILE_ATTRIBUTE_DIRECTORY) != 0) {
            return false;
        }
        fs_clear_readonly_w(p);
        for (int tries = 0; tries < 3; ++tries) {
            if (DeleteFileW(p)) return true;
            Sleep(20u);
        }
        return false;
    };
    const bool removed_primary = remove_one(retry_path);
    wchar_t pair_path[512] = {};
    if (perf_derive_paired_cmt_wpath(retry_path, pair_path, 512u)) {
        if (remove_one(pair_path)) {
            if (out_removed_pair) *out_removed_pair = true;
            ++g_stat_cmt_rpb_pair_removed;
        }
    }
    return removed_primary;
}

static bool perf_close_datafile_sibling_stream(void* fs, void* dir, void* name, void* ext) {
    if (!g_in_fm2006_host || !is_plausible_ptr(dir)) return false;
    const uintptr_t d = reinterpret_cast<uintptr_t>(dir);
    const uintptr_t n = reinterpret_cast<uintptr_t>(name);
    const uintptr_t e = reinterpret_cast<uintptr_t>(ext);
    if (e != d + 0x40u) return false;
    size_t sib_off = 0;
    if (n == d + 0x28u)      sib_off = 0x60u; // opening _id -> close _dt sibling
    else if (n == d + 0x34u) sib_off = 0x5Cu; // opening _dt -> close _id sibling
    else return false;

    void** sib_slot = reinterpret_cast<void**>(d + sib_off);
    void* sib_fs = *sib_slot;
    if (!sib_fs || sib_fs == fs || !is_plausible_ptr(sib_fs)) return false;
    const uint32_t vt0   = *reinterpret_cast<const uint32_t*>(sib_fs);
    const uint32_t vt_sb = *reinterpret_cast<const uint32_t*>(reinterpret_cast<const uint8_t*>(sib_fs) + 0x48);
    if (vt0 != 0x01164C00u || vt_sb != 0x01164BCCu) return false;
    void* sib_sub = reinterpret_cast<uint8_t*>(sib_fs) + 0x48;
    hook_fs_close(sib_sub, nullptr);
    using FsDeletingDtorFn = void (__thiscall*)(void* stream_sub, uint32_t flags);
    reinterpret_cast<FsDeletingDtorFn>(0x00C5FE50u)(sib_sub, 1u);
    *sib_slot = nullptr;
    return true;
}

static uint32_t __fastcall hook_fs_raw_fwrite(void* fs, void* /*edx*/, void* buf, uint32_t size, uint32_t count) {
    if (!fs || !buf || size == 0u || count == 0u) return 0u;
    if (g_hdb_rslot_active_cnt > 0) {
        hdb_rstream_sync_if_attached(fs, reinterpret_cast<HdbCrtFseekFn>(0x00D80CA4u));
    }
    void* fp = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(fs) + 0x10);
    if (fp == &g_virtual_cmt_fp_sentinel) {
        if (CmtOpenStream* cs = cmt_stream_find(fs)) {
            if (cs->read_only) return 0u;
            bool spilled = false;
            uint32_t rc = cmt_stream_raw_fwrite_impl(cs, buf, size, count, &spilled);
            if (!spilled) return rc;
            fp = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(fs) + 0x10);
            if (!fp || fp == &g_virtual_cmt_fp_sentinel) return 0u;
            if (!g_in_fm2006_host && !g_orig_fs_raw_fwrite) {
                return static_cast<uint32_t>(fwrite(buf, size, count, static_cast<FILE*>(fp)));
            }
            return g_orig_fs_raw_fwrite ? g_orig_fs_raw_fwrite(fs, buf, size, count) : 0u;
        }
        return 0u;
    }
    if (!fp || fp == &g_virtual_mmap_fp_sentinel || fp == &g_hdb_ro_fp_sentinel) {
        uint32_t n = ++g_stat_fs_null_fp_blocked;
        if (n <= 16u) {
            log_newgame_diag("FILESTREAM_NULL_FP_GUARD #%u [raw_fwrite]: fs=%p fp=%p size=%u count=%u -> returned 0",
                             n, fs, fp, size, count);
        }
        return 0u;
    }
    uint32_t wrc = 0u;
    if (hdb_wstream_try_write(fs, buf, size, count, g_orig_fs_raw_fwrite, &wrc)) {
        return wrc;
    }
    return g_orig_fs_raw_fwrite ? g_orig_fs_raw_fwrite(fs, buf, size, count) : 0u;
}

static uint32_t __fastcall hook_fs_raw_fread(void* fs, void* /*edx*/, void* buf, uint32_t size, uint32_t count) {
    if (!fs || !buf || size == 0u || count == 0u) return 0u;
    if (g_hdb_wslot_active_cnt > 0) {
        hdb_wstream_flush_and_maybe_detach(fs, g_orig_fs_raw_fwrite, false);
    }
    if (g_hdb_rslot_active_cnt > 0) {
        hdb_rstream_sync_if_attached(fs, reinterpret_cast<HdbCrtFseekFn>(0x00D80CA4u));
    }
    void* fp = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(fs) + 0x10);
    if (fp == &g_virtual_cmt_fp_sentinel) {
        if (CmtOpenStream* cs = cmt_stream_find(fs)) {
            return cmt_stream_raw_fread_impl(cs, buf, size, count);
        }
        return 0u;
    }
    if (fp == &g_hdb_ro_fp_sentinel) {
        if (HdbRoOpenStream* rs = hdb_ro_stream_find(fs)) {
            return hdb_ro_stream_raw_fread(rs, buf, size, count);
        }
        return 0u;
    }
    if (!fp || fp == &g_virtual_mmap_fp_sentinel) {
        uint32_t n = ++g_stat_fs_null_fp_blocked;
        if (n <= 16u) {
            log_newgame_diag("FILESTREAM_NULL_FP_GUARD #%u [raw_fread]: fs=%p fp=%p size=%u count=%u -> returned 0",
                             n, fs, fp, size, count);
        }
        return 0u;
    }
    return g_orig_fs_raw_fread ? g_orig_fs_raw_fread(fs, buf, size, count) : 0u;
}

static ReadU8Fn     g_orig_read_u8      = nullptr;
static ReadU16Fn    g_orig_read_u16     = nullptr;
static ReadI16Fn    g_orig_read_i16     = nullptr;
static ReadI32Fn    g_orig_read_i32     = nullptr;
static ReadExactFn  g_orig_read_exact   = nullptr;

// Module 48 (v0.9.10): Safely build full normalized path from WINDOWS_FOLDER (dir+0x18 = FM_STRING*) + name + ext.
// Never falls back to basename alone (prevents cross-folder skin collisions on default.png / button.xml!).
static inline bool perf_try_build_folder_full_wpath(const void* dir, const wchar_t* name_w, const wchar_t* ext_w,
                                                    wchar_t* out_full, size_t cap) {
    if (!dir || !name_w || !name_w[0] || !ext_w || !out_full || cap < 16u || !is_plausible_ptr(dir)) return false;
    const void* dir_fmstr = *reinterpret_cast<const void* const*>(reinterpret_cast<const uint8_t*>(dir) + 0x18);
    if (!is_plausible_ptr(dir_fmstr)) return false;
    wchar_t dir_w[240] = {};
    if (!perf_extract_fm_wstr_lower(dir_fmstr, dir_w, 240, false)) return false;
    const size_t dlen = wcslen(dir_w);
    if (dlen < 3u) return false;
    const bool valid_abs = ((dir_w[1] == L':' && (dir_w[2] == L'\\' || dir_w[2] == L'/')) ||
                            (dir_w[0] == L'\\' && dir_w[1] == L'\\'));
    if (!valid_abs) return false;
    const wchar_t* ec = (ext_w[0] == L'.') ? (ext_w + 1) : ext_w;
    const size_t nlen = wcslen(name_w);
    const size_t elen = wcslen(ec);
    const bool need_sep = (dir_w[dlen - 1u] != L'\\' && dir_w[dlen - 1u] != L'/');
    const size_t total  = dlen + (need_sep ? 1u : 0u) + nlen + (elen > 0u ? (1u + elen) : 0u);
    if (total + 1u > cap) return false;
    size_t p = 0u;
    for (size_t i = 0u; i < dlen; ++i) out_full[p++] = (dir_w[i] == L'/') ? L'\\' : dir_w[i];
    if (need_sep) out_full[p++] = L'\\';
    memcpy(out_full + p, name_w, nlen * sizeof(wchar_t)); p += nlen;
    if (elen > 0u) {
        out_full[p++] = L'.';
        memcpy(out_full + p, ec, elen * sizeof(wchar_t)); p += elen;
    }
    out_full[p] = L'\0';
    return true;
}

static bool __fastcall hook_fs_open(void* fs, void* /*edx*/, void* dir, void* name,
                                    void* ext, void* mode_ptr, uint32_t ver) {
    if (g_hdb_wslot_active_cnt > 0) {
        hdb_wstream_flush_and_maybe_detach(fs, g_orig_fs_raw_fwrite, true);
    }
    if (g_hdb_rslot_active_cnt > 0) {
        hdb_rstream_detach(fs);
    }
    if (g_hdb_ro_open_cnt > 0 && hdb_ro_stream_detach(fs)) {
        perf_reset_closed_fs_fields(fs, g_in_fm2006_host ? *reinterpret_cast<const uint32_t*>(0x014EDB4Cu) : 0u);
    }
    if (g_ram_active_cnt > 0) {
        bool was_virt = false;
        if (ram_stream_detach(fs, nullptr, &was_virt) && was_virt) {
            perf_reset_closed_fs_fields(fs, g_in_fm2006_host ? *reinterpret_cast<const uint32_t*>(0x014EDB4Cu) : 0u);
        }
    }
    if (g_cmt_open_cnt > 0 && cmt_stream_detach(fs)) {
        perf_reset_closed_fs_fields(fs, g_in_fm2006_host ? *reinterpret_cast<const uint32_t*>(0x014EDB4Cu) : 0u);
    }

    const bool is_main = (perf_fast_tid() == g_main_tid);
    // Module 45B + 48 Fast-Path: Zero-syscall RAM-cache virtual open for ms_*.pks, ball_at_feet_offsets.mdt,
    // and small read-only skin .png/.xml files (<= 128 KB, strictly full-path keyed, NEVER .pkm!).
    if (g_in_fm2006_host &&
        ((g_hdb_cfg.fast_pks_mdt_ramcache && (g_hdb_pks_file_cnt > 0 || g_hdb_mdt_ready != 0)) ||
         (g_hdb_cfg.fast_skin_asset_cache && g_hdb_skin_file_cnt > 0)) &&
        is_main && is_plausible_ptr(fs) && is_plausible_ptr(mode_ptr) && name && ext) {
        const uint32_t req_mode     = *reinterpret_cast<const uint32_t*>(mode_ptr);
        const uint32_t bin_rd_mode  = *reinterpret_cast<const uint32_t*>(0x014EDB38u);
        const uint32_t bin_rd_alias = *reinterpret_cast<const uint32_t*>(0x014EDB4Cu);
        const uint32_t bin_wr_mode  = *reinterpret_cast<const uint32_t*>(0x014EDB34u);
        const uint32_t rpb_mode     = *reinterpret_cast<const uint32_t*>(0x014EDB30u);
        if ((req_mode == bin_rd_mode || req_mode == bin_rd_alias) &&
            *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(fs) + 0x10) == nullptr) {
            wchar_t nw[96] = {}, ew[32] = {};
            const void* ext_node = is_plausible_ptr(ext) ? *reinterpret_cast<const void* const*>(ext) : nullptr;
            if (perf_extract_fm_wstr_lower(name, nw, 96, false) &&
                perf_extract_fm_wstr_lower(ext_node, ew, 32, true)) {
                if (g_hdb_cfg.fast_pks_mdt_ramcache && (g_hdb_pks_file_cnt > 0 || g_hdb_mdt_ready != 0) &&
                    hdb_ro_try_virtual_open(fs, nw, ew, ver, req_mode)) {
                    return true;
                }
                if (g_hdb_cfg.fast_skin_asset_cache && g_hdb_skin_file_cnt > 0 && hdb_is_skin_asset_ext(ew)) {
                    wchar_t full_k[320] = {};
                    if (perf_try_build_folder_full_wpath(dir, nw, ew, full_k, 320u) &&
                        hdb_skin_try_virtual_open(fs, full_k, ew, ver, req_mode)) {
                        return true;
                    }
                }
            }
        } else if (req_mode == bin_wr_mode || req_mode == rpb_mode) {
            wchar_t nw[96] = {}, ew[32] = {};
            const void* ext_node = is_plausible_ptr(ext) ? *reinterpret_cast<const void* const*>(ext) : nullptr;
            if (perf_extract_fm_wstr_lower(name, nw, 96, false) &&
                perf_extract_fm_wstr_lower(ext_node, ew, 32, true)) {
                hdb_pks_mdt_invalidate_by_name(nw, ew);
                if (g_hdb_skin_file_cnt > 0 && hdb_is_skin_asset_ext(ew)) {
                    wchar_t full_k[320] = {};
                    if (perf_try_build_folder_full_wpath(dir, nw, ew, full_k, 320u)) {
                        hdb_skin_invalidate_path(full_k);
                    }
                }
            }
        }
    }
    // v55/v58 Fast-Path: Zero-syscall in-memory RAM-disk virtual open for cached temp .cmt DATA_FILEs (r+b AND rb)!
    // Eliminates 3,300+/week CreateFileW (0x00D8F8A4, 9-16% weekly CPU) + multi-MB dirty disk flushes on read_record!
    if (g_speedup_fast_cmt_ramdisk && g_cmt_file_cnt > 0 &&
        is_main && is_plausible_ptr(fs) && is_plausible_ptr(mode_ptr) && name && ext) {
        const uint32_t req_mode     = *reinterpret_cast<const uint32_t*>(mode_ptr);
        const uint32_t rpb_mode     = *reinterpret_cast<const uint32_t*>(0x014EDB30u);
        const uint32_t bin_rd_mode  = *reinterpret_cast<const uint32_t*>(0x014EDB38u);
        const uint32_t bin_rd_alias = *reinterpret_cast<const uint32_t*>(0x014EDB4Cu);
        const bool is_rpb = (req_mode == rpb_mode);
        const bool is_rb  = g_speedup_fast_cmt_read_ramdisk && (req_mode == bin_rd_mode || req_mode == bin_rd_alias);
        if ((is_rpb || is_rb) &&
            *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(fs) + 0x10) == nullptr) {
            if (cmt_ramdisk_try_virtual_open(fs, dir, name, ext, ver, is_rb ? bin_rd_mode : rpb_mode, is_rb)) {
                return true;
            }
        }
    }
    // v43/v50 Fast-Path: Zero-syscall persistent-mmap open for already-mapped pl_hist*.dat & startup lang_db.dat!
    if (g_speedup_mmap_fast_open && g_speedup_db_mmap_cache && g_mmap_cache_cnt > 0 &&
        is_main && is_plausible_ptr(fs) && is_plausible_ptr(mode_ptr) && name && ext) {
        const uint32_t bin_rd_mode   = *reinterpret_cast<const uint32_t*>(0x014EDB38u);
        const uint32_t bin_rd_alias  = *reinterpret_cast<const uint32_t*>(0x014EDB4Cu);
        const uint32_t req_mode      = *reinterpret_cast<const uint32_t*>(mode_ptr);
        if ((req_mode == bin_rd_mode || req_mode == bin_rd_alias) &&
            *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(fs) + 0x10) == nullptr) {
            if (ram_try_fast_virtual_open_ex(fs, dir, name, ext, ver, bin_rd_mode)) {
                return true;
            }
        }
    }

    bool cap = (g_speedup_db_ram_cache || g_speedup_filestream_guard || g_speedup_fast_cmt_ramdisk ||
                g_hdb_cfg.fast_pks_mdt_ramcache || g_hdb_cfg.fast_skin_asset_cache) && is_main;
    if (cap) {
        g_fs_open_captured_wpath[0] = L'\0';
        g_fs_open_last_attempted_wpath[0] = L'\0';
        g_fs_open_capture_active = true;
    }
    bool ok = g_orig_fs_open ? g_orig_fs_open(fs, dir, name, ext, mode_ptr, ver) : false;
    if (cap) g_fs_open_capture_active = false;

    // v46: Recovery for failed DATA_FILE r+b opens (0x014EDB30):
    // 1) If an existing 0-byte/corrupt .cmt failed read_header (0x00C6014D) or its parent temp dir vanished,
    //    ensure parent dir, remove the corrupt file, and retry FILE_STREAM::open once cleanly.
    // 2) If open STILL fails, clear & destroy DATA_FILE's leaked cached FILE_STREAM* ([dir+0x5C/0x60])
    //    across all 16 template sites so the next call cannot dereference fp==NULL in raw_fwrite.
    if (!ok && g_speedup_filestream_guard && mode_ptr == reinterpret_cast<void*>(0x014EDB30u)) {
        const bool is_datafile_call = is_plausible_ptr(dir) &&
            (reinterpret_cast<uintptr_t>(ext) == reinterpret_cast<uintptr_t>(dir) + 0x40u) &&
            (reinterpret_cast<uintptr_t>(name) == reinterpret_cast<uintptr_t>(dir) + 0x28u ||
             reinterpret_cast<uintptr_t>(name) == reinterpret_cast<uintptr_t>(dir) + 0x34u);
        if (is_main && g_orig_fs_open && g_fs_open_last_attempted_wpath[0] &&
            (is_datafile_call || fs_is_cmt_wpath(g_fs_open_last_attempted_wpath))) {
            wchar_t retry_path[512];
            wcsncpy(retry_path, g_fs_open_last_attempted_wpath, 511);
            retry_path[511] = L'\0';
            fs_ensure_parent_dirs_w(retry_path);
            const bool closed_sib = is_datafile_call ? perf_close_datafile_sibling_stream(fs, dir, name, ext) : false;
            bool removed_pair = false;
            const bool removed_corrupt = perf_rpb_remove_corrupt_cmt_pair_w(retry_path, &removed_pair);
            if (cap) {
                g_fs_open_captured_wpath[0] = L'\0';
                g_fs_open_capture_active = true;
            }
            ok = g_orig_fs_open(fs, dir, name, ext, mode_ptr, ver);
            if (cap) g_fs_open_capture_active = false;
            if (ok) {
                uint32_t rec = ++g_stat_fs_rpb_recreated;
                if (rec <= 32u) {
                    char p8[300] = {};
                    fs_wpath_to_utf8(retry_path, p8, sizeof(p8));
                    log_newgame_diag("FILESTREAM_RPB_RECOVERED #%u: removed_corrupt=%d removed_pair=%d closed_sib=%d path='%s'",
                                     rec, removed_corrupt ? 1 : 0, removed_pair ? 1 : 0, closed_sib ? 1 : 0, p8);
                }
            }
        }
        if (!ok && is_datafile_call) {
            perf_cleanup_failed_datafile_stream(fs, dir, name, ext, true);
        }
    }

    const bool want_db_ram   = ok && g_speedup_db_ram_cache && is_main && g_fs_open_captured_wpath[0] && is_db_dat_wpath(g_fs_open_captured_wpath);
    const bool want_save_win = !want_db_ram && ok && g_speedup_db_ram_cache && g_speedup_fast_save_read && is_main &&
                               g_fs_open_captured_wpath[0] && is_save_fm_wpath(g_fs_open_captured_wpath);
    const bool want_cmt_ram  = !want_db_ram && !want_save_win && ok && g_speedup_fast_cmt_ramdisk && is_main &&
                               g_orig_fs_raw_fread && g_fs_open_captured_wpath[0] && fs_is_cmt_wpath(g_fs_open_captured_wpath);
    if (want_cmt_ram) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(fs);
        const uint32_t mode_val     = *reinterpret_cast<const uint32_t*>(p + 0x18);
        const uint32_t rpb_mode     = *reinterpret_cast<const uint32_t*>(0x014EDB30u);
        const uint32_t bin_rd_mode  = *reinterpret_cast<const uint32_t*>(0x014EDB38u);
        const uint32_t bin_rd_alias = *reinterpret_cast<const uint32_t*>(0x014EDB4Cu);
        void*          fp           = *reinterpret_cast<void* const*>(p + 0x10);
        const uint8_t  is_buf       = *(p + 0x3C);
        const bool is_rpb = (!is_buf && mode_val == rpb_mode);
        const bool is_rb  = g_speedup_fast_cmt_read_ramdisk && (mode_val == bin_rd_mode || mode_val == bin_rd_alias);
        if (fp && fp != &g_virtual_cmt_fp_sentinel && (is_rpb || is_rb)) {
            if (is_rb && is_buf && g_orig_fs_reset_buf) g_orig_fs_reset_buf(fs);
            const int32_t  header_base = *reinterpret_cast<const int32_t*>(p + 0x38);
            const uint32_t flags_54    = *reinterpret_cast<const uint32_t*>(p + 0x54);
            const uint32_t ext_hash    = *reinterpret_cast<const uint32_t*>(p + 0x30);
            const uint16_t file_ver    = *reinterpret_cast<const uint16_t*>(p + 0x34);
            const bool     big_endian  = (flags_54 & 1u) != 0u;
            auto crt_ftell  = reinterpret_cast<CrtFtellFn>(0x00D810D7u);
            auto crt_fseek  = reinterpret_cast<CrtFseekFn>(0x00D80CA4u);
            auto crt_fclose = reinterpret_cast<CrtFcloseFn>(0x00D7F129u);
            const int32_t cur_pos = crt_ftell(fp);
            if (cur_pos >= 0 && header_base >= 0 && crt_fseek(fp, 0, 2 /*SEEK_END*/) == 0) {
                const int32_t fsz = crt_ftell(fp);
                if (fsz >= header_base && fsz <= static_cast<int32_t>(CMT_RAMDISK_ATTACH_MAX_BYTES) && cur_pos <= fsz) {
                    uint8_t* tmp = (fsz > 0) ? reinterpret_cast<uint8_t*>(HeapAlloc(GetProcessHeap(), 0, static_cast<SIZE_T>(fsz))) : nullptr;
                    bool rd_ok = (fsz == 0);
                    if (fsz > 0 && tmp && crt_fseek(fp, 0, 0 /*SEEK_SET*/) == 0) {
                        rd_ok = (g_orig_fs_raw_fread(fs, tmp, 1u, static_cast<uint32_t>(fsz)) == static_cast<uint32_t>(fsz));
                    }
                    if (rd_ok) {
                        wchar_t name_w[96] = {}, ext_w[32] = {};
                        const void* name_sd  = is_plausible_ptr(name) ? *reinterpret_cast<const void* const*>(reinterpret_cast<const uint8_t*>(name) + 8) : nullptr;
                        const void* ext_node = is_plausible_ptr(ext)  ? *reinterpret_cast<const void* const*>(ext) : nullptr;
                        if (!perf_extract_fm_wstr_lower(name, name_w, 96, false) ||
                            !perf_extract_fm_wstr_lower(ext_node, ext_w, 32, true)) {
                            perf_split_wpath_base_ext(g_fs_open_captured_wpath, name_w, 96, ext_w, 32);
                        }
                        if (cmt_ramdisk_attach_buffer(fs, dir, name, ext, name_sd, ext_node,
                                                      g_fs_open_captured_wpath, name_w, ext_w,
                                                      tmp, fsz, cur_pos, header_base, ext_hash, file_ver,
                                                      flags_54, big_endian, is_rb ? bin_rd_mode : rpb_mode,
                                                      false, is_rb)) {
                            crt_fclose(fp);
                        } else {
                            crt_fseek(fp, cur_pos, 0 /*SEEK_SET*/);
                        }
                    } else {
                        crt_fseek(fp, cur_pos, 0 /*SEEK_SET*/);
                    }
                    if (tmp) HeapFree(GetProcessHeap(), 0, tmp);
                } else {
                    crt_fseek(fp, cur_pos, 0 /*SEEK_SET*/);
                }
            }
        }
    } else if (want_db_ram || want_save_win) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(fs);
        uint32_t mode_val    = *reinterpret_cast<const uint32_t*>(p + 0x18);
        uint32_t bin_rd_mode = *reinterpret_cast<const uint32_t*>(0x014EDB38u);
        void*    fp          = *reinterpret_cast<void* const*>(p + 0x10);
        uint8_t  is_buf      = *(p + 0x3C);
        if (fp && is_buf && mode_val == bin_rd_mode) {
            int32_t  header_base = *reinterpret_cast<const int32_t*>(p + 0x38);
            uint32_t flags_54    = *reinterpret_cast<const uint32_t*>(p + 0x54);
            bool     big_endian  = (flags_54 & 1u) != 0u;
            // Sync FILE* to exact post-header position before attaching RAM stream
            if (g_orig_fs_reset_buf) g_orig_fs_reset_buf(fs);
            int32_t raw_pos = reinterpret_cast<CrtFtellFn>(0x00D810D7u)(fp);
            if (raw_pos >= 0 && raw_pos >= header_base) {
                const uint32_t preload_cap = want_save_win ? 0u : RAM_FULL_PRELOAD_MAX;
                if (ram_stream_attach_ex(fs, g_fs_open_captured_wpath, header_base, raw_pos,
                                         big_endian, preload_cap, RAM_WINDOW_BYTES)) {
                    if (want_save_win) {
                        ++g_stat_save_stream_attaches;
                    } else if (g_speedup_mmap_fast_open &&
                               (is_persistent_mmap_wpath(g_fs_open_captured_wpath) ||
                                is_startup_persistent_mmap_wpath(g_fs_open_captured_wpath))) {
                        wchar_t name_w[96] = {};
                        wchar_t ext_w[32]  = {};
                        const void* name_sd  = is_plausible_ptr(name) ? *reinterpret_cast<const void* const*>(reinterpret_cast<const uint8_t*>(name) + 8) : nullptr;
                        const void* ext_str  = is_plausible_ptr(ext)  ? *reinterpret_cast<const void* const*>(ext) : nullptr;
                        const bool ok_n = perf_extract_fm_wstr_lower(name, name_w, 96, false);
                        const bool ok_e = perf_extract_fm_wstr_lower(ext_str, ext_w, 32, true);
                        if (!ok_n || !ok_e) {
                            wchar_t fb_n[96] = {}, fb_e[32] = {};
                            perf_split_wpath_base_ext(g_fs_open_captured_wpath, fb_n, 96, fb_e, 32);
                            if (!ok_n) { wcsncpy(name_w, fb_n, 95); name_w[95] = L'\0'; }
                            if (!ok_e) { wcsncpy(ext_w,  fb_e, 31); ext_w[31]  = L'\0'; }
                        }
                        if (name_w[0]) {
                            uint32_t ext_hash = *reinterpret_cast<const uint32_t*>(p + 0x30);
                            uint16_t file_ver = *reinterpret_cast<const uint16_t*>(p + 0x34);
                            ram_record_persistent_meta_ex(g_fs_open_captured_wpath, name_w, ext_w,
                                                          dir, name, ext, name_sd, ext_str,
                                                          header_base, raw_pos, ext_hash, flags_54, file_ver, big_endian);
                        }
                        if (g_stat_mmap_hits > 4u && ++g_stat_mmap_vopen_diag <= 4u) {
                            char p8[256] = {};
                            fs_wpath_to_utf8(g_fs_open_captured_wpath, p8, sizeof(p8));
                            log_newgame_diag("MMAP_VOPEN_DIAG #%u: path='%s' ok_n=%d ok_e=%d dir=%p name=%p ext=%p ver=%u file_ver=%u mode=0x%X",
                                             g_stat_mmap_vopen_diag, p8, ok_n ? 1 : 0, ok_e ? 1 : 0,
                                             dir, name, ext, ver & 0xFFFFu,
                                             static_cast<unsigned>(*reinterpret_cast<const uint16_t*>(p + 0x34)), mode_val);
                        }
                    }
                }
            }
        }
    } else if (ok && g_in_fm2006_host && is_main && is_plausible_ptr(fs)) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(fs);
        const uint32_t mode_val     = *reinterpret_cast<const uint32_t*>(p + 0x18);
        const uint32_t bin_wr_mode  = *reinterpret_cast<const uint32_t*>(0x014EDB34u);
        const uint32_t bin_rd_mode  = *reinterpret_cast<const uint32_t*>(0x014EDB38u);
        const uint32_t bin_rd_alias = *reinterpret_cast<const uint32_t*>(0x014EDB4Cu);
        void* fp = *reinterpret_cast<void* const*>(p + 0x10);
        const bool real_fp = (fp && fp != &g_virtual_cmt_fp_sentinel &&
                              fp != &g_virtual_mmap_fp_sentinel && fp != &g_hdb_ro_fp_sentinel);
        if (real_fp && mode_val == bin_wr_mode && g_hdb_cfg.fast_save_write_buf && g_orig_fs_raw_fwrite) {
            // v0.6.1 256 KB write-coalescing buffer for writable non-CMT FILE_STREAMs (save temp files, .fm, unpack)!
            if (hdb_wstream_attach(fs) && g_hdb_cfg.fast_pks_mdt_ramcache &&
                g_fs_open_captured_wpath[0] && hdb_is_pks_wpath(g_fs_open_captured_wpath)) {
                // Module 48 (v0.9.10): write-through PKS warming (strictly ms_*.pks, NEVER .pkm!)
                const int32_t  header_base = *reinterpret_cast<const int32_t*>(p + 0x38);
                const uint32_t flags_54    = *reinterpret_cast<const uint32_t*>(p + 0x54);
                const uint32_t ext_hash    = *reinterpret_cast<const uint32_t*>(p + 0x30);
                const uint16_t file_ver    = *reinterpret_cast<const uint16_t*>(p + 0x34);
                const bool     big_endian  = (flags_54 & 1u) != 0u;
                wchar_t nw[96] = {}, ew[32] = {};
                const void* ext_node = is_plausible_ptr(ext) ? *reinterpret_cast<const void* const*>(ext) : nullptr;
                if (!perf_extract_fm_wstr_lower(name, nw, 96, false) ||
                    !perf_extract_fm_wstr_lower(ext_node, ew, 32, true)) {
                    perf_split_wpath_base_ext(g_fs_open_captured_wpath, nw, 96, ew, 32);
                }
                if (nw[0]) {
                    hdb_wstream_enable_pks_writethrough(fs, g_fs_open_captured_wpath, nw, ew,
                                                        header_base, ext_hash, file_ver, flags_54, big_endian);
                }
            }
        } else if (real_fp && (mode_val == bin_rd_mode || mode_val == bin_rd_alias) && g_orig_fs_raw_fread) {
            bool ro_attached = false;
            const bool is_mdt  = g_hdb_cfg.fast_pks_mdt_ramcache && g_fs_open_captured_wpath[0] &&
                                 hdb_is_mdt_wpath(g_fs_open_captured_wpath);
            const bool is_pks  = !is_mdt && g_hdb_cfg.fast_pks_mdt_ramcache && g_fs_open_captured_wpath[0] &&
                                 hdb_is_pks_wpath(g_fs_open_captured_wpath);
            const bool is_skin = !is_mdt && !is_pks && g_hdb_cfg.fast_skin_asset_cache && g_fs_open_captured_wpath[0] &&
                                 hdb_is_skin_asset_wpath(g_fs_open_captured_wpath);
            if (is_mdt || is_pks || is_skin) {
                const uint8_t is_buf = *(p + 0x3C);
                if (is_buf && g_orig_fs_reset_buf) g_orig_fs_reset_buf(fs);
                const int32_t  header_base = *reinterpret_cast<const int32_t*>(p + 0x38);
                const uint32_t flags_54    = *reinterpret_cast<const uint32_t*>(p + 0x54);
                const uint32_t ext_hash    = *reinterpret_cast<const uint32_t*>(p + 0x30);
                const uint16_t file_ver    = *reinterpret_cast<const uint16_t*>(p + 0x34);
                const bool     big_endian  = (flags_54 & 1u) != 0u;
                auto crt_ftell  = reinterpret_cast<CrtFtellFn>(0x00D810D7u);
                auto crt_fseek  = reinterpret_cast<CrtFseekFn>(0x00D80CA4u);
                auto crt_fclose = reinterpret_cast<CrtFcloseFn>(0x00D7F129u);
                const int32_t cur_pos = crt_ftell(fp);
                if (cur_pos >= 0 && header_base >= 0 && crt_fseek(fp, 0, 2 /*SEEK_END*/) == 0) {
                    const int32_t fsz = crt_ftell(fp);
                    const uint32_t max_lim = is_mdt ? HDB_MDT_MAX_FILE_BYTES
                                           : (is_pks ? HDB_PKS_MAX_FILE_BYTES : HDB_SKIN_MAX_FILE_BYTES);
                    if (fsz >= header_base && (!is_skin || fsz > 0) &&
                        static_cast<uint32_t>(fsz) <= max_lim && cur_pos <= fsz) {
                        uint8_t* tmp = (fsz > 0) ? reinterpret_cast<uint8_t*>(HeapAlloc(GetProcessHeap(), 0, static_cast<SIZE_T>(fsz))) : nullptr;
                        bool rd_ok = (fsz == 0);
                        if (fsz > 0 && tmp && crt_fseek(fp, 0, 0 /*SEEK_SET*/) == 0) {
                            rd_ok = (g_orig_fs_raw_fread(fs, tmp, 1u, static_cast<uint32_t>(fsz)) == static_cast<uint32_t>(fsz));
                        }
                        if (rd_ok) {
                            wchar_t nw[96] = {}, ew[32] = {};
                            const void* ext_node = is_plausible_ptr(ext) ? *reinterpret_cast<const void* const*>(ext) : nullptr;
                            if (!perf_extract_fm_wstr_lower(name, nw, 96, false) ||
                                !perf_extract_fm_wstr_lower(ext_node, ew, 32, true)) {
                                perf_split_wpath_base_ext(g_fs_open_captured_wpath, nw, 96, ew, 32);
                            }
                            bool stored = is_skin
                                ? hdb_skin_cache_store_and_attach(fs, g_fs_open_captured_wpath, nw, ew,
                                                                  tmp, fsz, cur_pos, header_base, ext_hash,
                                                                  file_ver, flags_54, big_endian, mode_val)
                                : hdb_ro_cache_store_and_attach(fs, g_fs_open_captured_wpath, nw, ew,
                                                                tmp, fsz, cur_pos, header_base, ext_hash,
                                                                file_ver, flags_54, big_endian, mode_val, is_mdt);
                            if (stored) {
                                crt_fclose(fp);
                                ro_attached = true;
                            } else {
                                crt_fseek(fp, cur_pos, 0 /*SEEK_SET*/);
                            }
                        } else {
                            crt_fseek(fp, cur_pos, 0 /*SEEK_SET*/);
                        }
                        if (tmp) HeapFree(GetProcessHeap(), 0, tmp);
                    } else {
                        crt_fseek(fp, cur_pos, 0 /*SEEK_SET*/);
                    }
                }
            }
            if (!ro_attached && g_hdb_cfg.fast_read_buf_256k) {
                // Module 45B: Universal 256 KB read buffer for unpacked temp subfiles (%TEMP%), XML, skin cache, etc.
                const uint8_t is_buf = *(p + 0x3C);
                if (is_buf && g_orig_fs_reset_buf) g_orig_fs_reset_buf(fs);
                const int32_t  header_base = *reinterpret_cast<const int32_t*>(p + 0x38);
                const uint32_t flags_54    = *reinterpret_cast<const uint32_t*>(p + 0x54);
                const bool     big_endian  = (flags_54 & 1u) != 0u;
                const int32_t  cur_pos     = reinterpret_cast<CrtFtellFn>(0x00D810D7u)(fp);
                if (cur_pos >= 0 && header_base >= 0) {
                    hdb_rstream_attach(fs, cur_pos, header_base, big_endian);
                }
            }
        }
    }
    return ok;
}

static bool __fastcall hook_fs_read(void* fs, void* /*edx*/, void* dst, int32_t n, int32_t* out_got) {
    if (g_hdb_wslot_active_cnt > 0) {
        hdb_wstream_flush_and_maybe_detach(fs, g_orig_fs_raw_fwrite, false);
    }
    if (g_ram_active_cnt > 0) {
        if (DbRamStream* rs = ram_stream_find(fs)) {
            return ram_stream_read_impl(rs, dst, n, out_got);
        }
    }
    if (g_cmt_open_cnt > 0) {
        if (CmtOpenStream* cs = cmt_stream_find(fs)) {
            return cmt_stream_read_impl(cs, dst, n, out_got);
        }
    }
    if (g_hdb_ro_open_cnt > 0) {
        if (HdbRoOpenStream* ros = hdb_ro_stream_find(fs)) {
            return hdb_ro_stream_read(ros, dst, n, out_got);
        }
    }
    if (g_hdb_rslot_active_cnt > 0) {
        bool handled = false, io_err = false;
        bool ok = hdb_rstream_try_read(fs, dst, n, out_got, g_orig_fs_raw_fread, &handled, &io_err);
        if (handled) {
            if (io_err && g_sa_in_save_packer.load(std::memory_order_acquire) > 0) {
                g_sa_save_aborted.store(true, std::memory_order_release);
            }
            return ok;
        }
    }
    return g_orig_fs_read ? g_orig_fs_read(fs, dst, n, out_got) : false;
}

static void __fastcall hook_fs_close(void* stream_sub, void* /*edx*/) {
    if (stream_sub) {
        void* fs = reinterpret_cast<uint8_t*>(stream_sub) - 0x48;
        if (g_hdb_wslot_active_cnt > 0) {
            if (!hdb_wstream_flush_and_maybe_detach(fs, g_orig_fs_raw_fwrite, true)) {
                g_sa_save_aborted.store(true, std::memory_order_release);
            }
        }
        if (g_hdb_rslot_active_cnt > 0) {
            hdb_rstream_detach(fs);
        }
        if (g_hdb_ro_open_cnt > 0 && hdb_ro_stream_detach(fs)) {
            perf_reset_closed_fs_fields(fs, g_in_fm2006_host ? *reinterpret_cast<const uint32_t*>(0x014EDB4Cu) : 0u);
            return; // Zero-syscall close for virtual RAM-cached .pks / .mdt!
        }
        if (g_ram_active_cnt > 0) {
            bool was_virt = false;
            if (ram_stream_detach(fs, nullptr, &was_virt) && was_virt) {
                perf_reset_closed_fs_fields(fs, *reinterpret_cast<const uint32_t*>(0x014EDB4Cu));
                return; // Zero-syscall close: no fclose, no 4KB rep stosd clear!
            }
        }
        if (g_cmt_open_cnt > 0 && cmt_stream_detach(fs)) {
            perf_reset_closed_fs_fields(fs, *reinterpret_cast<const uint32_t*>(0x014EDB4Cu));
            return; // Zero-syscall RAM-disk .cmt close!
        }
    }
    if (g_orig_fs_close) g_orig_fs_close(stream_sub);
}

static bool __fastcall hook_fs_seek(void* stream_sub, void* /*edx*/, int32_t offset) {
    if (stream_sub) {
        void* fs = reinterpret_cast<uint8_t*>(stream_sub) - 0x48;
        if (g_hdb_wslot_active_cnt > 0) {
            if (!hdb_wstream_flush_and_maybe_detach(fs, g_orig_fs_raw_fwrite, false)) {
                g_sa_save_aborted.store(true, std::memory_order_release);
                return false;
            }
        }
        if (g_ram_active_cnt > 0) {
            if (DbRamStream* rs = ram_stream_find(fs)) {
                return ram_stream_seek_impl(rs, offset);
            }
        }
        if (g_cmt_open_cnt > 0) {
            if (CmtOpenStream* cs = cmt_stream_find(fs)) {
                if (cs->file && cs->file->active) {
                    if (offset < 0) {
                        ++g_stat_cmt_neg_seek_blocked;
                        return false;
                    }
                    const int64_t target64 = static_cast<int64_t>(cs->file->header_base) + static_cast<int64_t>(offset);
                    if (target64 < static_cast<int64_t>(cs->file->header_base) || target64 > 0x7FFFFFFFll) {
                        ++g_stat_cmt_neg_seek_blocked;
                        return false;
                    }
                    cs->pos = static_cast<int32_t>(target64);
                    return true;
                }
            }
        }
        if (g_hdb_ro_open_cnt > 0) {
            if (HdbRoOpenStream* ros = hdb_ro_stream_find(fs)) {
                if (ros->file && ros->file->active) {
                    int32_t target = ros->file->header_base + offset;
                    if (target < 0) target = 0;
                    if (target > ros->file->size) target = ros->file->size;
                    ros->pos = target;
                    return true;
                }
            }
        }
        if (g_hdb_rslot_active_cnt > 0) {
            bool handled = false;
            bool ok = hdb_rstream_try_seek(fs, offset, reinterpret_cast<HdbCrtFseekFn>(0x00D80CA4u), &handled);
            if (handled) return ok;
            bool ext_ok = g_orig_fs_seek ? g_orig_fs_seek(stream_sub, offset) : false;
            if (ext_ok) hdb_rstream_note_external_seek(fs, offset);
            return ext_ok;
        }
    }
    return g_orig_fs_seek ? g_orig_fs_seek(stream_sub, offset) : false;
}

static int32_t __fastcall hook_fs_tell(void* stream_sub, void* /*edx*/) {
    if (stream_sub) {
        void* fs = reinterpret_cast<uint8_t*>(stream_sub) - 0x48;
        if (g_hdb_wslot_active_cnt > 0) {
            hdb_wstream_flush_and_maybe_detach(fs, g_orig_fs_raw_fwrite, false);
        }
        if (g_ram_active_cnt > 0) {
            if (DbRamStream* rs = ram_stream_find(fs)) {
                return ram_stream_tell_impl(rs);
            }
        }
        if (g_cmt_open_cnt > 0) {
            if (CmtOpenStream* cs = cmt_stream_find(fs)) {
                if (cs->file && cs->file->active) {
                    return cs->pos - cs->file->header_base;
                }
            }
        }
        if (g_hdb_ro_open_cnt > 0) {
            if (HdbRoOpenStream* ros = hdb_ro_stream_find(fs)) {
                if (ros->file && ros->file->active) {
                    return ros->pos - ros->file->header_base;
                }
            }
        }
        if (g_hdb_rslot_active_cnt > 0) {
            bool handled = false;
            int32_t pos = hdb_rstream_try_tell(fs, reinterpret_cast<HdbCrtFseekFn>(0x00D80CA4u), &handled);
            if (handled) return pos;
        }
    }
    return g_orig_fs_tell ? g_orig_fs_tell(stream_sub) : -1;
}

static void __fastcall hook_fs_reset_buf(void* fs, void* /*edx*/) {
    if (fs) {
        if (g_hdb_wslot_active_cnt > 0) {
            if (!hdb_wstream_flush_and_maybe_detach(fs, g_orig_fs_raw_fwrite, false)) {
                g_sa_save_aborted.store(true, std::memory_order_release);
            }
        }
        if (g_hdb_rslot_active_cnt > 0) {
            hdb_rstream_sync_if_attached(fs, reinterpret_cast<HdbCrtFseekFn>(0x00D80CA4u));
        }
        if (g_hdb_ro_open_cnt > 0 && hdb_ro_stream_find(fs) != nullptr) {
            return; // Virtual RAM-cached .pks / .mdt stream: never pass sentinel to CRT fseek!
        }
        if (g_cmt_open_cnt > 0 && cmt_stream_find(fs) != nullptr) {
            return; // Virtual .cmt RAM-disk stream: never pass sentinel to CRT fseek!
        }
        if (g_ram_active_cnt > 0) {
            if (DbRamStream* rs = ram_stream_find(fs)) {
                if (rs->is_virtual_open) return; // Never pass virtual sentinel to CRT fseek!
            }
            int32_t abs_pos = -1;
            bool was_virt = false;
            if (ram_stream_detach(fs, &abs_pos, &was_virt)) {
                if (was_virt) return;
                void* fp = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(fs) + 0x10);
                if (fp && fp != &g_virtual_mmap_fp_sentinel && fp != &g_virtual_cmt_fp_sentinel && fp != &g_hdb_ro_fp_sentinel && abs_pos >= 0) {
                    reinterpret_cast<CrtFseekFn>(0x00D80CA4u)(fp, abs_pos, 0 /*SEEK_SET*/);
                }
            }
        }
    }
    if (g_orig_fs_reset_buf) g_orig_fs_reset_buf(fs);
}

static bool __fastcall hook_fs_is_eof(void* fs, void* /*edx*/) {
    if (g_ram_active_cnt > 0) {
        if (DbRamStream* rs = ram_stream_find(fs)) {
            return ram_stream_eof_impl(rs);
        }
    }
    if (g_cmt_open_cnt > 0) {
        if (CmtOpenStream* cs = cmt_stream_find(fs)) {
            return (!cs->file || !cs->file->active || cs->pos >= cs->file->size);
        }
    }
    if (g_hdb_ro_open_cnt > 0) {
        if (HdbRoOpenStream* ros = hdb_ro_stream_find(fs)) {
            return (!ros->file || !ros->file->active || ros->pos >= ros->file->size);
        }
    }
    if (g_hdb_rslot_active_cnt > 0) {
        bool handled = false;
        bool eof = hdb_rstream_try_is_eof(fs, &handled);
        if (handled) return eof;
    }
    return g_orig_fs_is_eof ? g_orig_fs_is_eof(fs) : true;
}

// v37/v55: FILE_STREAM::get_size (0x00C5EC40) — returns exact file_size - header_base in O(1)
static int32_t __fastcall hook_fs_get_size(void* fs, void* /*edx*/) {
    if (g_hdb_wslot_active_cnt > 0) {
        hdb_wstream_flush_and_maybe_detach(fs, g_orig_fs_raw_fwrite, false);
    }
    if (g_hdb_rslot_active_cnt > 0) {
        hdb_rstream_sync_if_attached(fs, reinterpret_cast<HdbCrtFseekFn>(0x00D80CA4u));
    }
    if (g_ram_active_cnt > 0) {
        if (DbRamStream* rs = ram_stream_find(fs)) {
            return rs->file_size - rs->header_base;
        }
    }
    if (g_cmt_open_cnt > 0) {
        if (CmtOpenStream* cs = cmt_stream_find(fs)) {
            if (cs->file && cs->file->active) {
                return cs->file->size - cs->file->header_base;
            }
        }
    }
    if (g_hdb_ro_open_cnt > 0) {
        if (HdbRoOpenStream* ros = hdb_ro_stream_find(fs)) {
            if (ros->file && ros->file->active) {
                return ros->file->size - ros->file->header_base;
            }
        }
    }
    return g_orig_fs_get_size ? g_orig_fs_get_size(fs) : -1;
}

// ---- Fast inline primitive stream readers (INPUT_STREAM) -------------------
static bool __fastcall hook_fast_read_u8(void* stream, void* /*edx*/, uint8_t* out) {
    const DWORD tid = perf_fast_tid();
    DbRamStream* rs = g_mru_ram;
    if (rs && rs->active && rs->fs == stream && rs->owner_tid == tid &&
        rs->win_pos < rs->win_len) {
        *out = rs->buf[rs->win_pos++];
        ++g_stat_fast_prim_reads;
        ++g_stat_ram_bytes_read;
        return true;
    }
    HdbReadStreamSlot* hr = g_hdb_rslot_mru;
    if (hr && hr->active && hr->fs == stream && hr->owner_tid == tid &&
        hr->buf_pos < hr->buf_len) {
        *out = hr->buf[hr->buf_pos++];
        ++g_stat_fast_prim_reads;
        return true;
    }
    return g_orig_read_u8 ? g_orig_read_u8(stream, out) : false;
}

static bool __fastcall hook_fast_read_u16(void* stream, void* /*edx*/, uint16_t* out) {
    const DWORD tid = perf_fast_tid();
    DbRamStream* rs = g_mru_ram;
    if (rs && rs->active && rs->fs == stream && !rs->big_endian &&
        rs->owner_tid == tid && 2 <= (rs->win_len - rs->win_pos)) {
        memcpy(out, rs->buf + rs->win_pos, 2);
        rs->win_pos += 2;
        ++g_stat_fast_prim_reads;
        g_stat_ram_bytes_read += 2;
        return true;
    }
    HdbReadStreamSlot* hr = g_hdb_rslot_mru;
    if (hr && hr->active && hr->fs == stream && !hr->big_endian &&
        hr->owner_tid == tid && 2u <= (hr->buf_len - hr->buf_pos)) {
        memcpy(out, hr->buf + hr->buf_pos, 2);
        hr->buf_pos += 2u;
        ++g_stat_fast_prim_reads;
        return true;
    }
    return g_orig_read_u16 ? g_orig_read_u16(stream, out) : false;
}

static bool __fastcall hook_fast_read_i16(void* stream, void* /*edx*/, int16_t* out) {
    const DWORD tid = perf_fast_tid();
    DbRamStream* rs = g_mru_ram;
    if (rs && rs->active && rs->fs == stream && !rs->big_endian &&
        rs->owner_tid == tid && 2 <= (rs->win_len - rs->win_pos)) {
        memcpy(out, rs->buf + rs->win_pos, 2);
        rs->win_pos += 2;
        ++g_stat_fast_prim_reads;
        g_stat_ram_bytes_read += 2;
        return true;
    }
    HdbReadStreamSlot* hr = g_hdb_rslot_mru;
    if (hr && hr->active && hr->fs == stream && !hr->big_endian &&
        hr->owner_tid == tid && 2u <= (hr->buf_len - hr->buf_pos)) {
        memcpy(out, hr->buf + hr->buf_pos, 2);
        hr->buf_pos += 2u;
        ++g_stat_fast_prim_reads;
        return true;
    }
    return g_orig_read_i16 ? g_orig_read_i16(stream, out) : false;
}

static bool __fastcall hook_fast_read_i32(void* stream, void* /*edx*/, int32_t* out) {
    const DWORD tid = perf_fast_tid();
    DbRamStream* rs = g_mru_ram;
    if (rs && rs->active && rs->fs == stream && !rs->big_endian &&
        rs->owner_tid == tid && 4 <= (rs->win_len - rs->win_pos)) {
        memcpy(out, rs->buf + rs->win_pos, 4);
        rs->win_pos += 4;
        ++g_stat_fast_prim_reads;
        g_stat_ram_bytes_read += 4;
        return true;
    }
    HdbReadStreamSlot* hr = g_hdb_rslot_mru;
    if (hr && hr->active && hr->fs == stream && !hr->big_endian &&
        hr->owner_tid == tid && 4u <= (hr->buf_len - hr->buf_pos)) {
        memcpy(out, hr->buf + hr->buf_pos, 4);
        hr->buf_pos += 4u;
        ++g_stat_fast_prim_reads;
        return true;
    }
    return g_orig_read_i32 ? g_orig_read_i32(stream, out) : false;
}

static bool __fastcall hook_fast_read_exact(void* stream, void* /*edx*/, void* dst, int32_t n) {
    const DWORD tid = perf_fast_tid();
    DbRamStream* rs = g_mru_ram;
    if (rs && rs->active && rs->fs == stream && n > 0 &&
        rs->owner_tid == tid && n <= (rs->win_len - rs->win_pos)) {
        const uint8_t* s = rs->buf + rs->win_pos;
        if (n == 1)      { *reinterpret_cast<uint8_t*>(dst) = s[0]; }
        else if (n == 2) { memcpy(dst, s, 2); }
        else if (n == 4) { memcpy(dst, s, 4); }
        else             { memcpy(dst, s, static_cast<size_t>(n)); }
        rs->win_pos += n;
        ++g_stat_fast_prim_reads;
        g_stat_ram_bytes_read += static_cast<uint64_t>(n);
        return true;
    }
    HdbReadStreamSlot* hr = g_hdb_rslot_mru;
    if (hr && hr->active && hr->fs == stream && n > 0 &&
        hr->owner_tid == tid && static_cast<uint32_t>(n) <= (hr->buf_len - hr->buf_pos)) {
        const uint8_t* s = hr->buf + hr->buf_pos;
        if (n == 1)      { *reinterpret_cast<uint8_t*>(dst) = s[0]; }
        else if (n == 2) { memcpy(dst, s, 2); }
        else if (n == 4) { memcpy(dst, s, 4); }
        else             { memcpy(dst, s, static_cast<size_t>(n)); }
        hr->buf_pos += static_cast<uint32_t>(n);
        ++g_stat_fast_prim_reads;
        return true;
    }
    return g_orig_read_exact ? g_orig_read_exact(stream, dst, n) : false;
}

// ============================================================================
// 3b. v43 Hot Engine Function Fast-Paths (Verified bit-exact vs fm2006_2024.exe)
// ============================================================================

// --- 3b.1 PLAYER::get_attribute (0x00A3CB50): 256-entry LUT + v50 weighted 0x19..0x30 LUT ---
// Verified via Capstone on fm2006_2024.exe: ONLY ACTUAL_PLAYER (vt=0x010F12F4) and
// ACTUAL_PLAYER_AND_NON_PLAYER (vt=0x0110AFEC) bind 0x00A3CB50 at vt[0x18]; for BOTH classes,
// vt[0x25C] jumps to 0x00A3D720 reading weight = *(int16_t*)(player + 0x14) and computing:
//   v = (2*raw + weight) * 0.1 + 0.5; if (v <= 1.0) v = 1.0;
//   scaled ? (int32_t)min(v, 20.0) : (int32_t)min(v * 5.0, 100.0).
using PlayerGetAttrFn = int32_t (__thiscall*)(void* player, int32_t attr_id, uint32_t scaled, uint32_t clamp);
static PlayerGetAttrFn g_orig_player_get_attr            = nullptr;
static int8_t          g_attr_scale_lut[256]             = {};
static int8_t          g_attr_weighted_scaled_lut[192]   = {}; // s = 2*raw + weight in [5..196] -> [1..20]
static int8_t          g_attr_weighted_unscaled_lut[192] = {}; // s = 2*raw + weight in [5..196] -> [5..100]
static bool            g_attr_scale_lut_init             = false;

static constexpr uint32_t VA_VT_ACTUAL_PLAYER              = 0x010F12F4u;
static constexpr uint32_t VA_VT_ACTUAL_PLAYER_AND_NONPLAY  = 0x0110AFECu;

static void perf_init_attr_scale_lut() {
    if (g_attr_scale_lut_init) return;
    // Exact float constants from fm2006_2024.exe: 0x00EAB160=0.2f (0x3E4CCCCD), 0x00EAB15C=1.0f, 0x00EAB158=20.0f
    const float kMul = 0.20000000298023224f;
    for (int i = 0; i < 256; ++i) {
        int32_t clamped = static_cast<int32_t>(static_cast<int8_t>(i));
        if (clamped > 100) clamped = 100;
        else if (clamped < 1) clamped = 1;
        float v = static_cast<float>(clamped + 2) * kMul;
        if (v < 1.0f) v = 1.0f;
        else if (v > 20.0f) v = 20.0f;
        int32_t res = static_cast<int32_t>(v);
        if (res < 1) res = 1;
        g_attr_scale_lut[i] = static_cast<int8_t>(res);
    }
    // Exact double constants from 0x00A3D720: 0x00E317B0=0.1, 0x00E31608=0.5, 0x00E317C0=1.0,
    // 0x00E317E0=20.0, 0x00E31798=5.0, 0x00FE82B0=100.0.
    for (int idx = 0; idx < 192; ++idx) {
        const int32_t s = idx + 5;
        double v = static_cast<double>(s) * 0.1 + 0.5;
        if (v <= 1.0) v = 1.0;
        double vs = (v >= 20.0) ? 20.0 : v;
        g_attr_weighted_scaled_lut[idx] = static_cast<int8_t>(static_cast<int32_t>(vs));
        double vu = v * 5.0;
        if (vu >= 100.0) vu = 100.0;
        g_attr_weighted_unscaled_lut[idx] = static_cast<int8_t>(static_cast<int32_t>(vu));
    }
    g_attr_scale_lut_init = true;
}

static inline int8_t perf_player_attr_fast_eval(const uint8_t* pdata, int8_t bl, uint8_t scaled, uint8_t clamp) {
    int8_t raw = static_cast<int8_t>(pdata[0x1C + static_cast<int32_t>(bl)]);
    if (bl >= 0 && bl <= 0x18) return raw; // is_unscaled_attr (0x008E5670)
    if (scaled) return g_attr_scale_lut[static_cast<uint8_t>(raw)];
    if (clamp) {
        if (raw > 100) return 100;
        if (raw < 1)   return 1;
    }
    return raw;
}

static inline int8_t perf_player_attr_weighted_eval(int8_t raw, int16_t weight, uint8_t scaled, uint8_t clamp) {
    if (!scaled && !clamp) return raw; // exact match to 0x00A3CDAE (raw byte from 0x008E59E0)
    const int32_t s = static_cast<int32_t>(raw) * 2 + static_cast<int32_t>(weight);
    if (s <= 5)   return scaled ? 1  : 5;
    if (s >= 195) return scaled ? 20 : 100;
    return scaled ? g_attr_weighted_scaled_lut[s - 5] : g_attr_weighted_unscaled_lut[s - 5];
}

static int32_t __fastcall hook_fast_player_get_attr(void* player, void* /*edx*/,
                                                    int32_t attr_id, uint32_t scaled, uint32_t clamp) {
    const uint8_t* pl    = reinterpret_cast<const uint8_t*>(player);
    const uint8_t* pdata = *reinterpret_cast<const uint8_t* const*>(pl + 0xAC);
    if (__builtin_expect(!pdata, 0)) return g_orig_player_get_attr(player, attr_id, scaled, clamp);
    const int8_t bl = static_cast<int8_t>(attr_id & 0xFF);
    if ((bl >= 0x19 && bl <= 0x30 && bl != 0x21) || bl == 0x4D || bl == 0x4E) {
        if (g_speedup_fast_attr_weighted) {
            const uint32_t vt = *reinterpret_cast<const uint32_t*>(pl);
            if (__builtin_expect(vt == VA_VT_ACTUAL_PLAYER || vt == VA_VT_ACTUAL_PLAYER_AND_NONPLAY, 1)) {
                ++g_stat_fast_attr_hits;
                ++g_stat_fast_attr_weighted;
                const int8_t  raw    = static_cast<int8_t>(pdata[0x1C + static_cast<int32_t>(bl)]);
                const int16_t weight = *reinterpret_cast<const int16_t*>(pl + 0x14);
                return static_cast<int32_t>(perf_player_attr_weighted_eval(
                    raw, weight, static_cast<uint8_t>(scaled & 0xFFu), static_cast<uint8_t>(clamp & 0xFFu)));
            }
        }
        return g_orig_player_get_attr(player, attr_id, scaled, clamp);
    }
    ++g_stat_fast_attr_hits;
    return static_cast<int32_t>(perf_player_attr_fast_eval(
        pdata, bl, static_cast<uint8_t>(scaled & 0xFFu), static_cast<uint8_t>(clamp & 0xFFu)));
}

// --- 3b.2 v43/v50 Devirtualized PERSON Contract/Club/Team Helpers ---
// Verified RTTI vtables in fm2006_2024.exe (all 5 CONTRACT classes + CLUB/NATION):
//   CLUB=0x010EFFCC (is_club=1), NATION=0x010F1934 (is_club=0)
//   FULL_CONTRACT=0x00EB3954 (type=0, is_loan=byte[+0x3C]&1), LEAGUE_CONTRACT=0x010D5DAC (type=5, is_loan=0),
//   LOAN_CONTRACT=0x010BAAD4 (type=1), TRIAL_CONTRACT=0x010D59D4 (type=2), CONTRACT=0x010F006C (type=0xFF).
// Unknown vtables fall back to the exact original virtual calls -> 100% subclass-safe!
static constexpr uintptr_t VA_VT_CLUB_ORG        = 0x010EFFCCu;
static constexpr uintptr_t VA_VT_NATION_ORG      = 0x010F1934u;
static constexpr uintptr_t VA_VT_FULL_CONTRACT   = 0x00EB3954u;
static constexpr uintptr_t VA_VT_LEAGUE_CONTRACT = 0x010D5DACu;
static constexpr uintptr_t VA_VT_LOAN_CONTRACT   = 0x010BAAD4u;
static constexpr uintptr_t VA_VT_TRIAL_CONTRACT  = 0x010D59D4u;
static constexpr uintptr_t VA_VT_BASE_CONTRACT   = 0x010F006Cu;

using PersonClubContractFn = void* (__thiscall*)(void* self);
static PersonClubContractFn g_orig_person_club_contract = nullptr;

static inline bool perf_org_is_club_fast(void* org) {
    void** org_vt = *reinterpret_cast<void***>(org);
    const uintptr_t vt = reinterpret_cast<uintptr_t>(org_vt);
    if (__builtin_expect(vt == VA_VT_CLUB_ORG, 1)) return true;
    if (vt == VA_VT_NATION_ORG) return false;
    using BoolCallFn = uint8_t (__thiscall*)(void*);
    return reinterpret_cast<BoolCallFn>(org_vt[0x50 / 4])(org) != 0u;
}

static inline uint8_t perf_contract_get_type_fast(void* ct) {
    void** ct_vt = *reinterpret_cast<void***>(ct);
    const uintptr_t vt = reinterpret_cast<uintptr_t>(ct_vt);
    if (__builtin_expect(vt == VA_VT_FULL_CONTRACT, 1)) return 0u;
    if (vt == VA_VT_LOAN_CONTRACT)   return 1u;
    if (vt == VA_VT_LEAGUE_CONTRACT) return 5u;
    if (vt == VA_VT_TRIAL_CONTRACT)  return 2u;
    if (vt == VA_VT_BASE_CONTRACT)   return 0xFFu;
    using ByteCallFn = uint8_t (__thiscall*)(void*);
    return reinterpret_cast<ByteCallFn>(ct_vt[0x28 / 4])(ct);
}

static inline bool perf_contract_is_loan_flag_fast(void* ct) {
    void** ct_vt = *reinterpret_cast<void***>(ct);
    const uintptr_t vt = reinterpret_cast<uintptr_t>(ct_vt);
    if (__builtin_expect(vt == VA_VT_FULL_CONTRACT, 1)) {
        return ((*reinterpret_cast<const uint8_t*>(reinterpret_cast<const uint8_t*>(ct) + 0x3C)) & 1u) != 0u;
    }
    if (vt == VA_VT_LEAGUE_CONTRACT || vt == VA_VT_LOAN_CONTRACT ||
        vt == VA_VT_TRIAL_CONTRACT  || vt == VA_VT_BASE_CONTRACT) {
        return false;
    }
    using BoolCallFn = uint8_t (__thiscall*)(void*);
    return reinterpret_cast<BoolCallFn>(ct_vt[0x64 / 4])(ct) != 0u;
}

static inline void* perf_find_club_contract_core(const uint8_t* p, uintptr_t fast_tiny_at_va) {
    const int32_t count = static_cast<int32_t>(*reinterpret_cast<const int8_t*>(p - 0x64));
    if (count <= 0) return nullptr;
    const uint8_t* arr_obj = p - 0x6C;
    void** arr_vt = *reinterpret_cast<void** const*>(arr_obj);
    void** data   = *reinterpret_cast<void** const*>(p - 0x68);
    const bool direct = (data != nullptr && arr_vt != nullptr &&
                         reinterpret_cast<uintptr_t>(arr_vt[0x28 / 4]) == fast_tiny_at_va);
    using TinyAtFn = void* (__thiscall*)(const void*, int32_t);
    for (int32_t i = 0; i < count; ++i) {
        void* ct = direct ? data[i] : reinterpret_cast<TinyAtFn>(arr_vt[0x28 / 4])(arr_obj, i);
        if (!ct) continue;
        void* org = *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(ct) + 8);
        if (!org) continue;
        if (!perf_org_is_club_fast(org)) continue;
        const uint8_t ctype = perf_contract_get_type_fast(ct);
        if (ctype != 0u && ctype != 5u) continue;
        if (!perf_contract_is_loan_flag_fast(ct)) return ct;
        void* owner_team = *reinterpret_cast<void* const*>(p - 0x8C);
        if (!owner_team || *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(owner_team) + 0x38) == org) {
            return ct;
        }
    }
    return nullptr;
}

static inline void* perf_person_get_club_core_v50(const uint8_t* p, uintptr_t fast_tiny_at_va) {
    void* ct = perf_find_club_contract_core(p, fast_tiny_at_va);
    if (ct) return *reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(ct) + 8);
    if (*reinterpret_cast<const int8_t*>(p - 0x64) == 0) {
        const uint8_t* owner_team = *reinterpret_cast<const uint8_t* const*>(p - 0x8C);
        if (owner_team) return *reinterpret_cast<void* const*>(owner_team + 0x38);
    }
    return nullptr;
}

static inline void* perf_person_get_club_team_core_v50(const uint8_t* p, uintptr_t fast_tiny_at_va) {
    void* ct = perf_find_club_contract_core(p, fast_tiny_at_va);
    if (!ct) {
        if (*reinterpret_cast<const int8_t*>(p - 0x64) == 0) {
            return *reinterpret_cast<void* const*>(p - 0x8C);
        }
        return nullptr;
    }
    const uint8_t* club = *reinterpret_cast<const uint8_t* const*>(reinterpret_cast<const uint8_t*>(ct) + 8);
    if (!club || *reinterpret_cast<const int8_t*>(club + 0x6C) <= 0) return nullptr;
    const uint8_t* teams_arr = club + 0x64;
    void** arr_vt = *reinterpret_cast<void** const*>(teams_arr);
    void** tdata  = *reinterpret_cast<void** const*>(club + 0x68);
    if (__builtin_expect(tdata != nullptr && arr_vt != nullptr &&
                         reinterpret_cast<uintptr_t>(arr_vt[0x28 / 4]) == fast_tiny_at_va, 1)) {
        return tdata[0];
    }
    using TinyAtFn = void* (__thiscall*)(const void*, int32_t);
    return reinterpret_cast<TinyAtFn>(arr_vt[0x28 / 4])(teams_arr, 0);
}

template <typename LeagueParentFn>
static inline void* perf_person_get_contract_for_team_core_v50(const uint8_t* p, const uint8_t* team,
                                                               uintptr_t fast_tiny_at_va,
                                                               LeagueParentFn get_league_parent) {
    if (!team) return nullptr;
    const int32_t count = static_cast<int32_t>(*reinterpret_cast<const int8_t*>(p - 0x64));
    if (count <= 0) return nullptr;
    void* want_org = *reinterpret_cast<void* const*>(team + 0x38);
    const uint8_t* arr_obj = p - 0x6C;
    void** arr_vt = *reinterpret_cast<void** const*>(arr_obj);
    void** data   = *reinterpret_cast<void** const*>(p - 0x68);
    const bool direct = (data != nullptr && arr_vt != nullptr &&
                         reinterpret_cast<uintptr_t>(arr_vt[0x28 / 4]) == fast_tiny_at_va);
    using TinyAtFn = void* (__thiscall*)(const void*, int32_t);
    for (int32_t i = 0; i < count; ++i) {
        void* ct = direct ? data[i] : reinterpret_cast<TinyAtFn>(arr_vt[0x28 / 4])(arr_obj, i);
        if (!ct) continue;
        if (*reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(ct) + 8) == want_org) return ct;
        if (perf_contract_get_type_fast(ct) == 5u && get_league_parent(ct) == want_org) return ct;
    }
    return nullptr;
}

static inline void* perf_person_get_league_contract_core_v50(const uint8_t* p, uintptr_t fast_tiny_at_va) {
    const int32_t count = static_cast<int32_t>(*reinterpret_cast<const int8_t*>(p - 0x64));
    if (count <= 0) return nullptr;
    const uint8_t* arr_obj = p - 0x6C;
    void** arr_vt = *reinterpret_cast<void** const*>(arr_obj);
    void** data   = *reinterpret_cast<void** const*>(p - 0x68);
    const bool direct = (data != nullptr && arr_vt != nullptr &&
                         reinterpret_cast<uintptr_t>(arr_vt[0x28 / 4]) == fast_tiny_at_va);
    using TinyAtFn = void* (__thiscall*)(const void*, int32_t);
    for (int32_t i = 0; i < count; ++i) {
        void* ct = direct ? data[i] : reinterpret_cast<TinyAtFn>(arr_vt[0x28 / 4])(arr_obj, i);
        if (ct && perf_contract_get_type_fast(ct) == 5u) return ct;
    }
    return nullptr;
}

static void* __fastcall hook_fast_person_club_contract(void* self, void* /*edx*/) {
    ++g_stat_fast_contract_hits;
    return perf_find_club_contract_core(reinterpret_cast<const uint8_t*>(self), 0x0049A540u);
}

static void* __fastcall hook_fast_person_get_club(void* self, void* /*edx*/) {
    ++g_stat_fast_person_club_hits;
    return perf_person_get_club_core_v50(reinterpret_cast<const uint8_t*>(self), 0x0049A540u);
}

static void* __fastcall hook_fast_person_get_club_team(void* self, void* /*edx*/) {
    ++g_stat_fast_person_club_hits;
    return perf_person_get_club_team_core_v50(reinterpret_cast<const uint8_t*>(self), 0x0049A540u);
}

static void* __fastcall hook_fast_person_get_contract_for_team(void* self, void* /*edx*/, void* team) {
    ++g_stat_fast_person_club_hits;
    using LeagueClubFn = void* (__thiscall*)(void*);
    return perf_person_get_contract_for_team_core_v50(
        reinterpret_cast<const uint8_t*>(self), reinterpret_cast<const uint8_t*>(team), 0x0049A540u,
        [](void* ct) -> void* { return reinterpret_cast<LeagueClubFn>(0x00A6BFF0u)(ct); });
}

static void* __fastcall hook_fast_person_get_league_contract(void* self, void* /*edx*/) {
    ++g_stat_fast_person_club_hits;
    return perf_person_get_league_contract_core_v50(reinterpret_cast<const uint8_t*>(self), 0x0049A540u);
}

// --- 3b.2b v51 Devirtualized Loan Contract (0x00A53870), PLAYER Contract Val (0x00A52F30, HOT #7),
//           CLUB Team Lookups (0x009DDEE0 / 0x00410590, HOT #5) ---
static constexpr uintptr_t VA_VT_ACTUAL_PLAYER_PERSON       = 0x010F1034u;
static constexpr uintptr_t VA_VT_ACTUAL_PLAYER_AND_NP_PERS  = 0x0110ABF4u;
static constexpr uintptr_t VA_VT_ACTUAL_NON_PLAYER          = 0x010F87DCu;
static constexpr uintptr_t VA_VT_ACTUAL_NON_PLAYER_PERSON   = 0x010F851Cu;
static constexpr uintptr_t VA_VT_TEAM_OBJ                   = 0x010EDF6Cu;
static constexpr uintptr_t VA_VT_CONTINENT_OBJ              = 0x010F8204u;
static constexpr uintptr_t VA_VT_REGION_OBJ                 = 0x010E49B4u;

static inline void* perf_find_loan_contract_core_v51(const uint8_t* p, uintptr_t fast_tiny_at_va) {
    int32_t idx = static_cast<int32_t>(static_cast<int8_t>(*reinterpret_cast<const int8_t*>(p - 0x64))) - 1;
    if (idx < 0) return nullptr;
    const uint8_t* arr_obj = p - 0x6C;
    void** arr_vt = *reinterpret_cast<void** const*>(arr_obj);
    void** data   = *reinterpret_cast<void** const*>(p - 0x68);
    const bool direct = (data != nullptr && arr_vt != nullptr &&
                         reinterpret_cast<uintptr_t>(arr_vt[0x28 / 4]) == fast_tiny_at_va);
    using TinyAtFn = void* (__thiscall*)(const void*, int32_t);
    for (; idx >= 0; --idx) {
        void* ct = direct ? data[idx] : reinterpret_cast<TinyAtFn>(arr_vt[0x28 / 4])(arr_obj, idx);
        if (!ct) continue;
        const uint8_t ctype = perf_contract_get_type_fast(ct);
        if (ctype == 1u || ctype == 2u) return ct;
    }
    return nullptr;
}

static void* __fastcall hook_fast_person_loan_contract(void* self, void* /*edx*/) {
    ++g_stat_fast_contract_hits;
    return perf_find_loan_contract_core_v51(reinterpret_cast<const uint8_t*>(self), 0x0049A540u);
}

// 0x00A52F30 (HOT #7: 2.3% CPU): resolves vbtable once; for ACTUAL_PLAYER / ACTUAL_PLAYER_AND_NON_PLAYER
// skips both vtordisp thunks & virtual calls, returning 0 immediately for free agents (count == 0).
static inline int32_t perf_player_contract_val_core_v51(const uint8_t* player, void* club_arg,
                                                        uintptr_t fast_tiny_at_va) {
    const int32_t* vb = *reinterpret_cast<const int32_t* const*>(player + 4);
    const uint8_t* person_sub = player + 4 + vb[1];
    const uintptr_t pvt = *reinterpret_cast<const uintptr_t*>(person_sub);
    void* c_loan = nullptr;
    void* c_club = nullptr;
    if (__builtin_expect(pvt == VA_VT_ACTUAL_PLAYER_PERSON || pvt == VA_VT_ACTUAL_PLAYER_AND_NP_PERS, 1)) {
        const int32_t vtordisp = *reinterpret_cast<const int32_t*>(person_sub - 4);
        const uint8_t* p = person_sub - vtordisp + 0x100;
        if (*reinterpret_cast<const int8_t*>(p - 0x64) <= 0) return 0;
        c_loan = perf_find_loan_contract_core_v51(p, fast_tiny_at_va);
        c_club = perf_find_club_contract_core(p, fast_tiny_at_va);
    } else {
        void** vt = reinterpret_cast<void**>(pvt);
        using GetCtFn = void* (__thiscall*)(const void*);
        c_loan = reinterpret_cast<GetCtFn>(vt[0x158 / 4])(person_sub);
        c_club = reinterpret_cast<GetCtFn>(vt[0x154 / 4])(person_sub);
    }
    int32_t total = 0;
    if (c_loan) {
        const uint8_t* cl = reinterpret_cast<const uint8_t*>(c_loan);
        int32_t v = *reinterpret_cast<const int32_t*>(cl + 0x10);
        total = (*reinterpret_cast<void* const*>(cl + 8) == club_arg) ? v : -v;
    }
    if (c_club) {
        const uint8_t* cc = reinterpret_cast<const uint8_t*>(c_club);
        if (*reinterpret_cast<void* const*>(cc + 8) == club_arg) {
            total += *reinterpret_cast<const int32_t*>(cc + 0x10);
        }
    }
    return (total < 0) ? 0 : total;
}

static int32_t __fastcall hook_fast_player_contract_val(void* player, void* /*edx*/, void* club_arg) {
    ++g_stat_fast_person_club_hits;
    return perf_player_contract_val_core_v51(reinterpret_cast<const uint8_t*>(player), club_arg, 0x0049A540u);
}

// 0x009DDEE0 (CLUB/TEAM_CONTAINER::get_team_by_type, called 4x in a row inside 0x00A2B8C0)
static inline void* perf_club_get_team_by_type_core_v51(const uint8_t* club, uint32_t want_type,
                                                        uintptr_t fast_tiny_at_va) {
    const int32_t count = static_cast<int32_t>(*reinterpret_cast<const int8_t*>(club + 0x6C));
    if (count <= 0) return nullptr;
    const uint8_t* arr_obj = club + 0x64;
    void** arr_vt = *reinterpret_cast<void** const*>(arr_obj);
    void** tdata  = *reinterpret_cast<void** const*>(club + 0x68);
    if (__builtin_expect(tdata != nullptr && arr_vt != nullptr &&
                         reinterpret_cast<uintptr_t>(arr_vt[0x28 / 4]) == fast_tiny_at_va, 1)) {
        for (int32_t i = 0; i < count; ++i) {
            uint8_t* tm = reinterpret_cast<uint8_t*>(tdata[i]);
            if (tm && *reinterpret_cast<const uint32_t*>(tm + 0x3C) == want_type) return tm;
        }
        return nullptr;
    }
    using TinyAtFn = void* (__thiscall*)(const void*, int32_t);
    for (int32_t i = 0; i < count; ++i) {
        uint8_t* tm = reinterpret_cast<uint8_t*>(reinterpret_cast<TinyAtFn>(arr_vt[0x28 / 4])(arr_obj, i));
        if (tm && *reinterpret_cast<const uint32_t*>(tm + 0x3C) == want_type) return tm;
    }
    return nullptr;
}

static void* __fastcall hook_fast_club_get_team_by_type(void* club, void* /*edx*/, uint32_t want_type) {
    ++g_stat_fast_person_club_hits;
    return perf_club_get_team_by_type_core_v51(reinterpret_cast<const uint8_t*>(club), want_type, 0x0049A540u);
}

// 0x00410590 (CLUB::get_team_at(idx), called inside 0x00417200 AI transfer scan)
static inline void* perf_club_get_team_at_core_v51(const uint8_t* club, uint32_t idx_arg,
                                                   uintptr_t fast_tiny_at_va) {
    const int8_t idx = static_cast<int8_t>(idx_arg & 0xFFu);
    const int8_t cnt = *reinterpret_cast<const int8_t*>(club + 0x6C);
    if (idx >= cnt) return nullptr;
    const uint8_t* arr_obj = club + 0x64;
    void** arr_vt = *reinterpret_cast<void** const*>(arr_obj);
    void** tdata  = *reinterpret_cast<void** const*>(club + 0x68);
    if (__builtin_expect(idx >= 0 && tdata != nullptr && arr_vt != nullptr &&
                         reinterpret_cast<uintptr_t>(arr_vt[0x28 / 4]) == fast_tiny_at_va, 1)) {
        return tdata[idx];
    }
    using TinyAtFn = void* (__thiscall*)(const void*, int32_t);
    return reinterpret_cast<TinyAtFn>(arr_vt[0x28 / 4])(arr_obj, static_cast<int32_t>(idx_arg));
}

static void* __fastcall hook_fast_club_get_team_at(void* club, void* /*edx*/, uint32_t idx_arg) {
    ++g_stat_fast_person_club_hits;
    return perf_club_get_team_at_core_v51(reinterpret_cast<const uint8_t*>(club), idx_arg, 0x0049A540u);
}

// --- 3b.2c v51 In-Place 15-Byte Devirtualization of ALL 25 ACTUAL_PLAYER Position Getters (0x00A46A60..0x00A46BF0) ---
// Binary-verified across entire .rdata/.text: ONLY ACTUAL_PLAYER (0x010F12F4) and ACTUAL_PLAYER_AND_NON_PLAYER (0x0110AFEC)
// bind these 25 16-byte slots (skipping 0x00A46B10 which is already direct). Replaces virtual call -> detour -> branch ladder
// with exact 15-byte NULL-safe direct byte load: mov eax,[ecx+0xAC]; test eax,eax; jz +4; movsx eax,byte ptr [eax+0x1C+K]; ret.
static bool perf_patch_single_pos_getter(uint8_t* slot_ptr, uint8_t attr_id) {
    if (!slot_ptr || attr_id > 0x18u) return false;
    static const uint8_t kOrigHead[7] = { 0x8B, 0x01, 0x6A, 0x00, 0x6A, 0x01, 0x6A };
    static const uint8_t kOrigTail[8] = { 0xFF, 0x50, 0x18, 0xC3, 0xCC, 0xCC, 0xCC, 0xCC };
    if (memcmp(slot_ptr, kOrigHead, 7) != 0 || slot_ptr[7] != attr_id ||
        memcmp(slot_ptr + 8, kOrigTail, 8) != 0) {
        return false;
    }
    const uint8_t patch[16] = {
        0x8B, 0x81, 0xAC, 0x00, 0x00, 0x00,             // mov eax, dword ptr [ecx + 0xAC]
        0x85, 0xC0,                                     // test eax, eax
        0x74, 0x04,                                     // je +4 (ret -> returns 0 safely if pdata == NULL)
        0x0F, 0xBE, 0x40, static_cast<uint8_t>(0x1Cu + attr_id), // movsx eax, byte ptr [eax + 0x1C + attr_id]
        0xC3,                                           // ret
        0xCC                                            // int3
    };
    memcpy(slot_ptr, patch, 16);
    return true;
}

static int perf_install_player_pos_getters_v51() {
    static const struct { uintptr_t va; uint8_t attr_id; } kSlots[25] = {
        { 0x00A46A60u, 0x00u }, { 0x00A46A70u, 0x01u }, { 0x00A46A80u, 0x02u }, { 0x00A46A90u, 0x03u },
        { 0x00A46AA0u, 0x04u }, { 0x00A46AB0u, 0x05u }, { 0x00A46AC0u, 0x06u }, { 0x00A46AD0u, 0x07u },
        { 0x00A46AE0u, 0x09u }, { 0x00A46AF0u, 0x0Au }, { 0x00A46B00u, 0x0Bu },
        // 0x00A46B10 skipped (already direct: mov eax,[ecx+0xAC]; mov al,[eax+0x6B]; ret)
        { 0x00A46B20u, 0x0Cu }, { 0x00A46B30u, 0x0Du }, { 0x00A46B40u, 0x0Eu }, { 0x00A46B50u, 0x0Fu },
        { 0x00A46B60u, 0x10u }, { 0x00A46B70u, 0x11u }, { 0x00A46B80u, 0x12u }, { 0x00A46B90u, 0x13u },
        { 0x00A46BA0u, 0x14u }, { 0x00A46BB0u, 0x15u }, { 0x00A46BC0u, 0x16u }, { 0x00A46BD0u, 0x17u },
        { 0x00A46BE0u, 0x18u }, { 0x00A46BF0u, 0x08u },
    };
    DWORD old_prot = 0;
    if (!VirtualProtect(reinterpret_cast<void*>(0x00A46A60u), 0x1A0u, PAGE_EXECUTE_READWRITE, &old_prot)) {
        return 0;
    }
    int patched = 0;
    for (int i = 0; i < 25; ++i) {
        if (perf_patch_single_pos_getter(reinterpret_cast<uint8_t*>(kSlots[i].va), kSlots[i].attr_id)) {
            ++patched;
        }
    }
    FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void*>(0x00A46A60u), 0x1A0u);
    VirtualProtect(reinterpret_cast<void*>(0x00A46A60u), 0x1A0u, old_prot, &old_prot);
    return patched;
}

// --- 3b.2d v51 Zero-Virtual-Call PLAYER::plays_position (0x00A4F070, inside HOT #3 0x00417C00 & HOT #9 0x00417200) ---
using PlayerPlaysPosFn = uint8_t (__thiscall*)(void* player, uint32_t pos_mask, int32_t min_rating);
static PlayerPlaysPosFn g_orig_player_plays_pos = nullptr;

static inline bool perf_player_plays_position_core_v51(const int8_t* p, uint32_t mask, int8_t min_r) {
    bool role_ok = false;
    if (mask & 0x0001u) {
        if (p[0x00] >= min_r) return true;
    }
    if (mask & 0x0002u) {
        if (p[0x01] >= min_r) role_ok = true;
    }
    if (mask & 0x0004u) {
        if ((mask & 0x0700u) && p[0x0D] >= min_r) return true;
        if ((mask & 0x0080u) && p[0x0C] >= min_r) return true;
        if ((mask & 0x0800u) && p[0x0E] >= min_r) return true;
        if (!role_ok && p[0x02] >= min_r) role_ok = true;
    }
    if (mask & 0x0008u) {
        if ((mask & 0x0700u) && p[0x0F] >= min_r) return true;
        if ((mask & 0x0800u) && p[0x18] >= min_r) return true;
        if ((mask & 0x0080u) && p[0x17] >= min_r) return true;
        if (p[0x03] >= min_r) return true;
    }
    if (mask & 0x0010u) {
        if ((mask & 0x0700u) && p[0x11] >= min_r) return true;
        if ((mask & 0x0080u) && p[0x10] >= min_r) return true;
        if ((mask & 0x0800u) && p[0x12] >= min_r) return true;
        if (!role_ok && p[0x04] >= min_r) role_ok = true;
    }
    if (mask & 0x0020u) {
        if ((mask & 0x0700u) && p[0x14] >= min_r) return true;
        if ((mask & 0x0080u) && p[0x13] >= min_r) return true;
        if ((mask & 0x0800u) && p[0x15] >= min_r) return true;
        if (!role_ok && p[0x05] >= min_r) role_ok = true;
    }
    if (mask & 0x0040u) {
        if ((mask & 0x0700u) && p[0x16] >= min_r) return true;
        if ((mask & 0x0080u) && (static_cast<int32_t>(p[0x13]) - 5) >= static_cast<int32_t>(min_r)) return true;
        if ((mask & 0x0800u) && (static_cast<int32_t>(p[0x15]) - 5) >= static_cast<int32_t>(min_r)) return true;
        if (!role_ok && p[0x06] >= min_r) role_ok = true;
    }
    if ((mask & 0x0F80u) == 0u) return role_ok;
    if ((mask & 0x0080u) && p[0x0A] >= min_r) return role_ok;
    if ((mask & 0x0100u) && (p[0x0B] >= min_r || p[0x0A] >= min_r) && p[0x0B] >= 10) return role_ok;
    if ((mask & 0x0200u) && p[0x0B] >= min_r) return role_ok;
    if ((mask & 0x0400u) && (p[0x0B] >= min_r || p[0x09] >= min_r) && p[0x0B] >= 10) return role_ok;
    if ((mask & 0x0800u) && p[0x09] >= min_r) return role_ok;
    return false;
}

static uint8_t __fastcall hook_fast_player_plays_pos(void* player, void* /*edx*/, uint32_t pos_mask, int32_t min_rating) {
    const uint8_t* pl = reinterpret_cast<const uint8_t*>(player);
    const uint32_t vt = *reinterpret_cast<const uint32_t*>(pl);
    if (__builtin_expect(vt == VA_VT_ACTUAL_PLAYER || vt == VA_VT_ACTUAL_PLAYER_AND_NONPLAY, 1)) {
        const uint8_t* pdata = *reinterpret_cast<const uint8_t* const*>(pl + 0xAC);
        if (__builtin_expect(pdata != nullptr, 1)) {
            ++g_stat_fast_plays_pos_hits;
            return perf_player_plays_position_core_v51(
                reinterpret_cast<const int8_t*>(pdata + 0x1C),
                pos_mask, static_cast<int8_t>(min_rating & 0xFF)) ? 1u : 0u;
        }
    }
    return g_orig_player_plays_pos ? g_orig_player_plays_pos(player, pos_mask, min_rating) : 0u;
}

// --- 3b.2e v51 Devirtualized TRANSFER_MANAGER::can_sign_nation_rules (0x00787E70, HANG_WATCH 0x0078811D & HOT #10 0x00415890) ---
static inline int32_t perf_get_uid_fast_v51(const void* obj) {
    void** vt = *reinterpret_cast<void** const*>(obj);
    const uintptr_t v = reinterpret_cast<uintptr_t>(vt);
    if (__builtin_expect(v == VA_VT_NATION_ORG || v == VA_VT_TEAM_OBJ ||
                         v == VA_VT_CONTINENT_OBJ || v == VA_VT_REGION_OBJ ||
                         v == VA_VT_CLUB_ORG, 1)) {
        return *reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(obj) + 0x14);
    }
    using GetUidFn = int32_t (__thiscall*)(const void*);
    return reinterpret_cast<GetUidFn>(vt[0x10 / 4])(obj);
}

template <typename TeamGetNatFn, typename PersonGetAgeFn, typename PersonGetRepFn>
static inline bool perf_can_sign_nation_rules_core_v51(const uint8_t* person, const uint8_t* club_team,
                                                       bool flag1, bool flag2,
                                                       TeamGetNatFn get_team_nat,
                                                       PersonGetAgeFn get_person_age,
                                                       PersonGetRepFn get_person_rep) {
    if (!person || !club_team) return false;
    void** pvt = *reinterpret_cast<void** const*>(person);
    using GetNatFn = const uint8_t* (__thiscall*)(const void*);
    const uint8_t* pnat = reinterpret_cast<GetNatFn>(pvt[0xB0 / 4])(person);
    const uint8_t* cnat = reinterpret_cast<const uint8_t*>(get_team_nat(const_cast<uint8_t*>(club_team)));
    if (!pnat || !cnat) return false;

    const int32_t pnat_uid = perf_get_uid_fast_v51(pnat);
    const int32_t cnat_uid = perf_get_uid_fast_v51(cnat);
    if (flag1) {
        const int32_t ct_uid = perf_get_uid_fast_v51(club_team);
        if (ct_uid == 0xEF63E && pnat_uid != 0x17B) return false;
        if (ct_uid == 0x622   && pnat_uid == 0x315) return false;
        if (ct_uid == 0x1E06A && pnat_uid != 0x59E) return false;
    } else {
        if ((pnat_uid == 0x322 && cnat_uid == 0x2F9) ||
            (pnat_uid == 0x2F9 && cnat_uid == 0x322)) return false;
    }

    const uint8_t* pcont = *reinterpret_cast<const uint8_t* const*>(pnat + 0xC8);
    const uint8_t* ccont = *reinterpret_cast<const uint8_t* const*>(cnat + 0xC8);
    if (!ccont || !pcont) return false;
    const int32_t ccont_uid = perf_get_uid_fast_v51(ccont);
    const int32_t pcont_uid = perf_get_uid_fast_v51(pcont);

    if (flag1) {
        if (ccont_uid == 6 && pcont_uid != 6 && pcont_uid != 1 && pnat_uid != 0x17B) return false;
        if (cnat_uid == 0x71 && (pcont_uid == 3 || pcont_uid == 4)) return false;
        if (cnat_uid == 0x186 && pcont_uid == 3) {
            if (get_person_age(person) < 0x15) return false;
        }
        if (cnat_uid == 0x17B && (pcont_uid == 3 || pnat_uid == 0x186)) return false;
    } else {
        if (flag2 && ccont_uid == 3 && pcont_uid != 3) return false;
        if (ccont_uid == 6 && pcont_uid != 6) return false;
        if (cnat_uid == 0x71 && (pcont_uid == 3 || pcont_uid == 4)) return false;
    }

    const uint8_t* creg = *reinterpret_cast<const uint8_t* const*>(cnat + 0xCC);
    const uint8_t* preg = *reinterpret_cast<const uint8_t* const*>(pnat + 0xCC);
    if (!creg || !preg) return false;
    const int32_t preg_uid = perf_get_uid_fast_v51(preg);

    if (cnat_uid == 0x17B) {
        if (preg_uid == 0x0D && pnat_uid != 0x31C && pnat_uid != 0x314) return false;
        if (preg_uid == 0x0B || preg_uid == 0x0E || preg_uid == 5) return false;
    }
    if (flag1 && preg_uid == 0x0E) {
        if (perf_get_uid_fast_v51(creg) != 0x0E) {
            const int32_t pid = *reinterpret_cast<const int32_t*>(person + 0x18);
            if ((pid % 50) != 0) {
                if (get_person_rep(person) < 0x1676) return false;
            }
        }
    }
    return true;
}

static uint8_t __fastcall hook_fast_can_sign_nation_rules(void* /*mgr*/, void* /*edx*/,
                                                          void* person, void* club_team,
                                                          uint32_t flag1_arg, uint32_t flag2_arg) {
    ++g_stat_fast_xfer_elig_hits;
    return perf_can_sign_nation_rules_core_v51(
        reinterpret_cast<const uint8_t*>(person),
        reinterpret_cast<const uint8_t*>(club_team),
        (flag1_arg & 0xFFu) != 0u,
        (flag2_arg & 0xFFu) != 0u,
        [](void* tm) -> void* { return hook_team_get_nation(tm); },
        [](const uint8_t* p) -> int8_t {
            void** vt = *reinterpret_cast<void** const*>(p);
            using AgeFn = int8_t (__thiscall*)(const void*, uint32_t);
            return reinterpret_cast<AgeFn>(vt[0x6C / 4])(p, 0u);
        },
        [](const uint8_t* p) -> int16_t {
            void** vt = *reinterpret_cast<void** const*>(p);
            using GetRepObjFn = void* (__thiscall*)(const void*);
            void* robj = reinterpret_cast<GetRepObjFn>(vt[0x26C / 4])(p);
            if (!robj) return 0x1676; // matches 0x00788159 je 0x7881e9 (allow when null)
            void** rvt = *reinterpret_cast<void** const*>(robj);
            using GetRepValFn = int16_t (__thiscall*)(void*);
            return reinterpret_cast<GetRepValFn>(rvt[0x08 / 4])(robj);
        }) ? 1u : 0u;
}

// --- 3b.3 STRING_POOL::intern (0x00C5AEA0 UTF-16 & 0x00CDE020 ASCII) + v54 O(1) Shadow Open-Addressing Index ---
using StringPoolInternFn      = void* (__thiscall*)(void* pool, const uint16_t* wstr, int32_t len);
using StringPoolInternAsciiFn = void* (__thiscall*)(void* pool, const char* str, int32_t len);
using StringPoolAllocFn       = void* (__thiscall*)(void* pool, uint32_t bytes);
using StringPoolFreeChunksFn  = void  (__thiscall*)(void* pool);
static StringPoolInternFn      g_orig_string_pool_intern       = nullptr;
static StringPoolInternAsciiFn g_orig_string_pool_intern_ascii = nullptr;
static StringPoolFreeChunksFn  g_orig_string_pool_free_chunks  = nullptr;

static inline uint32_t perf_str_pool_hash(const uint16_t* w, int32_t len) {
    uint32_t h = 0u;
    int32_t i = 0;
    for (; i + 3 < len; i += 4) {
        h = (((h >> 26) & 0x1Fu) | (h << 5)) ^ static_cast<uint32_t>(w[i]);
        h = (((h >> 26) & 0x1Fu) | (h << 5)) ^ static_cast<uint32_t>(w[i + 1]);
        h = (((h >> 26) & 0x1Fu) | (h << 5)) ^ static_cast<uint32_t>(w[i + 2]);
        h = (((h >> 26) & 0x1Fu) | (h << 5)) ^ static_cast<uint32_t>(w[i + 3]);
    }
    for (; i < len; ++i) {
        h = (((h >> 26) & 0x1Fu) | (h << 5)) ^ static_cast<uint32_t>(w[i]);
    }
    return h;
}

// Exact match to 0x00C4E680 (unsigned byte hash for ASCII STRING_POOL 0x00CDE020)
static inline uint32_t perf_str_pool_hash_ascii(const char* s, int32_t len) {
    uint32_t h = 0u;
    int32_t i = 0;
    for (; i + 3 < len; i += 4) {
        h = (((h >> 26) & 0x1Fu) | (h << 5)) ^ static_cast<uint32_t>(static_cast<uint8_t>(s[i]));
        h = (((h >> 26) & 0x1Fu) | (h << 5)) ^ static_cast<uint32_t>(static_cast<uint8_t>(s[i + 1]));
        h = (((h >> 26) & 0x1Fu) | (h << 5)) ^ static_cast<uint32_t>(static_cast<uint8_t>(s[i + 2]));
        h = (((h >> 26) & 0x1Fu) | (h << 5)) ^ static_cast<uint32_t>(static_cast<uint8_t>(s[i + 3]));
    }
    for (; i < len; ++i) {
        h = (((h >> 26) & 0x1Fu) | (h << 5)) ^ static_cast<uint32_t>(static_cast<uint8_t>(s[i]));
    }
    return h;
}

static inline bool perf_wstr_eq_u16(const uint16_t* a, const uint16_t* b, int32_t n) {
    int32_t i = 0;
    for (; i + 1 < n; i += 2) {
        uint32_t va, vb;
        memcpy(&va, a + i, 4);
        memcpy(&vb, b + i, 4);
        if (va != vb) return false;
    }
    return (i == n) || (a[i] == b[i]);
}

// Legacy v43 linked-list core (kept for backward-compat Test #22 & fallback when fast_intern_index=0)
template <typename AllocFn>
static inline void* perf_string_pool_intern_core(uint8_t* pool, const uint16_t* wstr,
                                                 int32_t len, AllocFn alloc_fn) {
    *reinterpret_cast<uint32_t*>(pool + 0x24) += static_cast<uint32_t>(len + 1);
    const uint32_t h = perf_str_pool_hash(wstr, len);
    uint8_t** buckets = *reinterpret_cast<uint8_t***>(pool + 0x10);
    uint8_t** link = &buckets[h & 0x1FFFu];
    const int32_t cmp_len = len + 1;
    const uint16_t first_ch = wstr[0];
    while (*link) {
        uint8_t* node = *link;
        if (*reinterpret_cast<const uint32_t*>(node) == h) {
            const uint16_t* nw = reinterpret_cast<const uint16_t*>(node + 0x10);
            if (nw[0] == first_ch && (len == 0 || perf_wstr_eq_u16(nw, wstr, cmp_len))) {
                return node;
            }
        }
        link = reinterpret_cast<uint8_t**>(node + 4);
    }
    uint8_t* node = reinterpret_cast<uint8_t*>(alloc_fn(pool, static_cast<uint32_t>(len * 2 + 0x12)));
    *reinterpret_cast<uint32_t*>(node + 0x00) = h;
    *reinterpret_cast<uint8_t**>(node + 0x04) = *link;
    *reinterpret_cast<uint32_t*>(node + 0x08) = 0u;
    *reinterpret_cast<uint32_t*>(node + 0x0C) = 0u;
    *link = node;
    uint16_t* dst = reinterpret_cast<uint16_t*>(node + 0x10);
    if (len > 0) memcpy(dst, wstr, static_cast<size_t>(len) * 2u);
    dst[len] = 0u;
    *reinterpret_cast<uint32_t*>(pool + 0x2C) += static_cast<uint32_t>(len + 1);
    return node;
}

// Full 32-bit Murmur3 avalanche mixer: spreads differing HIGH bits of FM's suffix-dominated
// hash (e.g. 285,000+ "graphics/pictures/person/<UID>/portrait" strings sharing identical low 13+ bits!)
// uniformly across ALL bits — prevents 100% of bucket/probe clustering!
static inline uint32_t perf_mix32_v54(uint32_t x) {
    x ^= x >> 16;
    x *= 0x85EBCA6Bu;
    x ^= x >> 13;
    x *= 0xC2B2AE35u;
    x ^= x >> 16;
    return x;
}

// v54 Open-Addressing Shadow Index for STRING_POOL (eliminates 85.5% boot / 6% weekly O(N^2) chain walk!)
// FM's vanilla 8,192-bucket chains remain 100% populated & intact; shadow table provides O(1) lookup & O(1) head insert.
struct ShadowHashIndexV54 {
    void*     owner;
    uint8_t** buckets;
    uint32_t  last_unique;
    bool      is_utf16;
    uint32_t  cap;      // power of 2
    uint32_t  count;
    uint32_t* hashes;
    uint16_t* lens;
    uint8_t** nodes;

    void release() {
        HANDLE hp = GetProcessHeap();
        if (hashes) { HeapFree(hp, 0, hashes); hashes = nullptr; }
        if (lens)   { HeapFree(hp, 0, lens);   lens   = nullptr; }
        if (nodes)  { HeapFree(hp, 0, nodes);  nodes  = nullptr; }
        cap = 0u; count = 0u; owner = nullptr; buckets = nullptr; last_unique = 0u;
    }
    void clear_entries() {
        if (nodes && cap > 0u) memset(nodes, 0, static_cast<size_t>(cap) * sizeof(uint8_t*));
        count = 0u;
        last_unique = 0u;
    }
    bool ensure_capacity(uint32_t want_cap) {
        if (cap >= want_cap && nodes && hashes && lens) return true;
        uint32_t new_cap = (cap == 0u) ? 16384u : (cap * 2u);
        while (new_cap < want_cap) new_cap *= 2u;
        HANDLE hp = GetProcessHeap();
        auto* nh = reinterpret_cast<uint32_t*>(HeapAlloc(hp, 0, static_cast<size_t>(new_cap) * sizeof(uint32_t)));
        auto* nl = reinterpret_cast<uint16_t*>(HeapAlloc(hp, 0, static_cast<size_t>(new_cap) * sizeof(uint16_t)));
        auto* nn = reinterpret_cast<uint8_t**>(HeapAlloc(hp, HEAP_ZERO_MEMORY, static_cast<size_t>(new_cap) * sizeof(uint8_t*)));
        if (!nh || !nl || !nn) {
            if (nh) HeapFree(hp, 0, nh);
            if (nl) HeapFree(hp, 0, nl);
            if (nn) HeapFree(hp, 0, nn);
            return false;
        }
        const uint32_t nmask = new_cap - 1u;
        if (nodes && cap > 0u) {
            for (uint32_t i = 0u; i < cap; ++i) {
                uint8_t* nd = nodes[i];
                if (!nd) continue;
                uint32_t h = hashes[i];
                uint32_t s = perf_mix32_v54(h) & nmask;
                while (nn[s] != nullptr) s = (s + 1u) & nmask;
                nn[s] = nd;
                nh[s] = h;
                nl[s] = lens[i];
            }
            HeapFree(hp, 0, hashes);
            HeapFree(hp, 0, lens);
            HeapFree(hp, 0, nodes);
        }
        hashes = nh; lens = nl; nodes = nn; cap = new_cap;
        return true;
    }
    void insert_unchecked(uint32_t h, uint16_t len, uint8_t* node) {
        if (count * 2u >= cap) {
            if (!ensure_capacity(cap ? (cap * 2u) : 16384u)) return;
        }
        const uint32_t mask = cap - 1u;
        uint32_t s = perf_mix32_v54(h) & mask;
        while (nodes[s] != nullptr) {
            if (nodes[s] == node) return;
            s = (s + 1u) & mask;
        }
        nodes[s]  = node;
        hashes[s] = h;
        lens[s]   = len;
        ++count;
    }
    void seed_from_pool(uint8_t* pool, uint8_t** bkts, bool utf16) {
        owner = pool; buckets = bkts; is_utf16 = utf16;
        if (!ensure_capacity(16384u)) return;
        clear_entries();
        if (bkts) {
            for (uint32_t b = 0u; b < 8192u; ++b) {
                uint8_t* nd = bkts[b];
                while (nd) {
                    uint32_t nh = *reinterpret_cast<const uint32_t*>(nd);
                    size_t nlen = utf16
                        ? wcslen(reinterpret_cast<const wchar_t*>(nd + 0x10))
                        : strlen(reinterpret_cast<const char*>(nd + 0x10));
                    if (nlen <= 65534u) insert_unchecked(nh, static_cast<uint16_t>(nlen), nd);
                    nd = *reinterpret_cast<uint8_t**>(nd + 4);
                }
            }
        }
        last_unique = *reinterpret_cast<const uint32_t*>(pool + 0x2C);
    }
};

static constexpr uint32_t MAX_SHADOW_INTERN_POOLS = 16u;
static ShadowHashIndexV54 g_shadow_intern_pools[MAX_SHADOW_INTERN_POOLS] = {};
static volatile LONG      g_shadow_intern_spin = 0;

static inline void perf_spin_lock(volatile LONG* lk) {
    while (InterlockedExchange(lk, 1) != 0) {
        SwitchToThread();
    }
}
static inline void perf_spin_unlock(volatile LONG* lk) {
    InterlockedExchange(lk, 0);
}

static void perf_shadow_intern_invalidate(void* pool) {
    perf_spin_lock(&g_shadow_intern_spin);
    for (uint32_t i = 0u; i < MAX_SHADOW_INTERN_POOLS; ++i) {
        if (g_shadow_intern_pools[i].owner == pool) {
            g_shadow_intern_pools[i].clear_entries();
            g_shadow_intern_pools[i].buckets = nullptr;
        }
    }
    perf_spin_unlock(&g_shadow_intern_spin);
}

static ShadowHashIndexV54* perf_shadow_intern_get_locked(uint8_t* pool, uint8_t** buckets, bool utf16) {
    const uint32_t cur_unique = *reinterpret_cast<const uint32_t*>(pool + 0x2C);
    ShadowHashIndexV54* free_slot = nullptr;
    for (uint32_t i = 0u; i < MAX_SHADOW_INTERN_POOLS; ++i) {
        ShadowHashIndexV54& st = g_shadow_intern_pools[i];
        if (st.owner == pool && st.is_utf16 == utf16) {
            if (st.buckets != buckets || cur_unique < st.last_unique) {
                st.seed_from_pool(pool, buckets, utf16);
            }
            return (st.cap > 0u && st.nodes) ? &st : nullptr;
        }
        if (!free_slot && st.owner == nullptr) free_slot = &st;
    }
    if (!free_slot) return nullptr;
    free_slot->seed_from_pool(pool, buckets, utf16);
    return (free_slot->cap > 0u && free_slot->nodes) ? free_slot : nullptr;
}

template <typename AllocFn>
static inline void* perf_shadow_intern_u16_core_v54(ShadowHashIndexV54* st, uint8_t* pool,
                                                    const uint16_t* wstr, int32_t len, AllocFn alloc_fn) {
    *reinterpret_cast<uint32_t*>(pool + 0x24) += static_cast<uint32_t>(len + 1);
    const uint32_t h = perf_str_pool_hash(wstr, len);
    uint8_t** buckets = *reinterpret_cast<uint8_t***>(pool + 0x10);
    const uint16_t ulen = static_cast<uint16_t>(len);
    const uint32_t mask = st->cap - 1u;
    uint32_t s = perf_mix32_v54(h) & mask;
    while (uint8_t* nd = st->nodes[s]) {
        if (st->hashes[s] == h && st->lens[s] == ulen) {
            const uint16_t* nw = reinterpret_cast<const uint16_t*>(nd + 0x10);
            if (len == 0 || (nw[0] == wstr[0] && (len == 1 || memcmp(nw + 1, wstr + 1, static_cast<size_t>(len - 1) * 2u) == 0))) {
                ++g_stat_fast_intern_idx_hits;
                return nd;
            }
        }
        s = (s + 1u) & mask;
    }
    // Confirmed miss -> O(1) slab alloc + O(1) head insert into FM bucket + shadow insert
    uint8_t* node = reinterpret_cast<uint8_t*>(alloc_fn(pool, static_cast<uint32_t>(len * 2 + 0x12)));
    const uint32_t bi = h & 0x1FFFu;
    *reinterpret_cast<uint32_t*>(node + 0x00) = h;
    *reinterpret_cast<uint8_t**>(node + 0x04) = buckets[bi];
    *reinterpret_cast<uint32_t*>(node + 0x08) = 0u;
    *reinterpret_cast<uint32_t*>(node + 0x0C) = 0u;
    buckets[bi] = node;
    uint16_t* dst = reinterpret_cast<uint16_t*>(node + 0x10);
    if (len > 0) memcpy(dst, wstr, static_cast<size_t>(len) * 2u);
    dst[len] = 0u;
    const uint32_t new_u = *reinterpret_cast<uint32_t*>(pool + 0x2C) + static_cast<uint32_t>(len + 1);
    *reinterpret_cast<uint32_t*>(pool + 0x2C) = new_u;
    st->insert_unchecked(h, ulen, node);
    st->last_unique = new_u;
    ++g_stat_fast_intern_idx_ins;
    return node;
}

template <typename AllocFn>
static inline void* perf_shadow_intern_ascii_core_v54(ShadowHashIndexV54* st, uint8_t* pool,
                                                      const char* str, int32_t len, AllocFn alloc_fn) {
    *reinterpret_cast<uint32_t*>(pool + 0x24) += static_cast<uint32_t>(len + 1);
    const uint32_t h = perf_str_pool_hash_ascii(str, len);
    uint8_t** buckets = *reinterpret_cast<uint8_t***>(pool + 0x10);
    const uint16_t ulen = static_cast<uint16_t>(len);
    const uint32_t mask = st->cap - 1u;
    uint32_t s = perf_mix32_v54(h) & mask;
    while (uint8_t* nd = st->nodes[s]) {
        if (st->hashes[s] == h && st->lens[s] == ulen) {
            const char* ns = reinterpret_cast<const char*>(nd + 0x10);
            if (len == 0 || (ns[0] == str[0] && (len == 1 || memcmp(ns + 1, str + 1, static_cast<size_t>(len - 1)) == 0))) {
                ++g_stat_fast_intern_idx_hits;
                return nd;
            }
        }
        s = (s + 1u) & mask;
    }
    uint8_t* node = reinterpret_cast<uint8_t*>(alloc_fn(pool, static_cast<uint32_t>(len + 0x11)));
    const uint32_t bi = h & 0x1FFFu;
    *reinterpret_cast<uint32_t*>(node + 0x00) = h;
    *reinterpret_cast<uint8_t**>(node + 0x04) = buckets[bi];
    *reinterpret_cast<uint32_t*>(node + 0x08) = 0u;
    *reinterpret_cast<uint32_t*>(node + 0x0C) = 0u;
    buckets[bi] = node;
    char* dst = reinterpret_cast<char*>(node + 0x10);
    if (len > 0) memcpy(dst, str, static_cast<size_t>(len));
    dst[len] = '\0';
    const uint32_t new_u = *reinterpret_cast<uint32_t*>(pool + 0x2C) + static_cast<uint32_t>(len + 1);
    *reinterpret_cast<uint32_t*>(pool + 0x2C) = new_u;
    st->insert_unchecked(h, ulen, node);
    st->last_unique = new_u;
    ++g_stat_fast_intern_idx_ins;
    return node;
}

static void __fastcall hook_string_pool_free_chunks(void* pool, void* /*edx*/) {
    if (pool) perf_shadow_intern_invalidate(pool);
    if (g_orig_string_pool_free_chunks) g_orig_string_pool_free_chunks(pool);
}

static void* __fastcall hook_fast_string_pool_intern(void* pool, void* /*edx*/, const uint16_t* wstr, int32_t len) {
    if (!pool || !wstr || len < 0 || len > 65534) {
        return g_orig_string_pool_intern(pool, wstr, len);
    }
    ++g_stat_fast_intern_hits;
    uint8_t* p = reinterpret_cast<uint8_t*>(pool);
    uint8_t** buckets = *reinterpret_cast<uint8_t***>(p + 0x10);
    if (g_speedup_fast_intern_index && buckets) {
        perf_spin_lock(&g_shadow_intern_spin);
        ShadowHashIndexV54* st = perf_shadow_intern_get_locked(p, buckets, true);
        void* res = nullptr;
        if (st) {
            res = perf_shadow_intern_u16_core_v54(st, p, wstr, len, [](void* pl, uint32_t bytes) -> void* {
                return reinterpret_cast<StringPoolAllocFn>(0x00C5A790u)(pl, bytes);
            });
        }
        perf_spin_unlock(&g_shadow_intern_spin);
        if (res) return res;
    }
    return perf_string_pool_intern_core(p, wstr, len, [](void* pl, uint32_t bytes) -> void* {
        return reinterpret_cast<StringPoolAllocFn>(0x00C5A790u)(pl, bytes);
    });
}

static void* __fastcall hook_fast_string_pool_intern_ascii(void* pool, void* /*edx*/, const char* str, int32_t len) {
    if (!pool || !str || len < 0 || len > 65534) {
        return g_orig_string_pool_intern_ascii ? g_orig_string_pool_intern_ascii(pool, str, len) : nullptr;
    }
    ++g_stat_fast_intern_hits;
    uint8_t* p = reinterpret_cast<uint8_t*>(pool);
    uint8_t** buckets = *reinterpret_cast<uint8_t***>(p + 0x10);
    if (buckets) {
        perf_spin_lock(&g_shadow_intern_spin);
        ShadowHashIndexV54* st = perf_shadow_intern_get_locked(p, buckets, false);
        void* res = nullptr;
        if (st) {
            res = perf_shadow_intern_ascii_core_v54(st, p, str, len, [](void* pl, uint32_t bytes) -> void* {
                return reinterpret_cast<StringPoolAllocFn>(0x00CDE130u)(pl, bytes);
            });
        }
        perf_spin_unlock(&g_shadow_intern_spin);
        if (res) return res;
    }
    return g_orig_string_pool_intern_ascii ? g_orig_string_pool_intern_ascii(pool, str, len) : nullptr;
}

// --- 3b.4 v54 O(1) Shadow Open-Addressing Index for Global FM_STRING Symbol Map (0x00C58E00 / 0x00C591B0) ---
// Eliminates BOOT #2 (5.2%) & 100,139,713 FM_STRING::operator== calls while keeping FM's 15,393-bucket table 100% intact!
using SymMapFindInsFn = void  (__thiscall*)(void* map, void** out_node_ptr, void* key_fm_str);
using SymMapDtorFn    = void  (__thiscall*)(void* map);
using SymNodeCtorFn   = void* (__thiscall*)(void* mem, void* key_fm_str, uint32_t hash);
static SymMapFindInsFn g_orig_sym_map_find_ins = nullptr;
static SymMapDtorFn    g_orig_sym_map_dtor     = nullptr;

static ShadowHashIndexV54 g_shadow_sym_map = {};
static volatile LONG      g_shadow_sym_spin = 0;

static void perf_shadow_sym_seed_locked(void* map, uint8_t** buckets) {
    g_shadow_sym_map.owner = map;
    g_shadow_sym_map.buckets = buckets;
    g_shadow_sym_map.is_utf16 = true;
    if (!g_shadow_sym_map.ensure_capacity(32768u)) return;
    g_shadow_sym_map.clear_entries();
    if (buckets) {
        for (uint32_t b = 0u; b < 0x3C21u; ++b) {
            uint8_t* nd = buckets[b];
            while (nd) {
                const uint32_t nh = *reinterpret_cast<const uint32_t*>(nd + 0x0C);
                const uint8_t* sd = *reinterpret_cast<const uint8_t* const*>(nd + 8);
                const uint16_t nl = sd ? *reinterpret_cast<const uint16_t*>(sd + 4) : 0u;
                g_shadow_sym_map.insert_unchecked(nh, nl, nd);
                nd = *reinterpret_cast<uint8_t**>(nd + 0x14);
            }
        }
    }
}

template <typename AllocCtorFn>
static inline void perf_shadow_sym_find_ins_core_v54(ShadowHashIndexV54* st, uint8_t** buckets,
                                                     void** out_node_ptr, const uint8_t* key_fm_str,
                                                     AllocCtorFn create_node_fn) {
    const uint8_t* ksd = *reinterpret_cast<const uint8_t* const*>(key_fm_str + 8);
    const uint16_t klen = *reinterpret_cast<const uint16_t*>(ksd + 4);
    const uint16_t* kw  = *reinterpret_cast<const uint16_t* const*>(ksd + 8);
    const uint32_t h    = perf_str_pool_hash(kw, static_cast<int32_t>(klen)) & 0x7FFFFFFFu;

    const uint32_t mask = st->cap - 1u;
    uint32_t s = perf_mix32_v54(h) & mask;
    while (uint8_t* nd = st->nodes[s]) {
        if (st->hashes[s] == h && st->lens[s] == klen) {
            const uint8_t* nsd = *reinterpret_cast<const uint8_t* const*>(nd + 8);
            if (nsd == ksd) {
                *out_node_ptr = nd;
                ++g_stat_fast_sym_map_hits;
                return;
            }
            if (klen == 0u) {
                *out_node_ptr = nd;
                ++g_stat_fast_sym_map_hits;
                return;
            }
            const uint16_t* nw = *reinterpret_cast<const uint16_t* const*>(nsd + 8);
            if (nw == kw || (nw[0] == kw[0] && (klen == 1u || memcmp(nw + 1, kw + 1, static_cast<size_t>(klen - 1u) * 2u) == 0))) {
                *out_node_ptr = nd;
                ++g_stat_fast_sym_map_hits;
                return;
            }
        }
        s = (s + 1u) & mask;
    }

    // Confirmed miss -> construct vanilla SymNode and link at head of FM bucket (h % 0x3C21)
    uint8_t* node = reinterpret_cast<uint8_t*>(create_node_fn(const_cast<uint8_t*>(key_fm_str), h));
    if (node) {
        const uint32_t bi = h % 0x3C21u;
        *reinterpret_cast<uint8_t**>(node + 0x14) = buckets[bi];
        buckets[bi] = node;
        st->insert_unchecked(h, klen, node);
    }
    *out_node_ptr = node;
    ++g_stat_fast_sym_map_ins;
}

static void __fastcall hook_fast_sym_map_find_ins(void* map, void* /*edx*/, void** out_node_ptr, void* key_fm_str) {
    if (!map || !out_node_ptr || !key_fm_str) {
        if (g_orig_sym_map_find_ins) g_orig_sym_map_find_ins(map, out_node_ptr, key_fm_str);
        return;
    }
    uint8_t** buckets = *reinterpret_cast<uint8_t***>(map);
    if (!buckets) {
        if (g_orig_sym_map_find_ins) g_orig_sym_map_find_ins(map, out_node_ptr, key_fm_str);
        return;
    }
    perf_spin_lock(&g_shadow_sym_spin);
    if (g_shadow_sym_map.owner != map || g_shadow_sym_map.buckets != buckets) {
        perf_shadow_sym_seed_locked(map, buckets);
    }
    if (g_shadow_sym_map.cap > 0u && g_shadow_sym_map.nodes) {
        perf_shadow_sym_find_ins_core_v54(
            &g_shadow_sym_map, buckets, out_node_ptr, reinterpret_cast<const uint8_t*>(key_fm_str),
            [](void* kstr, uint32_t h) -> void* {
                // allocator=windows: 0x00C4E070 is not hooked, so there is no g_orig_op_new; call the engine's operator new
                void* mem = g_orig_op_new ? hook_fast_op_new(0x18u) : reinterpret_cast<OpNewFn>(0x00C4E070u)(0x18u);
                return mem ? reinterpret_cast<SymNodeCtorFn>(0x00C58B30u)(mem, kstr, h) : nullptr;
            });
        perf_spin_unlock(&g_shadow_sym_spin);
        return;
    }
    perf_spin_unlock(&g_shadow_sym_spin);
    if (g_orig_sym_map_find_ins) g_orig_sym_map_find_ins(map, out_node_ptr, key_fm_str);
}

static void __fastcall hook_sym_map_dtor(void* map, void* /*edx*/) {
    perf_spin_lock(&g_shadow_sym_spin);
    if (g_shadow_sym_map.owner == map) {
        g_shadow_sym_map.clear_entries();
        g_shadow_sym_map.owner = nullptr;
        g_shadow_sym_map.buckets = nullptr;
    }
    perf_spin_unlock(&g_shadow_sym_spin);
    if (g_orig_sym_map_dtor) g_orig_sym_map_dtor(map);
}

static void perf_shadow_tables_shutdown() {
    perf_spin_lock(&g_shadow_intern_spin);
    for (uint32_t i = 0u; i < MAX_SHADOW_INTERN_POOLS; ++i) g_shadow_intern_pools[i].release();
    perf_spin_unlock(&g_shadow_intern_spin);
    perf_spin_lock(&g_shadow_sym_spin);
    g_shadow_sym_map.release();
    perf_spin_unlock(&g_shadow_sym_spin);
}

// ============================================================================
// 3c. v52 Live-Profiled Hotspots:
//   (1) 0x00C5D030 Special Folder Path Cache (LIVE HOT #2 = 12% of ALL weekly CPU!)
//   (2) 0x00A48EB0 NATION::is_foreign_player_for_nation (HANG_WATCH + weekly transfer loops)
//   (3) 0x00417BF0 (LIVE HOT #1 = 19%) & 0x004171E0 (LIVE HOT #3 = 6%) AI Transfer Bucket
//       Filter-Head Hoisting & Fast-Skip via pure C++ + g_tramp_page bridges (ZERO %P asm!)
// ============================================================================

// --- 3c.1 Special Folder Cache for 0x00C5D030 (SHGetSpecialFolderPathW wrapper) ---
using GetSpecialFolderFn = int32_t* (__thiscall*)(void* out_fm_str, int32_t* out_err, int32_t csidl);
using FmStrAssignWstrFn  = void*    (__thiscall*)(void* fm_str, const wchar_t* wstr);
static GetSpecialFolderFn g_orig_get_special_folder = nullptr;

static constexpr uint32_t SPECIAL_FOLDER_CACHE_SLOTS = 16u;
struct SpecialFolderCacheEntry {
    volatile LONG ready;
    int32_t       csidl;
    int32_t       err;
    wchar_t       path[520];
};
static SpecialFolderCacheEntry g_sfolder_cache[SPECIAL_FOLDER_CACHE_SLOTS] = {};

static void perf_sfolder_cache_clear() {
    ram_ensure_cs();
    EnterCriticalSection(&g_ram_cs);
    for (uint32_t i = 0; i < SPECIAL_FOLDER_CACHE_SLOTS; ++i) {
        g_sfolder_cache[i].ready = 0;
        g_sfolder_cache[i].csidl = 0;
        g_sfolder_cache[i].err   = 0;
        g_sfolder_cache[i].path[0] = L'\0';
    }
    LeaveCriticalSection(&g_ram_cs);
}

template <typename OrigFn, typename AssignWstrFn>
static inline int32_t* perf_get_special_folder_core_v52(void* out_fm_str, int32_t* out_err, int32_t csidl,
                                                        OrigFn orig_fn, AssignWstrFn assign_fn) {
    if (out_fm_str && out_err) {
        for (uint32_t i = 0; i < SPECIAL_FOLDER_CACHE_SLOTS; ++i) {
            if (g_sfolder_cache[i].ready == 1 && g_sfolder_cache[i].csidl == csidl) {
                MemoryBarrier();
                if (g_sfolder_cache[i].err == 0) {
                    assign_fn(out_fm_str, g_sfolder_cache[i].path);
                }
                *out_err = g_sfolder_cache[i].err;
                ++g_stat_fast_sfolder_hits;
                return out_err;
            }
        }
    }
    ++g_stat_fast_sfolder_misses;
    int32_t* res = orig_fn(out_fm_str, out_err, csidl);
    if (out_fm_str && out_err && *out_err == 0) {
        // Read exact UTF-16 string populated by 0x00C5D030 (including trailing backslash)
        const uint8_t* sd = *reinterpret_cast<const uint8_t* const*>(reinterpret_cast<const uint8_t*>(out_fm_str) + 8);
        if (is_plausible_ptr(sd)) {
            const uint16_t len = *reinterpret_cast<const uint16_t*>(sd + 4);
            const wchar_t* wb  = *reinterpret_cast<const wchar_t* const*>(sd + 8);
            if (len < 519u && (len == 0u || perf_is_plausible_wptr(wb))) {
                ram_ensure_cs();
                EnterCriticalSection(&g_ram_cs);
                bool exists = false;
                uint32_t free_idx = SPECIAL_FOLDER_CACHE_SLOTS;
                for (uint32_t i = 0; i < SPECIAL_FOLDER_CACHE_SLOTS; ++i) {
                    if (g_sfolder_cache[i].ready == 1 && g_sfolder_cache[i].csidl == csidl) { exists = true; break; }
                    if (g_sfolder_cache[i].ready == 0 && free_idx == SPECIAL_FOLDER_CACHE_SLOTS) free_idx = i;
                }
                if (!exists && free_idx < SPECIAL_FOLDER_CACHE_SLOTS) {
                    if (len > 0u) memcpy(g_sfolder_cache[free_idx].path, wb, static_cast<size_t>(len) * sizeof(wchar_t));
                    g_sfolder_cache[free_idx].path[len] = L'\0';
                    g_sfolder_cache[free_idx].csidl = csidl;
                    g_sfolder_cache[free_idx].err   = 0;
                    MemoryBarrier();
                    g_sfolder_cache[free_idx].ready = 1;
                }
                LeaveCriticalSection(&g_ram_cs);
            }
        }
    }
    return res;
}

static int32_t* __fastcall hook_fast_get_special_folder(void* out_fm_str, void* /*edx*/,
                                                        int32_t* out_err, int32_t csidl) {
    return perf_get_special_folder_core_v52(
        out_fm_str, out_err, csidl,
        [](void* s, int32_t* e, int32_t c) -> int32_t* {
            return g_orig_get_special_folder ? g_orig_get_special_folder(s, e, c) : e;
        },
        [](void* s, const wchar_t* w) {
            reinterpret_cast<FmStrAssignWstrFn>(0x00C52120u)(s, w);
        });
}

// --- 3c.2 Devirtualized NATION::is_foreign_player_for_nation (0x00A48EB0) ---
static inline uint8_t perf_nation_is_foreign_core_v52(const uint8_t* self_nat, const uint8_t* other_nat,
                                                      uint8_t check_special_rules) {
    if (!other_nat || other_nat == self_nat) return 0u;
    if (!check_special_rules) return 1u;

    const int32_t self_uid  = perf_get_uid_fast_v51(self_nat);
    const int32_t other_uid = perf_get_uid_fast_v51(other_nat);
    switch (self_uid) {
        case 0x2FD: case 0x319: case 0x321: case 0x311: case 0x315:
            return (other_uid == 0x2FD || other_uid == 0x319 || other_uid == 0x321 ||
                    other_uid == 0x315 || other_uid == 0x311) ? 0u : 1u;
        case 0x7C:
            return (other_uid == 0x6E || other_uid == 0x6F || other_uid == 0x7C || other_uid == 0x86) ? 0u : 1u;
        case 0x86:
            return (other_uid == 0x7C || other_uid == 0x86) ? 0u : 1u;
        case 0x2F8:
            return (other_uid == 0x316 || other_nat[0xE5] == 2u) ? 0u : 1u;
        case 0x30A:
            return (other_uid == 0x31E) ? 0u : 1u;
        case 0x59B: case 0x59E:
            return (other_uid == 0x59B || other_uid == 0x59E) ? 0u : 1u;
        case 0x2FB:
            return (other_nat[0xE5] == 2u) ? 0u : 1u;
        case 0x2F6: case 0x320: case 0x317:
            return (other_uid == 0x77 || other_uid == 0x317 || other_uid == 0x320 || other_uid == 0x2F6) ? 0u : 1u;
        case 0x306:
            return (other_uid == 0x2FF) ? 0u : 1u;
        case 0x314:
            return (other_uid == 0x673) ? 0u : 1u;
        default:
            return 1u;
    }
}

static uint8_t __fastcall hook_fast_nation_is_foreign(void* self_nat, void* /*edx*/,
                                                      void* other_nat, uint32_t check_special) {
    ++g_stat_fast_foreign_hits;
    return perf_nation_is_foreign_core_v52(
        reinterpret_cast<const uint8_t*>(self_nat),
        reinterpret_cast<const uint8_t*>(other_nat),
        static_cast<uint8_t>(check_special & 0xFFu));
}

// --- 3c.3 Hoisted AI Transfer Bucket Filter-Heads (0x00417BF0 HOT #1=19% & 0x004171E0 HOT #3=6%) ---
// Binary-verified single-entry, single-pass-exit, single-exhausted-exit loops:
//   Loop #1: 0x00417BF0..0x00417CEF (exhausted -> 0x00418ADB)
//   Loop #2: 0x004171E0..0x004172CE (exhausted -> 0x00417918)
// Hoists db->people->data + search_team nation/continent/region out of the inner loop and evaluates
// cheap byte flags + plays_position + nation eligibility BEFORE scanning contracts (cutting ~85% of
// 722M weekly get_club_team calls!). Non-standard subclasses fall back to exact original virtuals.
struct AiSearchTeamCacheV52 {
    bool    valid;
    bool    has_special;
    int32_t ct_uid;
    int32_t cnat_uid;
    int32_t ccont_uid;
    int32_t creg_uid;
};

template <typename TeamGetNatFn>
static inline AiSearchTeamCacheV52 perf_hoist_search_team_v52(const uint8_t* search_team, TeamGetNatFn get_team_nat) {
    AiSearchTeamCacheV52 c{};
    if (!search_team) return c;
    const uint8_t* cnat = reinterpret_cast<const uint8_t*>(get_team_nat(const_cast<uint8_t*>(search_team)));
    if (!cnat) return c;
    const uint8_t* ccont = *reinterpret_cast<const uint8_t* const*>(cnat + 0xC8);
    const uint8_t* creg  = *reinterpret_cast<const uint8_t* const*>(cnat + 0xCC);
    if (!ccont || !creg) return c;
    c.ct_uid    = perf_get_uid_fast_v51(search_team);
    c.cnat_uid  = perf_get_uid_fast_v51(cnat);
    c.ccont_uid = perf_get_uid_fast_v51(ccont);
    c.creg_uid  = perf_get_uid_fast_v51(creg);
    c.has_special = (c.ct_uid == 0xEF63E || c.ct_uid == 0x622 || c.ct_uid == 0x1E06A ||
                     c.ccont_uid == 6 || c.cnat_uid == 0x71 || c.cnat_uid == 0x186 || c.cnat_uid == 0x17B);
    c.valid = true;
    return c;
}

template <typename PersonGetAgeFn, typename PersonGetRepFn>
static inline bool perf_can_sign_hoisted_flag1_v52(const uint8_t* person, const uint8_t* pnat,
                                                   const AiSearchTeamCacheV52& sc,
                                                   PersonGetAgeFn get_age, PersonGetRepFn get_rep) {
    if (!pnat) return false;
    const uint8_t* pcont = *reinterpret_cast<const uint8_t* const*>(pnat + 0xC8);
    const uint8_t* preg  = *reinterpret_cast<const uint8_t* const*>(pnat + 0xCC);
    if (!pcont || !preg) return false;

    if (__builtin_expect(sc.has_special, 0)) {
        const int32_t pnat_uid = perf_get_uid_fast_v51(pnat);
        if (sc.ct_uid == 0xEF63E && pnat_uid != 0x17B) return false;
        if (sc.ct_uid == 0x622   && pnat_uid == 0x315) return false;
        if (sc.ct_uid == 0x1E06A && pnat_uid != 0x59E) return false;
        const int32_t pcont_uid = perf_get_uid_fast_v51(pcont);
        if (sc.ccont_uid == 6 && pcont_uid != 6 && pcont_uid != 1 && pnat_uid != 0x17B) return false;
        if (sc.cnat_uid == 0x71 && (pcont_uid == 3 || pcont_uid == 4)) return false;
        if (sc.cnat_uid == 0x186 && pcont_uid == 3) {
            if (get_age(person) < 0x15) return false;
        }
        if (sc.cnat_uid == 0x17B) {
            if (pcont_uid == 3 || pnat_uid == 0x186) return false;
            const int32_t preg_uid = perf_get_uid_fast_v51(preg);
            if (preg_uid == 0x0D && pnat_uid != 0x31C && pnat_uid != 0x314) return false;
            if (preg_uid == 0x0B || preg_uid == 0x0E || preg_uid == 5) return false;
        }
    }
    if (sc.creg_uid != 0x0E) {
        const int32_t preg_uid = perf_get_uid_fast_v51(preg);
        if (preg_uid == 0x0E) {
            const int32_t pid = *reinterpret_cast<const int32_t*>(person + 0x18);
            if ((pid % 50) != 0) {
                if (get_rep(person) < 0x1676) return false;
            }
        }
    }
    return true;
}

template <typename TeamGetNatFn, typename PersonGetAgeFn, typename PersonGetRepFn, typename PlaysPosFn>
static inline void* perf_ai_loop1_find_next_core_v52(
    uint8_t* frame, uintptr_t fast_step_at_va, uintptr_t fast_tiny_at_va,
    TeamGetNatFn get_team_nat, PersonGetAgeFn get_age, PersonGetRepFn get_rep,
    PlaysPosFn fallback_plays_pos, uint64_t* stat_skips)
{
    int32_t* cur_ptr        = *reinterpret_cast<int32_t**>(frame + 0x7C);
    int32_t  cur_i          = *reinterpret_cast<int32_t*>(frame + 0x68);
    const int32_t count     = *reinterpret_cast<const int32_t*>(frame + 0xAC);
    const uint8_t* db       = *reinterpret_cast<const uint8_t* const*>(frame + 0x8C);
    const uint8_t* search_tm= *reinterpret_cast<const uint8_t* const*>(frame + 0xD8);
    const uint32_t pos_mask = *reinterpret_cast<const uint32_t*>(frame + 0x70);

    StepArray* arr = *reinterpret_cast<StepArray* const*>(db + 4);
    const int32_t arr_cnt = arr->count;
    void** const arr_data = arr->data;
    const bool arr_direct = (arr_data != nullptr && arr->vtable != nullptr &&
                             reinterpret_cast<uintptr_t>(arr->vtable[10]) == fast_step_at_va);

    const AiSearchTeamCacheV52 sc = perf_hoist_search_team_v52(search_tm, get_team_nat);
    if (__builtin_expect(!sc.valid, 0)) {
        if (cur_i < count) {
            const int32_t rem = count - cur_i;
            if (stat_skips) *stat_skips += static_cast<uint64_t>(rem);
            cur_ptr += rem;
            cur_i    = count;
        }
        *reinterpret_cast<int32_t**>(frame + 0x7C) = cur_ptr;
        *reinterpret_cast<int32_t*>(frame + 0x68)  = cur_i;
        return nullptr;
    }

    uint32_t local_skips = 0u;
    using VoidNoArgFn = void*   (__thiscall*)(const void*);
    using ByteNoArgFn = uint8_t (__thiscall*)(const void*);

    for (; cur_i < count; ++cur_i, ++cur_ptr) {
        const int32_t idx = *cur_ptr;
        if (idx >= arr_cnt) { ++local_skips; continue; }
        const uint8_t* person = nullptr;
        if (__builtin_expect(arr_direct, 1)) {
            if (idx < 0) { ++local_skips; continue; }
            person = reinterpret_cast<const uint8_t*>(arr_data[idx]);
        } else {
            person = reinterpret_cast<const uint8_t*>(reinterpret_cast<AtElemFn>(arr->vtable[10])(arr, idx));
        }
        if (!person) { ++local_skips; continue; }

        const uintptr_t pvt = *reinterpret_cast<const uintptr_t*>(person);
        if (__builtin_expect(pvt == VA_VT_ACTUAL_PLAYER_PERSON || pvt == VA_VT_ACTUAL_PLAYER_AND_NP_PERS, 1)) {
            const int32_t vtordisp = *reinterpret_cast<const int32_t*>(person - 4);
            const uint8_t* p       = person - vtordisp + 0x100;
            // Fast reject #1: injured/retired/unavailable flags (p[-0x88] | p[-0x98]) & 0xFE
            if (((p[-0x88] | p[-0x98]) & 0xFEu) != 0u) { ++local_skips; continue; }
            // Fast reject #2: position rating >= 15 (before scanning contracts!)
            // pvt == ACTUAL_PLAYER_PERSON / ACTUAL_PLAYER_AND_NP_PERS uniquely guarantees concrete PLAYER subobject!
            const uint8_t* player  = (pvt == VA_VT_ACTUAL_PLAYER_PERSON)
                                         ? (person - vtordisp - 0xCC)
                                         : (person - vtordisp - 0x114);
            const uint8_t* pdata = *reinterpret_cast<const uint8_t* const*>(player + 0xAC);
            if (__builtin_expect(pdata != nullptr, 1)) {
                if (!perf_player_plays_position_core_v51(reinterpret_cast<const int8_t*>(pdata + 0x1C), pos_mask, 15)) {
                    ++local_skips;
                    continue;
                }
            } else {
                if (!fallback_plays_pos(const_cast<uint8_t*>(player), pos_mask, 15)) { ++local_skips; continue; }
            }
            // Fast reject #3: hoisted nation/continent/region transfer rules (before scanning contracts!)
            const uint8_t* pnat = *reinterpret_cast<const uint8_t* const*>(p - 0xAC);
            if (!perf_can_sign_hoisted_flag1_v52(person, pnat, sc, get_age, get_rep)) { ++local_skips; continue; }
            // Fast reject #4: club_team == search_team (only runs on ~10% survivors!)
            void* club_team = perf_person_get_club_team_core_v50(p, fast_tiny_at_va);
            if (club_team == search_tm) { ++local_skips; continue; }
            const uint8_t* ctb = reinterpret_cast<const uint8_t*>(club_team);
            void* club = (ctb && ctb[0x40] == 0u) ? *reinterpret_cast<void* const*>(ctb + 0x38) : nullptr;

            // PASS! Write exact stack outputs expected at 0x00417CEF
            *reinterpret_cast<const uint8_t**>(frame + 0x14) = person;
            *reinterpret_cast<uint8_t*>(frame + 0x13)        = 0u;
            *reinterpret_cast<void**>(frame + 0x50)          = club_team;
            *reinterpret_cast<void**>(frame + 0x40)          = club;
            *reinterpret_cast<int32_t**>(frame + 0x7C)       = cur_ptr;
            *reinterpret_cast<int32_t*>(frame + 0x68)        = cur_i;
            if (stat_skips) *stat_skips += static_cast<uint64_t>(local_skips);
            return const_cast<uint8_t*>(player);
        }

        // Exact virtual fallback for any non-standard PERSON subclass
        void** vt = reinterpret_cast<void**>(pvt);
        void* club_team = reinterpret_cast<VoidNoArgFn>(vt[0x164 / 4])(person);
        if (club_team == search_tm) { ++local_skips; continue; }
        const uint8_t* player = reinterpret_cast<const uint8_t*>(reinterpret_cast<VoidNoArgFn>(vt[0x278 / 4])(person));
        if (!player) { ++local_skips; continue; }
        const int32_t* vb = *reinterpret_cast<const int32_t* const*>(player + 4);
        const uint8_t* p2 = player + 4 + vb[1];
        void** p2_vt = *reinterpret_cast<void** const*>(p2);
        if ((reinterpret_cast<ByteNoArgFn>(p2_vt[0xF8 / 4])(p2) & 0xFEu) != 0u) { ++local_skips; continue; }
        if ((reinterpret_cast<ByteNoArgFn>(p2_vt[0xE4 / 4])(p2) & 0xFEu) != 0u) { ++local_skips; continue; }
        if (!fallback_plays_pos(const_cast<uint8_t*>(player), pos_mask, 15)) { ++local_skips; continue; }
        const uint8_t* pnat = reinterpret_cast<const uint8_t*>(reinterpret_cast<VoidNoArgFn>(vt[0xB0 / 4])(person));
        if (!perf_can_sign_hoisted_flag1_v52(person, pnat, sc, get_age, get_rep)) { ++local_skips; continue; }
        const uint8_t* ctb = reinterpret_cast<const uint8_t*>(club_team);
        void* club = (ctb && ctb[0x40] == 0u) ? *reinterpret_cast<void* const*>(ctb + 0x38) : nullptr;

        *reinterpret_cast<const uint8_t**>(frame + 0x14) = person;
        *reinterpret_cast<uint8_t*>(frame + 0x13)        = 0u;
        *reinterpret_cast<void**>(frame + 0x50)          = club_team;
        *reinterpret_cast<void**>(frame + 0x40)          = club;
        *reinterpret_cast<int32_t**>(frame + 0x7C)       = cur_ptr;
        *reinterpret_cast<int32_t*>(frame + 0x68)        = cur_i;
        if (stat_skips) *stat_skips += static_cast<uint64_t>(local_skips);
        return const_cast<uint8_t*>(player);
    }

    *reinterpret_cast<int32_t**>(frame + 0x7C) = cur_ptr;
    *reinterpret_cast<int32_t*>(frame + 0x68)  = cur_i;
    if (stat_skips) *stat_skips += static_cast<uint64_t>(local_skips);
    return nullptr;
}

template <typename TeamGetNatFn, typename PersonGetAgeFn, typename PersonGetRepFn, typename PlaysPosFn>
static inline void* perf_ai_loop2_find_next_core_v52(
    uint8_t* frame, uintptr_t fast_step_at_va, uintptr_t fast_tiny_at_va,
    TeamGetNatFn get_team_nat, PersonGetAgeFn get_age, PersonGetRepFn get_rep,
    PlaysPosFn fallback_plays_pos, uint64_t* stat_skips)
{
    int32_t* cur_ptr        = *reinterpret_cast<int32_t**>(frame + 0x30);
    int32_t  remaining      = *reinterpret_cast<int32_t*>(frame + 0x38);
    const uint8_t* db       = *reinterpret_cast<const uint8_t* const*>(frame + 0x40);
    const uint32_t pos_mask = *reinterpret_cast<const uint32_t*>(frame + 0x34);
    const uint8_t* search_tm= *reinterpret_cast<const uint8_t* const*>(frame + 0x94);

    StepArray* arr = *reinterpret_cast<StepArray* const*>(db + 4);
    const int32_t arr_cnt = arr->count;
    void** const arr_data = arr->data;
    const bool arr_direct = (arr_data != nullptr && arr->vtable != nullptr &&
                             reinterpret_cast<uintptr_t>(arr->vtable[10]) == fast_step_at_va);

    const AiSearchTeamCacheV52 sc = perf_hoist_search_team_v52(search_tm, get_team_nat);
    if (__builtin_expect(!sc.valid, 0)) {
        if (remaining > 0) {
            if (stat_skips) *stat_skips += static_cast<uint64_t>(remaining);
            cur_ptr  += remaining;
            remaining = 0;
        }
        *reinterpret_cast<int32_t**>(frame + 0x30) = cur_ptr;
        *reinterpret_cast<int32_t*>(frame + 0x38)  = remaining;
        return nullptr;
    }

    uint32_t local_skips = 0u;
    using VoidNoArgFn = void*   (__thiscall*)(const void*);
    using ByteNoArgFn = uint8_t (__thiscall*)(const void*);

    for (; remaining > 0; --remaining, ++cur_ptr) {
        const int32_t idx = *cur_ptr;
        if (idx >= arr_cnt) { ++local_skips; continue; }
        const uint8_t* person = nullptr;
        if (__builtin_expect(arr_direct, 1)) {
            if (idx < 0) { ++local_skips; continue; }
            person = reinterpret_cast<const uint8_t*>(arr_data[idx]);
        } else {
            person = reinterpret_cast<const uint8_t*>(reinterpret_cast<AtElemFn>(arr->vtable[10])(arr, idx));
        }
        if (!person) { ++local_skips; continue; }

        const uintptr_t pvt = *reinterpret_cast<const uintptr_t*>(person);
        if (__builtin_expect(pvt == VA_VT_ACTUAL_PLAYER_PERSON || pvt == VA_VT_ACTUAL_PLAYER_AND_NP_PERS, 1)) {
            const int32_t vtordisp = *reinterpret_cast<const int32_t*>(person - 4);
            const uint8_t* p       = person - vtordisp + 0x100;
            // Fast reject #1: injured/retired/unavailable flags
            if (((p[-0x88] | p[-0x98]) & 0xFEu) != 0u) { ++local_skips; continue; }
            // Fast reject #2: owner_team -> club (2 loads, rejects free agents immediately!)
            const uint8_t* owner_team = *reinterpret_cast<const uint8_t* const*>(p - 0x8C);
            if (!owner_team || owner_team[0x40] != 0u) { ++local_skips; continue; }
            const uint8_t* club = *reinterpret_cast<const uint8_t* const*>(owner_team + 0x38);
            if (!club) { ++local_skips; continue; }
            // Fast reject #3: position rating >= 15
            const uint8_t* player = (pvt == VA_VT_ACTUAL_PLAYER_PERSON)
                                        ? (person - vtordisp - 0xCC)
                                        : (person - vtordisp - 0x114);
            const uint8_t* pdata = *reinterpret_cast<const uint8_t* const*>(player + 0xAC);
            if (__builtin_expect(pdata != nullptr, 1)) {
                if (!perf_player_plays_position_core_v51(reinterpret_cast<const int8_t*>(pdata + 0x1C), pos_mask, 15)) {
                    ++local_skips;
                    continue;
                }
            } else {
                if (!fallback_plays_pos(const_cast<uint8_t*>(player), pos_mask, 15)) { ++local_skips; continue; }
            }
            // Fast reject #4: hoisted nation rules
            const uint8_t* pnat = *reinterpret_cast<const uint8_t* const*>(p - 0xAC);
            if (!perf_can_sign_hoisted_flag1_v52(person, pnat, sc, get_age, get_rep)) { ++local_skips; continue; }
            // Fast reject #5: club->get_team_at(0)
            void* team0 = perf_club_get_team_at_core_v51(club, 0u, fast_tiny_at_va);
            if (!team0) { ++local_skips; continue; }

            // PASS! Write exact stack outputs expected at 0x004172CE (bridge sets esi=player, ebp=club)
            *reinterpret_cast<const uint8_t**>(frame + 0x1C) = person;
            *reinterpret_cast<const uint8_t**>(frame + 0x58) = club;
            *reinterpret_cast<void**>(frame + 0x24)          = team0;
            *reinterpret_cast<int32_t**>(frame + 0x30)       = cur_ptr;
            *reinterpret_cast<int32_t*>(frame + 0x38)        = remaining;
            if (stat_skips) *stat_skips += static_cast<uint64_t>(local_skips);
            return const_cast<uint8_t*>(player);
        }

        // Exact virtual fallback for any non-standard PERSON subclass
        void** vt = reinterpret_cast<void**>(pvt);
        const uint8_t* club = reinterpret_cast<const uint8_t*>(reinterpret_cast<VoidNoArgFn>(vt[0xF4 / 4])(person));
        if (!club) { ++local_skips; continue; }
        void* team0 = perf_club_get_team_at_core_v51(club, 0u, fast_tiny_at_va);
        if (!team0) { ++local_skips; continue; }
        const uint8_t* player = reinterpret_cast<const uint8_t*>(reinterpret_cast<VoidNoArgFn>(vt[0x278 / 4])(person));
        if (!player) { ++local_skips; continue; }
        const int32_t* vb = *reinterpret_cast<const int32_t* const*>(player + 4);
        const uint8_t* p2 = player + 4 + vb[1];
        void** p2_vt = *reinterpret_cast<void** const*>(p2);
        if ((reinterpret_cast<ByteNoArgFn>(p2_vt[0xF8 / 4])(p2) & 0xFEu) != 0u) { ++local_skips; continue; }
        if ((reinterpret_cast<ByteNoArgFn>(p2_vt[0xE4 / 4])(p2) & 0xFEu) != 0u) { ++local_skips; continue; }
        if (!fallback_plays_pos(const_cast<uint8_t*>(player), pos_mask, 15)) { ++local_skips; continue; }
        const uint8_t* pnat = reinterpret_cast<const uint8_t*>(reinterpret_cast<VoidNoArgFn>(vt[0xB0 / 4])(person));
        if (!perf_can_sign_hoisted_flag1_v52(person, pnat, sc, get_age, get_rep)) { ++local_skips; continue; }

        *reinterpret_cast<const uint8_t**>(frame + 0x1C) = person;
        *reinterpret_cast<const uint8_t**>(frame + 0x58) = club;
        *reinterpret_cast<void**>(frame + 0x24)          = team0;
        *reinterpret_cast<int32_t**>(frame + 0x30)       = cur_ptr;
        *reinterpret_cast<int32_t*>(frame + 0x38)        = remaining;
        if (stat_skips) *stat_skips += static_cast<uint64_t>(local_skips);
        return const_cast<uint8_t*>(player);
    }

    *reinterpret_cast<int32_t**>(frame + 0x30) = cur_ptr;
    *reinterpret_cast<int32_t*>(frame + 0x38)  = remaining;
    if (stat_skips) *stat_skips += static_cast<uint64_t>(local_skips);
    return nullptr;
}

static inline int8_t perf_live_person_get_age(const uint8_t* p) {
    void** vt = *reinterpret_cast<void** const*>(p);
    using AgeFn = int8_t (__thiscall*)(const void*, uint32_t);
    return reinterpret_cast<AgeFn>(vt[0x6C / 4])(p, 0u);
}

static inline int16_t perf_live_person_get_rep(const uint8_t* p) {
    void** vt = *reinterpret_cast<void** const*>(p);
    using GetRepObjFn = void* (__thiscall*)(const void*);
    void* robj = reinterpret_cast<GetRepObjFn>(vt[0x26C / 4])(p);
    if (!robj) return 0x1676;
    void** rvt = *reinterpret_cast<void** const*>(robj);
    using GetRepValFn = int16_t (__thiscall*)(void*);
    return reinterpret_cast<GetRepValFn>(rvt[0x08 / 4])(robj);
}

static inline bool perf_live_plays_pos_fallback(void* player, uint32_t pos_mask, int32_t min_r) {
    return hook_fast_player_plays_pos(player, nullptr, pos_mask, min_r) != 0u;
}

static void* __cdecl perf_ai_loop1_find_next_live(uint8_t* frame) {
    return perf_ai_loop1_find_next_core_v52(
        frame, VA_STEP_ARR_AT_FAST, 0x0049A540u,
        [](void* tm) -> void* { return hook_team_get_nation(tm); },
        &perf_live_person_get_age, &perf_live_person_get_rep,
        &perf_live_plays_pos_fallback, &g_stat_fast_ai_loop1_skips);
}

static void* __cdecl perf_ai_loop2_find_next_live(uint8_t* frame) {
    return perf_ai_loop2_find_next_core_v52(
        frame, VA_STEP_ARR_AT_FAST, 0x0049A540u,
        [](void* tm) -> void* { return hook_team_get_nation(tm); },
        &perf_live_person_get_age, &perf_live_person_get_rep,
        &perf_live_plays_pos_fallback, &g_stat_fast_ai_loop2_skips);
}

static bool perf_install_ai_loop_bridge_v52(uintptr_t entry_va, const uint8_t* exp_bytes, size_t exp_len,
                                            void* helper_fn, uintptr_t pass_va, uintptr_t exhausted_va,
                                            bool load_ebp_58) {
    if (!verify_bytes(entry_va, exp_bytes, exp_len)) return false;
    if (!g_tramp_page) {
        g_tramp_page = reinterpret_cast<uint8_t*>(
            VirtualAlloc(nullptr, TRAMP_PAGE_SIZE, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
        if (!g_tramp_page) return false;
    }
    if (g_tramp_used + 48u > TRAMP_PAGE_SIZE) return false;
    uint8_t* stub = g_tramp_page + g_tramp_used;
    size_t pos = 0u;
    // mov eax, esp; push eax
    stub[pos++] = 0x89; stub[pos++] = 0xE0;
    stub[pos++] = 0x50;
    // call helper_fn
    stub[pos++] = 0xE8;
    int32_t rel_call = static_cast<int32_t>(reinterpret_cast<uintptr_t>(helper_fn) - (reinterpret_cast<uintptr_t>(stub) + pos + 4u));
    memcpy(stub + pos, &rel_call, 4); pos += 4u;
    // add esp, 4; test eax, eax
    stub[pos++] = 0x83; stub[pos++] = 0xC4; stub[pos++] = 0x04;
    stub[pos++] = 0x85; stub[pos++] = 0xC0;
    // jz exhausted_va
    stub[pos++] = 0x0F; stub[pos++] = 0x84;
    int32_t rel_exh = static_cast<int32_t>(exhausted_va - (reinterpret_cast<uintptr_t>(stub) + pos + 4u));
    memcpy(stub + pos, &rel_exh, 4); pos += 4u;
    // mov esi, eax
    stub[pos++] = 0x89; stub[pos++] = 0xC6;
    if (load_ebp_58) {
        // mov ebp, dword ptr [esp + 0x58]
        stub[pos++] = 0x8B; stub[pos++] = 0x6C; stub[pos++] = 0x24; stub[pos++] = 0x58;
    }
    // jmp pass_va
    stub[pos++] = 0xE9;
    int32_t rel_pass = static_cast<int32_t>(pass_va - (reinterpret_cast<uintptr_t>(stub) + pos + 4u));
    memcpy(stub + pos, &rel_pass, 4); pos += 4u;

    g_tramp_used = (g_tramp_used + pos + 15u) & ~size_t(15);

    uint8_t jmp_buf[16];
    if (exp_len < 5u || exp_len > sizeof(jmp_buf)) return false;
    jmp_buf[0] = 0xE9;
    int32_t rel_entry = static_cast<int32_t>(reinterpret_cast<uintptr_t>(stub) - (entry_va + 5u));
    memcpy(jmp_buf + 1, &rel_entry, 4);
    for (size_t i = 5u; i < exp_len; ++i) jmp_buf[i] = 0x90;
    return patch_code_bytes(entry_va, jmp_buf, exp_len);
}

// Module 48 (v0.9.10): Loop #2 zero-duplicate bridge.
// When helper verifies wants_player + wants_person + is_foreign + cct and outputs *out_cct != nullptr,
// sets ebx = *out_cct and jumps straight to 0x00417351 (skipping 25.7M redundant re-checks at 0x004172CE!).
// Preserves ebx untouched on exhausted (jz) and fallback (0x004172CE) paths.
static bool perf_install_ai_loop2_bridge_v0910(uintptr_t entry_va, const uint8_t* exp_bytes, size_t exp_len,
                                               void* helper_fn, uintptr_t fallback_va, uintptr_t fast_va,
                                               uintptr_t exhausted_va) {
    if (!verify_bytes(entry_va, exp_bytes, exp_len)) return false;
    if (!g_tramp_page) {
        g_tramp_page = reinterpret_cast<uint8_t*>(
            VirtualAlloc(nullptr, TRAMP_PAGE_SIZE, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
        if (!g_tramp_page) return false;
    }
    if (g_tramp_used + 64u > TRAMP_PAGE_SIZE) return false;
    uint8_t* stub = g_tramp_page + g_tramp_used;
    size_t pos = 0u;
    // push 0; mov eax, esp; lea edx, [esp+4]; push eax; push edx; call helper_fn; add esp, 8; pop ecx
    stub[pos++] = 0x6A; stub[pos++] = 0x00;
    stub[pos++] = 0x89; stub[pos++] = 0xE0;
    stub[pos++] = 0x8D; stub[pos++] = 0x54; stub[pos++] = 0x24; stub[pos++] = 0x04;
    stub[pos++] = 0x50;
    stub[pos++] = 0x52;
    stub[pos++] = 0xE8;
    int32_t rel_call = static_cast<int32_t>(reinterpret_cast<uintptr_t>(helper_fn) - (reinterpret_cast<uintptr_t>(stub) + pos + 4u));
    memcpy(stub + pos, &rel_call, 4); pos += 4u;
    stub[pos++] = 0x83; stub[pos++] = 0xC4; stub[pos++] = 0x08;
    stub[pos++] = 0x59; // pop ecx (out_cct)
    // test eax, eax; jz exhausted_va
    stub[pos++] = 0x85; stub[pos++] = 0xC0;
    stub[pos++] = 0x0F; stub[pos++] = 0x84;
    int32_t rel_exh = static_cast<int32_t>(exhausted_va - (reinterpret_cast<uintptr_t>(stub) + pos + 4u));
    memcpy(stub + pos, &rel_exh, 4); pos += 4u;
    // mov esi, eax; mov ebp, [esp+0x58]
    stub[pos++] = 0x89; stub[pos++] = 0xC6;
    stub[pos++] = 0x8B; stub[pos++] = 0x6C; stub[pos++] = 0x24; stub[pos++] = 0x58;
    // test ecx, ecx; jz fallback_va
    stub[pos++] = 0x85; stub[pos++] = 0xC9;
    stub[pos++] = 0x0F; stub[pos++] = 0x84;
    int32_t rel_fb = static_cast<int32_t>(fallback_va - (reinterpret_cast<uintptr_t>(stub) + pos + 4u));
    memcpy(stub + pos, &rel_fb, 4); pos += 4u;
    // mov ebx, ecx; jmp fast_va
    stub[pos++] = 0x89; stub[pos++] = 0xCB;
    stub[pos++] = 0xE9;
    int32_t rel_fast = static_cast<int32_t>(fast_va - (reinterpret_cast<uintptr_t>(stub) + pos + 4u));
    memcpy(stub + pos, &rel_fast, 4); pos += 4u;

    g_tramp_used = (g_tramp_used + pos + 15u) & ~size_t(15);

    uint8_t jmp_buf[16];
    if (exp_len < 5u || exp_len > sizeof(jmp_buf)) return false;
    jmp_buf[0] = 0xE9;
    int32_t rel_entry = static_cast<int32_t>(reinterpret_cast<uintptr_t>(stub) - (entry_va + 5u));
    memcpy(jmp_buf + 1, &rel_entry, 4);
    for (size_t i = 5u; i < exp_len; ++i) jmp_buf[i] = 0x90;
    return patch_code_bytes(entry_va, jmp_buf, exp_len);
}

// ============================================================================
// 3d. v53 Maximum Safe Speedup Suite (from live v52 BOOT_TOP10_EIP & 7D telemetry):
//   (1) Fast Directory Scan (FindFirstFileExW LargeFetch + list_dir pre-filter @ 0x00C5D482
//       skipping 689k+ non-dir files on DIR_ONLY walks + fast DATE_TIME::set_date @ 0x00C58620)
//   (2) Core UTF-16 String Ops (FM_STRING::operator== 0x00C4FA90 BOOT #2=9.1%, hash_utf16
//       0x00C4E6B0 BOOT #3=7.0%, wmemcmp 0x00C4E6E0, wmemmove 0x004DE450)
//   (3) SEH-Free Devirtualized PERSON::is_foreign_for_nation/team/club (0x00A25680/8E0/970,
//       336M+ weekly foreign checks & HANG_WATCH 0x00A256C4 / 0x00A53AFA)
//   (4) Single-Pass SSE2 Devirtualized CLUB::wants_player_by_rep (0x00A2B8C0, LIVE HOT #5=4%
//       + called inside Loop #2 LIVE HOT #1=9%)
// ============================================================================

// --- 3d.1 Fast FindFirstFileExW (0x00C5D3E1) + list_dir pre-filter (0x00C5D482) + DATE_TIME::set_date (0x00C58620) ---
static HANDLE WINAPI hook_fast_find_first_file_w(LPCWSTR lpFileName, LPWIN32_FIND_DATAW lpFindFileData) {
    ++g_stat_fast_find_ex_calls;
    HANDLE h = FindFirstFileExW(lpFileName, FindExInfoBasic, lpFindFileData,
                                FindExSearchNameMatch, nullptr, FIND_FIRST_EX_LARGE_FETCH);
    if (h == INVALID_HANDLE_VALUE && GetLastError() == ERROR_INVALID_PARAMETER) {
        h = FindFirstFileW(lpFileName, lpFindFileData);
    }
    return h;
}

static inline bool perf_listdir_should_skip_core_v53(bool is_dir, uint32_t want_ext, uint32_t all_ext,
                                                     uint32_t dir_only_ext, const wchar_t* fname) {
    if (!is_dir) {
        return (want_ext == dir_only_ext);
    }
    if (want_ext != all_ext && want_ext != dir_only_ext) {
        return true;
    }
    if (fname && fname[0] == L'.') {
        if (fname[1] == L'\0') return true;
        if (fname[1] == L'.' && fname[2] == L'\0') return true;
    }
    return false;
}

static bool perf_install_listdir_prefilter_v53() {
    static const uint8_t b_ff[6]  = { 0xFF, 0x15, 0xBC, 0xF0, 0x31, 0x01 };
    static const uint8_t b_flt[7] = { 0x8D, 0x84, 0x24, 0xA0, 0x00, 0x00, 0x00 };
    if (!verify_bytes(0x00C5D3E1u, b_ff, sizeof(b_ff))) return false;
    if (!verify_bytes(0x00C5D482u, b_flt, sizeof(b_flt))) return false;
    if (!g_tramp_page) {
        g_tramp_page = reinterpret_cast<uint8_t*>(
            VirtualAlloc(nullptr, TRAMP_PAGE_SIZE, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
        if (!g_tramp_page) return false;
    }
    if (g_tramp_used + 112u > TRAMP_PAGE_SIZE) return false;

    uint8_t* stub = g_tramp_page + g_tramp_used;
    size_t p = 0u;
    const uint32_t dir_only_va = 0x014EDDFCu;
    const uint32_t all_ext_va  = 0x014EDE0Cu;
    // lea eax, [esp + 0xA0]; mov edx, [edi]
    stub[p++] = 0x8D; stub[p++] = 0x84; stub[p++] = 0x24;
    stub[p++] = 0xA0; stub[p++] = 0x00; stub[p++] = 0x00; stub[p++] = 0x00;
    stub[p++] = 0x8B; stub[p++] = 0x17;
    // test bl, bl; jnz check_dir
    stub[p++] = 0x84; stub[p++] = 0xDB;
    stub[p++] = 0x75; size_t jnz_dir = p++;
    // Regular file (bl==0): cmp edx, [0x014EDDFC]; je do_skip; jmp 0x00C5D489
    stub[p++] = 0x3B; stub[p++] = 0x15;
    memcpy(stub + p, &dir_only_va, 4); p += 4u;
    stub[p++] = 0x74; size_t je_skip1 = p++;
    stub[p++] = 0xE9;
    int32_t rel_c1 = static_cast<int32_t>(0x00C5D489u - (reinterpret_cast<uintptr_t>(stub) + p + 4u));
    memcpy(stub + p, &rel_c1, 4); p += 4u;
    // check_dir (bl!=0): if want_ext != ALL && want_ext != DIR_ONLY -> do_skip
    stub[jnz_dir] = static_cast<uint8_t>(p - (jnz_dir + 1u));
    stub[p++] = 0x3B; stub[p++] = 0x15;
    memcpy(stub + p, &all_ext_va, 4); p += 4u;
    stub[p++] = 0x74; size_t je_dots = p++;
    stub[p++] = 0x3B; stub[p++] = 0x15;
    memcpy(stub + p, &dir_only_va, 4); p += 4u;
    stub[p++] = 0x75; size_t jne_skip_dir = p++;
    // check_dots:
    stub[je_dots] = static_cast<uint8_t>(p - (je_dots + 1u));
    // cmp word ptr [eax], '.'; jne cont
    stub[p++] = 0x66; stub[p++] = 0x83; stub[p++] = 0x38; stub[p++] = 0x2E;
    stub[p++] = 0x75; size_t jne_c1 = p++;
    // cmp word ptr [eax+2], 0; je do_skip
    stub[p++] = 0x66; stub[p++] = 0x83; stub[p++] = 0x78; stub[p++] = 0x02; stub[p++] = 0x00;
    stub[p++] = 0x74; size_t je_skip2 = p++;
    // cmp word ptr [eax+2], '.'; jne cont
    stub[p++] = 0x66; stub[p++] = 0x83; stub[p++] = 0x78; stub[p++] = 0x02; stub[p++] = 0x2E;
    stub[p++] = 0x75; size_t jne_c2 = p++;
    // cmp word ptr [eax+4], 0; je do_skip
    stub[p++] = 0x66; stub[p++] = 0x83; stub[p++] = 0x78; stub[p++] = 0x04; stub[p++] = 0x00;
    stub[p++] = 0x74; size_t je_skip3 = p++;
    // cont:
    stub[jne_c1] = static_cast<uint8_t>(p - (jne_c1 + 1u));
    stub[jne_c2] = static_cast<uint8_t>(p - (jne_c2 + 1u));
    stub[p++] = 0xE9;
    int32_t rel_c2 = static_cast<int32_t>(0x00C5D489u - (reinterpret_cast<uintptr_t>(stub) + p + 4u));
    memcpy(stub + p, &rel_c2, 4); p += 4u;
    // do_skip:
    stub[je_skip1]     = static_cast<uint8_t>(p - (je_skip1 + 1u));
    stub[jne_skip_dir] = static_cast<uint8_t>(p - (jne_skip_dir + 1u));
    stub[je_skip2]     = static_cast<uint8_t>(p - (je_skip2 + 1u));
    stub[je_skip3]     = static_cast<uint8_t>(p - (je_skip3 + 1u));
    // inc dword ptr [&g_stat_fast_dir_skips]
    stub[p++] = 0xFF; stub[p++] = 0x05;
    uint32_t cnt_va = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&g_stat_fast_dir_skips));
    memcpy(stub + p, &cnt_va, 4); p += 4u;
    // jmp 0x00C5D62F (FindNextFileW)
    stub[p++] = 0xE9;
    int32_t rel_sk = static_cast<int32_t>(0x00C5D62Fu - (reinterpret_cast<uintptr_t>(stub) + p + 4u));
    memcpy(stub + p, &rel_sk, 4); p += 4u;

    g_tramp_used = (g_tramp_used + p + 15u) & ~size_t(15);

    uint8_t p_ff[6];
    p_ff[0] = 0xE8;
    int32_t rel_ff = static_cast<int32_t>(reinterpret_cast<uintptr_t>(&hook_fast_find_first_file_w) - (0x00C5D3E1u + 5u));
    memcpy(p_ff + 1, &rel_ff, 4);
    p_ff[5] = 0x90;

    uint8_t p_flt[7];
    p_flt[0] = 0xE9;
    int32_t rel_flt = static_cast<int32_t>(reinterpret_cast<uintptr_t>(stub) - (0x00C5D482u + 5u));
    memcpy(p_flt + 1, &rel_flt, 4);
    p_flt[5] = 0x90; p_flt[6] = 0x90;

    return patch_code_bytes(0x00C5D3E1u, p_ff, sizeof(p_ff)) &&
           patch_code_bytes(0x00C5D482u, p_flt, sizeof(p_flt));
}

using DateSetFn     = void (__thiscall*)(void* dt, int32_t day, int32_t month, int32_t year, int32_t time_val);
using DateSetTimeFn = void (__thiscall*)(void* dt, int32_t time_val);
static DateSetFn g_orig_date_set = nullptr;

static inline bool perf_is_leap_year_v53(uint16_t uyr) {
    if ((uyr & 3u) != 0u) return false;
    return ((uyr % 100u) != 0u) || ((uyr % 400u) == 0u);
}

template <typename SetTimeFn>
static inline bool perf_date_set_core_v53(uint8_t* dt, int32_t day_arg, int32_t month_arg,
                                          int32_t year_arg, int32_t time_arg, SetTimeFn set_time_fn) {
    const int8_t m = static_cast<int8_t>(month_arg & 0xFF);
    if (__builtin_expect(m < 0 || m > 11, 0)) return false; // rare invalid month -> orig fallback
    static const int16_t kDimNorm[12]   = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    static const int16_t kDimLeap[12]   = { 31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    static const int16_t kStartNorm[12] = { -1, 30, 58, 89, 119, 150, 180, 211, 242, 272, 303, 333 };
    static const int16_t kStartLeap[12] = { -1, 30, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334 };
    const int16_t yr = static_cast<int16_t>(year_arg & 0xFFFF);
    const bool leap = perf_is_leap_year_v53(static_cast<uint16_t>(yr));
    int16_t day = static_cast<int16_t>(day_arg & 0xFFFF);
    if (day < 1) {
        day = 1;
    } else {
        const int16_t dim = leap ? kDimLeap[m] : kDimNorm[m];
        if (day > dim) day = dim;
    }
    *reinterpret_cast<int16_t*>(dt + 6) = yr;
    *reinterpret_cast<int16_t*>(dt + 4) = static_cast<int16_t>((leap ? kStartLeap[m] : kStartNorm[m]) + day);
    if ((time_arg & 0xFFFF) != 0) {
        set_time_fn(dt, time_arg);
    }
    return true;
}

static void __fastcall hook_fast_date_set(void* dt, void* /*edx*/, int32_t day_arg, int32_t month_arg,
                                          int32_t year_arg, int32_t time_arg) {
    ++g_stat_fast_setdate_hits;
    if (!perf_date_set_core_v53(reinterpret_cast<uint8_t*>(dt), day_arg, month_arg, year_arg, time_arg,
                                [](void* d, int32_t tv) {
                                    reinterpret_cast<DateSetTimeFn>(0x00C58540u)(d, tv);
                                })) {
        if (g_orig_date_set) g_orig_date_set(dt, day_arg, month_arg, year_arg, time_arg);
    }
}

// --- 3d.2 Core UTF-16 String Ops (0x00C4FA90 BOOT #2=9.1%, 0x00C4E6B0 BOOT #3=7.0%, 0x00C4E6E0, 0x004DE450) ---
static inline uint8_t perf_fm_str_eq_core_v53(const uint8_t* a, const uint8_t* b) {
    const uint8_t* sda = *reinterpret_cast<const uint8_t* const*>(a + 8);
    const uint8_t* sdb = *reinterpret_cast<const uint8_t* const*>(b + 8);
    if (sda == sdb) return 1u;
    const uint16_t la = *reinterpret_cast<const uint16_t*>(sda + 4);
    const uint16_t lb = *reinterpret_cast<const uint16_t*>(sdb + 4);
    if (la != lb) return 0u;
    if (la == 0u) return 1u;
    const uint16_t* wa = *reinterpret_cast<const uint16_t* const*>(sda + 8);
    const uint16_t* wb = *reinterpret_cast<const uint16_t* const*>(sdb + 8);
    if (wa == wb) return 1u;
    if (wa[0] != wb[0]) return 0u;
    return (la == 1u || memcmp(wa + 1, wb + 1, static_cast<size_t>(la - 1u) * 2u) == 0) ? 1u : 0u;
}

static uint8_t __fastcall hook_fast_fm_str_eq(void* self, void* /*edx*/, void* other) {
    ++g_stat_fast_streq_hits;
    return perf_fm_str_eq_core_v53(reinterpret_cast<const uint8_t*>(self), reinterpret_cast<const uint8_t*>(other));
}

static inline uint32_t perf_hash_utf16_core_v53(const uint16_t* w, int32_t len) {
    uint32_t h = 0u;
    int32_t i = 0;
    for (; i + 3 < len; i += 4) {
        h = (((h >> 26) & 0x1Fu) | (h << 5)) ^ static_cast<uint32_t>(w[i]);
        h = (((h >> 26) & 0x1Fu) | (h << 5)) ^ static_cast<uint32_t>(w[i + 1]);
        h = (((h >> 26) & 0x1Fu) | (h << 5)) ^ static_cast<uint32_t>(w[i + 2]);
        h = (((h >> 26) & 0x1Fu) | (h << 5)) ^ static_cast<uint32_t>(w[i + 3]);
    }
    for (; i < len; ++i) {
        h = (((h >> 26) & 0x1Fu) | (h << 5)) ^ static_cast<uint32_t>(w[i]);
    }
    return h;
}

static uint32_t __cdecl hook_fast_hash_utf16(const uint16_t* w, int32_t len) {
    return (len > 0) ? perf_hash_utf16_core_v53(w, len) : 0u;
}

// Exact match to 0x00C4E6E0(a, b, count): note original compares b[i] vs a[i] (b[i] < a[i] -> -1, b[i] > a[i] -> +1)!
static inline int32_t perf_wmemcmp_core_v53(const uint16_t* a, const uint16_t* b, int32_t count) {
    if (count <= 0) return 0;
    if (b[0] != a[0]) return (b[0] < a[0]) ? -1 : 1;
    int32_t i = 1;
    for (; i + 1 < count; i += 2) {
        uint32_t va, vb;
        memcpy(&va, a + i, 4);
        memcpy(&vb, b + i, 4);
        if (va != vb) {
            if (b[i] != a[i]) return (b[i] < a[i]) ? -1 : 1;
            return (b[i + 1] < a[i + 1]) ? -1 : 1;
        }
    }
    if (i < count && b[i] != a[i]) return (b[i] < a[i]) ? -1 : 1;
    return 0;
}

static int32_t __cdecl hook_fast_wmemcmp(const uint16_t* a, const uint16_t* b, int32_t count) {
    return perf_wmemcmp_core_v53(a, b, count);
}

static void __cdecl hook_fast_wmemmove(uint16_t* dst, const uint16_t* src, int32_t count) {
    if (count > 0 && dst != src) {
        memmove(dst, src, static_cast<size_t>(count) * 2u);
    }
}

// --- 3d.3 SEH-Free Devirtualized PERSON::is_foreign_for_nation/team/club (0x00A25680 / 0x00A258E0 / 0x00A25970) ---
using PersonIsForeignNatFn = uint8_t (__thiscall*)(void* person, void* target_nat, uint32_t flag1, uint32_t flag2);
static PersonIsForeignNatFn g_orig_person_is_foreign_nat = nullptr;

template <typename OrigNatFn>
static inline uint8_t perf_person_is_foreign_for_nation_core_v53(
    const uint8_t* person, const uint8_t* target_nat, uint8_t flag1, uint8_t flag2,
    OrigNatFn orig_fallback)
{
    if (!target_nat) return 0u;
    const uintptr_t pvt = *reinterpret_cast<const uintptr_t*>(person);
    const uint8_t* p = nullptr;
    const uint8_t* pnat = nullptr;
    const bool is_fast_person = (pvt == VA_VT_ACTUAL_PLAYER_PERSON ||
                                 pvt == VA_VT_ACTUAL_PLAYER_AND_NP_PERS ||
                                 pvt == VA_VT_ACTUAL_NON_PLAYER_PERSON);
    if (__builtin_expect(is_fast_person, 1)) {
        const int32_t vtordisp = *reinterpret_cast<const int32_t*>(person - 4);
        p = person - vtordisp + 0x100;
        pnat = *reinterpret_cast<const uint8_t* const*>(p - 0xAC);
    } else {
        void** vt = reinterpret_cast<void**>(pvt);
        using GetNatFn = const uint8_t* (__thiscall*)(const void*);
        pnat = reinterpret_cast<GetNatFn>(vt[0xB0 / 4])(person);
    }

    // Primary nationality check (instant exit for domestic / EU / CTA!)
    if (flag1) {
        if (perf_nation_is_foreign_core_v52(target_nat, pnat, 1u) == 0u) return 0u;
    } else {
        if (target_nat == pnat) return 0u;
    }

    // Secondary nationalities check (0 for ~90% of players)
    using GetOtherAtFn = const uint8_t* (__thiscall*)(const void*, int32_t);
    if (__builtin_expect(is_fast_person, 1)) {
        const uint8_t* other_arr = *reinterpret_cast<const uint8_t* const*>(p - 0x34);
        if (other_arr) {
            const int32_t cnt = static_cast<int32_t>(*reinterpret_cast<const int8_t*>(other_arr + 8));
            if (cnt > 0) {
                void** arr_vt = *reinterpret_cast<void** const*>(other_arr);
                auto at_fn = reinterpret_cast<GetOtherAtFn>(arr_vt[0x1C / 4]);
                for (int32_t i = 0; i < cnt; ++i) {
                    const uint8_t* entry = at_fn(other_arr, i);
                    if (!entry) continue;
                    const uint8_t rel_t = entry[5];
                    if (rel_t == 7u || rel_t == 8u || rel_t == 9u) {
                        const uint8_t* onat = *reinterpret_cast<const uint8_t* const*>(entry);
                        if (flag1) {
                            if (perf_nation_is_foreign_core_v52(target_nat, onat, 1u) == 0u) return 0u;
                        } else {
                            if (target_nat == onat) return 0u;
                        }
                    }
                }
            }
        }
    } else {
        void** vt = reinterpret_cast<void**>(pvt);
        using GetCntFn = int8_t (__thiscall*)(const void*);
        const int32_t cnt = static_cast<int32_t>(reinterpret_cast<GetCntFn>(vt[0x10C / 4])(person));
        if (cnt > 0) {
            auto get_other = reinterpret_cast<GetOtherAtFn>(vt[0x108 / 4]);
            for (int32_t i = 0; i < cnt; ++i) {
                const uint8_t* entry = get_other(person, i);
                if (!entry) continue;
                const uint8_t rel_t = entry[5];
                if (rel_t == 7u || rel_t == 8u || rel_t == 9u) {
                    const uint8_t* onat = *reinterpret_cast<const uint8_t* const*>(entry);
                    if (flag1) {
                        if (perf_nation_is_foreign_core_v52(target_nat, onat, 1u) == 0u) return 0u;
                    } else {
                        if (target_nat == onat) return 0u;
                    }
                }
            }
        }
    }

    if (!flag2) return 1u;
    const int32_t tuid = perf_get_uid_fast_v51(target_nat);
    if (__builtin_expect(tuid != 0x314 && tuid != 0x317 && tuid != 0x2F6, 1)) {
        return 1u;
    }
    return orig_fallback(const_cast<uint8_t*>(person), const_cast<uint8_t*>(target_nat), flag1, flag2);
}

static uint8_t __fastcall hook_fast_person_is_foreign_nat(void* person, void* /*edx*/,
                                                          void* target_nat, uint32_t flag1, uint32_t flag2) {
    ++g_stat_fast_pforeign_hits;
    return perf_person_is_foreign_for_nation_core_v53(
        reinterpret_cast<const uint8_t*>(person), reinterpret_cast<const uint8_t*>(target_nat),
        static_cast<uint8_t>(flag1 & 0xFFu), static_cast<uint8_t>(flag2 & 0xFFu),
        [](void* ps, void* tn, uint8_t f1, uint8_t f2) -> uint8_t {
            return g_orig_person_is_foreign_nat ? g_orig_person_is_foreign_nat(ps, tn, f1, f2) : 1u;
        });
}

template <typename GetTeamNatFn, typename GetTeamNat2Fn, typename OrigNatFn>
static inline uint8_t perf_person_is_foreign_for_team_core_v53(
    const uint8_t* person, const uint8_t* team, uint8_t flag1, uint8_t flag2,
    GetTeamNatFn get_nat1, GetTeamNat2Fn get_nat2, OrigNatFn orig_nat_fb)
{
    if (!team) return 0u;
    const uint8_t* nat1 = reinterpret_cast<const uint8_t*>(get_nat1(const_cast<uint8_t*>(team)));
    const uint8_t* club = *reinterpret_cast<const uint8_t* const*>(team + 0x38);
    const int32_t cuid  = club ? perf_get_uid_fast_v51(club) : 0;
    if (cuid != 0x210B9 && cuid != 0x55DBCD && nat1 != nullptr) {
        if (perf_person_is_foreign_for_nation_core_v53(person, nat1, flag1, flag2, orig_nat_fb) == 0u) {
            return 0u;
        }
    }
    const uint8_t* nat2 = reinterpret_cast<const uint8_t*>(get_nat2(const_cast<uint8_t*>(team)));
    if (nat2 && nat2 != nat1) {
        if (perf_person_is_foreign_for_nation_core_v53(person, nat2, flag1, flag2, orig_nat_fb) == 0u) {
            return 0u;
        }
    }
    return 1u;
}

static uint8_t __fastcall hook_fast_person_is_foreign_team(void* person, void* /*edx*/,
                                                           void* team, uint32_t flag1, uint32_t flag2) {
    ++g_stat_fast_pforeign_hits;
    using TeamNat2Fn = void* (__thiscall*)(void*);
    return perf_person_is_foreign_for_team_core_v53(
        reinterpret_cast<const uint8_t*>(person), reinterpret_cast<const uint8_t*>(team),
        static_cast<uint8_t>(flag1 & 0xFFu), static_cast<uint8_t>(flag2 & 0xFFu),
        [](void* tm) -> void* { return hook_team_get_nation(tm); },
        [](void* tm) -> void* { return reinterpret_cast<TeamNat2Fn>(0x00A18D10u)(tm); },
        [](void* ps, void* tn, uint8_t f1, uint8_t f2) -> uint8_t {
            return g_orig_person_is_foreign_nat ? g_orig_person_is_foreign_nat(ps, tn, f1, f2) : 1u;
        });
}

static uint8_t __fastcall hook_fast_person_is_foreign_club(void* person, void* /*edx*/,
                                                           void* club, uint32_t flag1, uint32_t flag2) {
    if (!club) return 0u;
    const uint8_t* c = reinterpret_cast<const uint8_t*>(club);
    const int8_t cnt = *reinterpret_cast<const int8_t*>(c + 0x6C);
    if (cnt == 0) return 0u;
    void* team0 = (cnt > 0) ? perf_club_get_team_at_core_v51(c, 0u, 0x0049A540u) : nullptr;
    return hook_fast_person_is_foreign_team(person, nullptr, team0, flag1, flag2);
}

// --- 3d.4 Single-Pass SSE2 Devirtualized CLUB::wants_player_by_rep (0x00A2B8C0, LIVE HOT #5=4% + Loop #2 #1=9%) ---
using ClubWantsPlayerFn = uint8_t (__thiscall*)(void* club, void* player);
static ClubWantsPlayerFn g_orig_club_wants_player = nullptr;

// Exact match to PERSON::get_age (0x00A52440)
static inline int8_t perf_person_get_age_fast_v53(const uint8_t* p, const uint8_t* cur_date) {
    const int16_t dob_day = *reinterpret_cast<const int16_t*>(p - 0xB8);
    const int16_t cur_day = *reinterpret_cast<const int16_t*>(cur_date + 4);
    const int16_t cur_yr  = *reinterpret_cast<const int16_t*>(cur_date + 6);
    const int16_t dob_yr  = *reinterpret_cast<const int16_t*>(p - 0xB6);
    int32_t age = static_cast<int32_t>(cur_yr) - static_cast<int32_t>(dob_yr);
    if (dob_day > cur_day) --age;
    return static_cast<int8_t>(age);
}

template <typename GetTeamNatFn, typename IsListedFn, typename FallbackFn>
static inline uint8_t perf_club_wants_player_core_v53(
    const uint8_t* club, const uint8_t* player, const uint8_t* cur_date, uintptr_t fast_tiny_at_va,
    GetTeamNatFn get_team_nat, IsListedFn is_listed_fn, FallbackFn orig_fb)
{
    const uint32_t pl_vt = *reinterpret_cast<const uint32_t*>(player);
    if (__builtin_expect(pl_vt != VA_VT_ACTUAL_PLAYER && pl_vt != VA_VT_ACTUAL_PLAYER_AND_NONPLAY, 0)) {
        return orig_fb(const_cast<uint8_t*>(club), const_cast<uint8_t*>(player));
    }
    const int32_t* vb = *reinterpret_cast<const int32_t* const*>(player + 4);
    const uint8_t* person = player + 4 + vb[1];
    const uintptr_t pvt = *reinterpret_cast<const uintptr_t*>(person);
    if (__builtin_expect(pvt != VA_VT_ACTUAL_PLAYER_PERSON && pvt != VA_VT_ACTUAL_PLAYER_AND_NP_PERS, 0)) {
        return orig_fb(const_cast<uint8_t*>(club), const_cast<uint8_t*>(player));
    }
    const int32_t vtordisp = *reinterpret_cast<const int32_t*>(person - 4);
    const uint8_t* p = person - vtordisp + 0x100;
    const uint8_t* club_nat = *reinterpret_cast<const uint8_t* const*>(club + 0xDC);
    const uint8_t* pnat     = *reinterpret_cast<const uint8_t* const*>(p - 0xAC);

    const uint8_t* owner_team = *reinterpret_cast<const uint8_t* const*>(p - 0x8C);
    const void* owner_club = (owner_team && owner_team[0x40] == 0u) ? *reinterpret_cast<void* const*>(owner_team + 0x38) : nullptr;
    const uint8_t* team0 = reinterpret_cast<const uint8_t*>(perf_club_get_team_at_core_v51(club, 0u, fast_tiny_at_va));
    const int16_t team0_rep = team0 ? *reinterpret_cast<const int16_t*>(team0 + 0x6C) : 0x5DC;

    // Branch A: Domestic / EU / CTA player
    if (club_nat && pnat && perf_nation_is_foreign_core_v52(club_nat, pnat, 1u) == 0u) {
        int16_t rep = team0_rep;
        const uint8_t* tm0_type = reinterpret_cast<const uint8_t*>(perf_club_get_team_by_type_core_v51(club, 0u, fast_tiny_at_va));
        if (tm0_type) {
            const uint8_t* comp = *reinterpret_cast<const uint8_t* const*>(tm0_type + 0x58);
            if (!comp) comp = *reinterpret_cast<const uint8_t* const*>(tm0_type + 0x54);
            if (comp) {
                const int32_t comp_rep = static_cast<int32_t>(*reinterpret_cast<const int16_t*>(comp + 0x70));
                const int32_t rep32    = static_cast<int32_t>(rep);
                if (comp_rep > (rep32 / 500)) {
                    rep = static_cast<int16_t>(rep32 + ((comp_rep * 500 - rep32) / 2));
                }
            }
        }
        if (rep < 0x5DC) rep = 0x5DC;
        if (!owner_club) {
            rep = static_cast<int16_t>(rep + 0xBB8);
        } else if (is_listed_fn(const_cast<uint8_t*>(player))) {
            rep = static_cast<int16_t>(rep + 0x5DC);
        }
        const int8_t age = perf_person_get_age_fast_v53(p, cur_date);
        const double factor = (age > 0x17 && age < 0x1E) ? 1.5 : 1.35;
        const int16_t rep_world = *reinterpret_cast<const int16_t*>(player + 0x10);
        return (static_cast<double>(rep) * factor >= static_cast<double>(rep_world)) ? 1u : 0u;
    }

    // Branch B: Foreign player (or missing club_nat / pnat)
    double scale = 0.9;
    if (club_nat && pnat) {
        const int16_t club_std = static_cast<int16_t>(static_cast<int8_t>(club_nat[0xE7]));
        const uint8_t* src_nat = nullptr;
        if (owner_team) {
            src_nat = reinterpret_cast<const uint8_t*>(get_team_nat(const_cast<uint8_t*>(owner_team)));
        }
        if (!src_nat) src_nat = pnat;
        int16_t src_std = static_cast<int16_t>(static_cast<int8_t>(src_nat[0xE7]));
        if (src_std == 0) src_std = 10;
        double ratio = static_cast<double>(club_std) / static_cast<double>(src_std);
        if (ratio < 0.75) ratio = 0.75;
        else if (ratio > 1.0) ratio = 1.0;
        scale = ratio;
    }
    int16_t ebp = static_cast<int16_t>(static_cast<int32_t>(static_cast<double>(team0_rep) * scale));
    if (club[0xEA] != 1u) {
        ebp = static_cast<int16_t>(static_cast<int32_t>(static_cast<double>(ebp) * 0.65));
    }
    if (club_nat && club_nat[0xE4] != 1u) {
        ebp = static_cast<int16_t>(static_cast<int32_t>(static_cast<double>(ebp) * 0.5));
    }
    if (!owner_club) {
        ebp = static_cast<int16_t>(ebp + 0xBB8);
    } else if (is_listed_fn(const_cast<uint8_t*>(player))) {
        ebp = static_cast<int16_t>(ebp + 0x5DC);
    }
    if (ebp < 0xABE)  return 0u;
    if (ebp > 0x1770) return 1u;

    const int8_t age = perf_person_get_age_fast_v53(p, cur_date);
    const int32_t rep_sum = static_cast<int32_t>(*reinterpret_cast<const int16_t*>(player + 0x10)) +
                            static_cast<int32_t>(*reinterpret_cast<const int16_t*>(player + 0x12));
    double rhs = static_cast<double>(static_cast<int32_t>(ebp) * 2);
    if (age > 0x17 && age < 0x1E)      rhs *= 1.25;
    else if (age >= 0x1E)              rhs *= 1.15;
    return (rhs >= static_cast<double>(rep_sum)) ? 1u : 0u;
}

static uint8_t __fastcall hook_fast_club_wants_player(void* club, void* /*edx*/, void* player) {
    ++g_stat_fast_cwants_hits;
    if (g_season_wanted.player == player && g_season_wanted.club == club && player) { // Module 50: answered a moment ago
        g_season_wanted.player = nullptr;
        return g_season_wanted.answer;
    }
    using PlayerIsListedFn = uint8_t (__thiscall*)(void*);
    uint8_t rc = perf_club_wants_player_core_v53(
        reinterpret_cast<const uint8_t*>(club),
        reinterpret_cast<const uint8_t*>(player),
        reinterpret_cast<const uint8_t*>(0x014EAB34u),
        0x0049A540u,
        [](void* tm) -> void* { return hook_team_get_nation(tm); },
        [](void* pl) -> bool { return reinterpret_cast<PlayerIsListedFn>(0x00A447F0u)(pl) != 0u; },
        [](void* c, void* pl) -> uint8_t { return g_orig_club_wants_player ? g_orig_club_wants_player(c, pl) : 0u; });
    rc = transfer_market_post_club_wants_player(club, player, rc);
    if (g_season_cfg.shortlist_filter == 2) g_season_asked = { club, player, rc };
    return rc;
}

// ============================================================================
// 3e. v54 Single-Pass SSE2 Devirtualized CLUB::wants_person_interest (0x00A2B4A0,
//     LIVE HOT #5=6% + Loop #2 #3=7%) & Hoisted Search-Club Filter inside Loop #2
// ============================================================================
using ClubWantsPersonFn = uint8_t (__thiscall*)(void* club, void* person_sub2);
static ClubWantsPersonFn g_orig_club_wants_person = nullptr;

// Hoisted search-club invariants (strictly computed once per Loop #2 invocation — zero cross-tick caching!)
struct HoistedClubInterestV54 {
    bool           valid;
    const uint8_t* club;
    const uint8_t* club_nat;
    const uint8_t* team0;
    const uint8_t* team0_nat1;
    const uint8_t* team0_nat2;
    int32_t        team0_cuid;
    int16_t        t0_rep;
    int16_t        dom_adj_rep;     // for CLUB::wants_player_by_rep Branch A
    int32_t        club_rep_div20;  // for CLUB::wants_person_interest
    int32_t        base_forgn_fa;   // thresh_forgn_fa - bonus_forgn_fa - club_rep_div20
    int32_t        base_other;      // thresh_other - bonus_other - club_rep_div20
};

template <typename GetTeamNatFn, typename GetTeamNat2Fn>
static inline HoistedClubInterestV54 perf_hoist_club_interest_v54(
    const uint8_t* club, uintptr_t fast_tiny_at_va,
    GetTeamNatFn get_nat1, GetTeamNat2Fn get_nat2)
{
    HoistedClubInterestV54 hc{};
    if (!club) return hc;
    if (*reinterpret_cast<const uintptr_t*>(club) != VA_VT_CLUB_ORG) return hc;
    const uint8_t* club_nat = *reinterpret_cast<const uint8_t* const*>(club + 0xDC);
    if (!club_nat) return hc;

    hc.club     = club;
    hc.club_nat = club_nat;
    const int8_t tcnt = *reinterpret_cast<const int8_t*>(club + 0x6C);
    const uint8_t* team0 = (tcnt > 0) ? reinterpret_cast<const uint8_t*>(perf_club_get_team_at_core_v51(club, 0u, fast_tiny_at_va)) : nullptr;
    hc.team0 = team0;
    const int16_t t0_rep = team0 ? *reinterpret_cast<const int16_t*>(team0 + 0x6C) : 0x5DC;
    hc.t0_rep = t0_rep;

    // Precompute CLUB::vt[0x94] / 20
    const int32_t rep_for_div20 = (tcnt == 0) ? 0 : (team0 ? static_cast<int32_t>(*reinterpret_cast<const int16_t*>(team0 + 0x6C)) : 0);
    hc.club_rep_div20 = rep_for_div20 / 20;

    // Precompute CLUB::wants_player_by_rep Branch A adjusted rep
    int16_t dom_rep = t0_rep;
    const uint8_t* tm0_type = reinterpret_cast<const uint8_t*>(perf_club_get_team_by_type_core_v51(club, 0u, fast_tiny_at_va));
    if (tm0_type) {
        const uint8_t* comp = *reinterpret_cast<const uint8_t* const*>(tm0_type + 0x58);
        if (!comp) comp = *reinterpret_cast<const uint8_t* const*>(tm0_type + 0x54);
        if (comp) {
            const int32_t comp_rep = static_cast<int32_t>(*reinterpret_cast<const int16_t*>(comp + 0x70));
            const int32_t rep32    = static_cast<int32_t>(dom_rep);
            if (comp_rep > (rep32 / 500)) {
                dom_rep = static_cast<int16_t>(rep32 + ((comp_rep * 500 - rep32) / 2));
            }
        }
    }
    if (dom_rep < 0x5DC) dom_rep = 0x5DC;
    hc.dom_adj_rep = dom_rep;

    // Precompute both trophy-loop sums over club + 0x10C (eliminates O(M) virtual loop per player!)
    int32_t sum_half = 0, sum_full = 0;
    const int32_t acnt = static_cast<int32_t>(*reinterpret_cast<const int8_t*>(club + 0x114));
    if (acnt > 0) {
        const uint8_t* arr_obj = club + 0x10C;
        void** arr_vt = *reinterpret_cast<void** const*>(arr_obj);
        void** adata  = *reinterpret_cast<void** const*>(club + 0x110);
        const bool adir = (adata != nullptr && arr_vt != nullptr &&
                           reinterpret_cast<uintptr_t>(arr_vt[0x28 / 4]) == fast_tiny_at_va);
        using TinyAtFn   = void*   (__thiscall*)(const void*, int32_t);
        using ElemValFn  = int16_t (__thiscall*)(void*);
        for (int32_t i = 0; i < acnt; ++i) {
            void* elem = adir ? adata[i] : reinterpret_cast<TinyAtFn>(arr_vt[0x28 / 4])(arr_obj, i);
            if (!elem) continue;
            void** evt = *reinterpret_cast<void** const*>(elem);
            const int32_t v = static_cast<int32_t>(reinterpret_cast<ElemValFn>(evt[1])(elem));
            sum_half += (v / 2); // exact match to (int32_t)(v * 0.5) truncation toward 0
            sum_full += v;
        }
    }
    int32_t bonus_ffa = (sum_half == 0) ? 0x64 : ((sum_half > 0x3E8) ? 0x3E8 : sum_half);
    int32_t bonus_oth = (sum_full == 0) ? 0xC8 : ((sum_full > 0x4E2) ? 0x4E2 : sum_full);
    int32_t thr_ffa   = static_cast<int32_t>(static_cast<double>(t0_rep) * 0.65);
    if (thr_ffa < 0x1482) thr_ffa = 0x1482;
    int32_t thr_oth   = static_cast<int32_t>(static_cast<double>(t0_rep) * 0.425);
    if (thr_oth < 0xCB2)  thr_oth = 0xCB2;

    hc.base_forgn_fa = thr_ffa - bonus_ffa - hc.club_rep_div20;
    hc.base_other    = thr_oth - bonus_oth - hc.club_rep_div20;

    if (team0) {
        hc.team0_nat1 = reinterpret_cast<const uint8_t*>(get_nat1(const_cast<uint8_t*>(team0)));
        hc.team0_nat2 = reinterpret_cast<const uint8_t*>(get_nat2(const_cast<uint8_t*>(team0)));
        const uint8_t* tclub = *reinterpret_cast<const uint8_t* const*>(team0 + 0x38);
        hc.team0_cuid = tclub ? perf_get_uid_fast_v51(tclub) : 0;
    }
    hc.valid = true;
    return hc;
}

template <typename OrigNatFn>
static inline uint8_t perf_person_is_foreign_hoisted_club_v54(
    const uint8_t* person, const HoistedClubInterestV54& hc, OrigNatFn orig_nat_fb)
{
    if (!hc.team0) return 0u;
    if (hc.team0_cuid != 0x210B9 && hc.team0_cuid != 0x55DBCD && hc.team0_nat1 != nullptr) {
        if (perf_person_is_foreign_for_nation_core_v53(person, hc.team0_nat1, 1u, 1u, orig_nat_fb) == 0u) return 0u;
    }
    if (hc.team0_nat2 && hc.team0_nat2 != hc.team0_nat1) {
        if (perf_person_is_foreign_for_nation_core_v53(person, hc.team0_nat2, 1u, 1u, orig_nat_fb) == 0u) return 0u;
    }
    return 1u;
}

template <typename Vt68Fn, typename OrigNatFn>
static inline uint8_t perf_club_wants_person_hoisted_core_v54(
    const HoistedClubInterestV54& hc, const uint8_t* person, const uint8_t* p, const uint8_t* player,
    uintptr_t fast_tiny_at_va, Vt68Fn get_vt68, OrigNatFn orig_nat_fb, uint8_t* out_is_foreign = nullptr,
    const uint8_t* non_player = nullptr)
{
    const uint8_t* owner_team = *reinterpret_cast<const uint8_t* const*>(p - 0x8C);
    bool has_club = false;
    if (owner_team && owner_team[0x40] == 0u) {
        const void* oc = *reinterpret_cast<void* const*>(owner_team + 0x38);
        if (oc) {
            has_club = true;
            if (oc == hc.club) {
                if (out_is_foreign) *out_is_foreign = 0u;
                return 1u;
            }
        }
    }
    const uint8_t is_foreign = perf_person_is_foreign_hoisted_club_v54(person, hc, orig_nat_fb);
    if (out_is_foreign) *out_is_foreign = is_foreign;

    int32_t threshold = (!has_club && is_foreign != 0u) ? hc.base_forgn_fa : hc.base_other;

    const int8_t caps = *reinterpret_cast<const int8_t*>(p - 0xA4);
    if (caps != 0) {
        int32_t cf = static_cast<int32_t>(caps);
        if (cf > 20) cf = 9;
        else if (cf > 5) cf = static_cast<int32_t>(static_cast<double>(cf - 5) * 0.25 + 5.0);
        const uint8_t* pnat = *reinterpret_cast<const uint8_t* const*>(p - 0xAC);
        int32_t nscore = 500;
        if (pnat) {
            const int32_t nrep = static_cast<int32_t>(*reinterpret_cast<const int16_t*>(pnat + 0xFC));
            nscore = (nrep * nrep) / 10000;
        }
        threshold -= (nscore / 20) * cf;
    }

    int32_t player_rep = 0;
    if (player) {
        if (is_foreign != 0u) {
            player_rep = static_cast<int32_t>(*reinterpret_cast<const int16_t*>(player + 0x12));
            if (player_rep < 0x3E8) return 0u;
        } else {
            player_rep = static_cast<int32_t>(*reinterpret_cast<const int16_t*>(player + 0x10));
            const uint8_t* ct = reinterpret_cast<const uint8_t*>(perf_find_club_contract_core(p, fast_tiny_at_va));
            const int8_t sq = ct ? *reinterpret_cast<const int8_t*>(ct + 0x24) : 0;
            if (caps != 0 || get_vt68(person) != 0u) {
                if (sq > 0) player_rep += static_cast<int32_t>(sq) * 10;
            } else {
                player_rep += static_cast<int32_t>(sq) * 10;
            }
        }
    } else if (non_player) {
        // v57B: exact match to 0x00A2B860..0x00A2B892 for pure ACTUAL_NON_PLAYER_PERSON staff!
        if (is_foreign != 0u) {
            player_rep = static_cast<int32_t>(*reinterpret_cast<const int16_t*>(non_player + 0x0C));
            if (player_rep < 0x3E8) return 0u;
        } else {
            player_rep = static_cast<int32_t>(*reinterpret_cast<const int16_t*>(non_player + 0x0A));
        }
    }
    return (static_cast<double>(player_rep) * 1.5 >= static_cast<double>(threshold)) ? 1u : 0u;
}

template <typename GetTeamNatFn, typename GetTeamNat2Fn, typename Vt68Fn, typename OrigNatFn, typename FallbackFn>
static inline uint8_t perf_club_wants_person_core_v54(
    const uint8_t* club, const uint8_t* person_sub2, uintptr_t fast_tiny_at_va,
    GetTeamNatFn get_nat1, GetTeamNat2Fn get_nat2, Vt68Fn get_vt68, OrigNatFn orig_nat_fb, FallbackFn orig_fb)
{
    if (!person_sub2) return 0u;
    const int32_t* vb = *reinterpret_cast<const int32_t* const*>(person_sub2 + 4);
    const uint8_t* person = person_sub2 + 4 + vb[1];
    const uintptr_t pvt = *reinterpret_cast<const uintptr_t*>(person);
    const bool is_pl = (pvt == VA_VT_ACTUAL_PLAYER_PERSON || pvt == VA_VT_ACTUAL_PLAYER_AND_NP_PERS);
    const bool is_np = (pvt == VA_VT_ACTUAL_NON_PLAYER_PERSON);
    if (__builtin_expect(!is_pl && !is_np, 0)) {
        return orig_fb(const_cast<uint8_t*>(club), const_cast<uint8_t*>(person_sub2));
    }
    const HoistedClubInterestV54 hc = perf_hoist_club_interest_v54(club, fast_tiny_at_va, get_nat1, get_nat2);
    if (__builtin_expect(!hc.valid, 0)) {
        return orig_fb(const_cast<uint8_t*>(club), const_cast<uint8_t*>(person_sub2));
    }
    const int32_t vtordisp = *reinterpret_cast<const int32_t*>(person - 4);
    const uint8_t* p = person - vtordisp + 0x100;
    if (is_pl) {
        const uint8_t* player = (pvt == VA_VT_ACTUAL_PLAYER_PERSON) ? (p - 0x1CC) : (p - 0x214);
        return perf_club_wants_person_hoisted_core_v54(hc, person, p, player, fast_tiny_at_va, get_vt68, orig_nat_fb);
    }
    const uint8_t* np = p - 0x144;
    if (__builtin_expect(*reinterpret_cast<const uintptr_t*>(np) != VA_VT_ACTUAL_NON_PLAYER, 0)) {
        return orig_fb(const_cast<uint8_t*>(club), const_cast<uint8_t*>(person_sub2));
    }
    return perf_club_wants_person_hoisted_core_v54(hc, person, p, nullptr, fast_tiny_at_va, get_vt68, orig_nat_fb, nullptr, np);
}

static uint8_t __fastcall hook_fast_club_wants_person(void* club, void* /*edx*/, void* person_sub2) {
    ++g_stat_fast_cperson_hits;
    using TeamNat2Fn = void*   (__thiscall*)(void*);
    using PersVt68Fn = uint8_t (__thiscall*)(const void*);
    return perf_club_wants_person_core_v54(
        reinterpret_cast<const uint8_t*>(club), reinterpret_cast<const uint8_t*>(person_sub2), 0x0049A540u,
        [](void* tm) -> void* { return hook_team_get_nation(tm); },
        [](void* tm) -> void* { return reinterpret_cast<TeamNat2Fn>(0x00A18D10u)(tm); },
        [](const uint8_t* ps) -> uint8_t {
            void** vt = *reinterpret_cast<void** const*>(ps);
            return reinterpret_cast<PersVt68Fn>(vt[0x68 / 4])(ps);
        },
        [](void* ps, void* tn, uint8_t f1, uint8_t f2) -> uint8_t {
            return g_orig_person_is_foreign_nat ? g_orig_person_is_foreign_nat(ps, tn, f1, f2) : 1u;
        },
        [](void* c, void* ps2) -> uint8_t {
            return g_orig_club_wants_person ? g_orig_club_wants_person(c, ps2) : 0u;
        });
}

// Fast hoisted CLUB::wants_player_by_rep using precomputed HoistedClubInterestV54
template <typename GetTeamNatFn, typename IsListedFn>
static inline uint8_t perf_club_wants_player_hoisted_v54(
    const HoistedClubInterestV54& hc, const uint8_t* p, const uint8_t* player, const uint8_t* cur_date,
    GetTeamNatFn get_team_nat, IsListedFn is_listed_fn)
{
    const uint8_t* pnat       = *reinterpret_cast<const uint8_t* const*>(p - 0xAC);
    const uint8_t* owner_team = *reinterpret_cast<const uint8_t* const*>(p - 0x8C);
    const void* owner_club    = (owner_team && owner_team[0x40] == 0u) ? *reinterpret_cast<void* const*>(owner_team + 0x38) : nullptr;

    if (pnat && perf_nation_is_foreign_core_v52(hc.club_nat, pnat, 1u) == 0u) {
        int16_t rep = hc.dom_adj_rep;
        if (!owner_club) {
            rep = static_cast<int16_t>(rep + 0xBB8);
        } else if (is_listed_fn(const_cast<uint8_t*>(player))) {
            rep = static_cast<int16_t>(rep + 0x5DC);
        }
        const int8_t age = perf_person_get_age_fast_v53(p, cur_date);
        const double factor = (age > 0x17 && age < 0x1E) ? 1.5 : 1.35;
        const int16_t rep_world = *reinterpret_cast<const int16_t*>(player + 0x10);
        return (static_cast<double>(rep) * factor >= static_cast<double>(rep_world)) ? 1u : 0u;
    }

    double scale = 0.9;
    if (pnat) {
        const int16_t club_std = static_cast<int16_t>(static_cast<int8_t>(hc.club_nat[0xE7]));
        const uint8_t* src_nat = owner_team ? reinterpret_cast<const uint8_t*>(get_team_nat(const_cast<uint8_t*>(owner_team))) : nullptr;
        if (!src_nat) src_nat = pnat;
        int16_t src_std = static_cast<int16_t>(static_cast<int8_t>(src_nat[0xE7]));
        if (src_std == 0) src_std = 10;
        double ratio = static_cast<double>(club_std) / static_cast<double>(src_std);
        if (ratio < 0.75) ratio = 0.75;
        else if (ratio > 1.0) ratio = 1.0;
        scale = ratio;
    }
    int16_t ebp = static_cast<int16_t>(static_cast<int32_t>(static_cast<double>(hc.t0_rep) * scale));
    if (hc.club[0xEA] != 1u)       ebp = static_cast<int16_t>(static_cast<int32_t>(static_cast<double>(ebp) * 0.65));
    if (hc.club_nat[0xE4] != 1u)   ebp = static_cast<int16_t>(static_cast<int32_t>(static_cast<double>(ebp) * 0.5));
    if (!owner_club) {
        ebp = static_cast<int16_t>(ebp + 0xBB8);
    } else if (is_listed_fn(const_cast<uint8_t*>(player))) {
        ebp = static_cast<int16_t>(ebp + 0x5DC);
    }
    if (ebp < 0xABE)  return 0u;
    if (ebp > 0x1770) return 1u;

    const int8_t age = perf_person_get_age_fast_v53(p, cur_date);
    const int32_t rep_sum = static_cast<int32_t>(*reinterpret_cast<const int16_t*>(player + 0x10)) +
                            static_cast<int32_t>(*reinterpret_cast<const int16_t*>(player + 0x12));
    double rhs = static_cast<double>(static_cast<int32_t>(ebp) * 2);
    if (age > 0x17 && age < 0x1E) rhs *= 1.25;
    else if (age >= 0x1E)         rhs *= 1.15;
    return (rhs >= static_cast<double>(rep_sum)) ? 1u : 0u;
}

// Module 50: same answer as perf_club_wants_player_hoisted_v54. Whether he is transfer-listed means a walk over his
// contracts and can only turn a "no" into a "yes", so it is looked up only when the answer depends on it.
template <typename GetTeamNatFn, typename IsListedFn>
static inline uint8_t perf_club_wants_player_lazy_v60(
    const HoistedClubInterestV54& hc, const uint8_t* p, const uint8_t* player, const uint8_t* cur_date,
    GetTeamNatFn get_team_nat, IsListedFn is_listed_fn)
{
    const uint8_t* pnat       = *reinterpret_cast<const uint8_t* const*>(p - 0xAC);
    const uint8_t* owner_team = *reinterpret_cast<const uint8_t* const*>(p - 0x8C);
    const void* owner_club    = (owner_team && owner_team[0x40] == 0u) ? *reinterpret_cast<void* const*>(owner_team + 0x38) : nullptr;
    const int8_t age          = perf_person_get_age_fast_v53(p, cur_date);
    const int16_t rep_home    = *reinterpret_cast<const int16_t*>(player + 0x10);

    if (pnat && perf_nation_is_foreign_core_v52(hc.club_nat, pnat, 1u) == 0u) {
        const double factor = (age > 0x17 && age < 0x1E) ? 1.5 : 1.35;
        const auto wanted = [&](int bonus) {
            return static_cast<double>(static_cast<int16_t>(hc.dom_adj_rep + bonus)) * factor >= static_cast<double>(rep_home);
        };
        if (!owner_club) return wanted(0xBB8) ? 1u : 0u;
        if (wanted(0)) return 1u;
        return wanted(0x5DC) && is_listed_fn(const_cast<uint8_t*>(player)) ? 1u : 0u;
    }

    double scale = 0.9;
    if (pnat) {
        const int16_t club_std = static_cast<int16_t>(static_cast<int8_t>(hc.club_nat[0xE7]));
        const uint8_t* src_nat = owner_team ? reinterpret_cast<const uint8_t*>(get_team_nat(const_cast<uint8_t*>(owner_team))) : nullptr;
        if (!src_nat) src_nat = pnat;
        int16_t src_std = static_cast<int16_t>(static_cast<int8_t>(src_nat[0xE7]));
        if (src_std == 0) src_std = 10;
        scale = static_cast<double>(club_std) / static_cast<double>(src_std);
        if (scale < 0.75) scale = 0.75;
        else if (scale > 1.0) scale = 1.0;
    }
    int16_t rep = static_cast<int16_t>(static_cast<int32_t>(static_cast<double>(hc.t0_rep) * scale));
    if (hc.club[0xEA] != 1u)     rep = static_cast<int16_t>(static_cast<int32_t>(static_cast<double>(rep) * 0.65));
    if (hc.club_nat[0xE4] != 1u) rep = static_cast<int16_t>(static_cast<int32_t>(static_cast<double>(rep) * 0.5));
    const int32_t rep_sum = static_cast<int32_t>(rep_home) + static_cast<int32_t>(*reinterpret_cast<const int16_t*>(player + 0x12));
    const auto wanted = [&](int bonus) {
        const int16_t r = static_cast<int16_t>(rep + bonus);
        if (r < 0xABE)  return false;
        if (r > 0x1770) return true;
        double rhs = static_cast<double>(static_cast<int32_t>(r) * 2);
        if (age > 0x17 && age < 0x1E) rhs *= 1.25;
        else if (age >= 0x1E)         rhs *= 1.15;
        return rhs >= static_cast<double>(rep_sum);
    };
    if (!owner_club) return wanted(0xBB8) ? 1u : 0u;
    if (wanted(0)) return 1u;
    return wanted(0x5DC) && is_listed_fn(const_cast<uint8_t*>(player)) ? 1u : 0u;
}

template <typename GetTeamNatFn, typename IsListedFn>
static inline uint8_t perf_club_wants_player_by_switch_v60(
    const HoistedClubInterestV54& hc, const uint8_t* p, const uint8_t* player, const uint8_t* cur_date,
    GetTeamNatFn get_team_nat, IsListedFn is_listed_fn)
{
    if (g_season_cfg.shortlist_filter == 1) return perf_club_wants_player_lazy_v60(hc, p, player, cur_date, get_team_nat, is_listed_fn);
    const uint8_t full = perf_club_wants_player_hoisted_v54(hc, p, player, cur_date, get_team_nat, is_listed_fn);
    if (g_season_cfg.shortlist_filter == 2 &&
        !season_compare(g_season_cmp_listed, full == perf_club_wants_player_lazy_v60(hc, p, player, cur_date, get_team_nat, is_listed_fn))) {
        log_newgame_diag("SEASON_COMPARE shortlist_listed: player=%p club=%p full=%u", player, hc.club, static_cast<unsigned>(full));
    }
    return full;
}

// Module 50: the loops over candidates wait for memory most of the time. Ask for the records of the next ones early.
static constexpr int32_t PERF_AHEAD_V60 = 12;
static inline void perf_fetch_ahead_v60(const uint32_t* masks, uint32_t pos_q, const int32_t* rids, int32_t off, int32_t left,
                                        void* const* people, int32_t people_cnt, int32_t* fetched) {
    if (*fetched <= off) *fetched = off + 1;
    const int32_t end = off + (left < PERF_AHEAD_V60 ? left : PERF_AHEAD_V60);
    for (int32_t i = *fetched; i < end; ++i) {
        if ((masks[i] & pos_q) == 0u) continue;
        const int32_t rid = rids[i - off];
        if (rid < 0 || rid >= people_cnt) continue;
        const char* person = reinterpret_cast<const char*>(people[rid]); // a wrong address does not fault here
        _mm_prefetch(person - 0xC0, _MM_HINT_T0); // PLAYER: table, reputations, ability
        _mm_prefetch(person, _MM_HINT_T0);
        _mm_prefetch(person + 0x48, _MM_HINT_T0); // PERSON: birthday, nation, team, date of joining
        _mm_prefetch(person + 0x78, _MM_HINT_T0);
    }
    if (end > *fetched) *fetched = end;
}

// v54 Hoisted Loop #2: runs search_club invariants ONCE outside the loop, filtering ~98% of candidates in C++!
template <typename TeamGetNatFn, typename TeamGetNat2Fn, typename PersonGetAgeFn, typename PersonGetRepFn,
          typename PlaysPosFn, typename IsListedFn, typename Vt68Fn, typename OrigNatFn>
static inline void* perf_ai_loop2_find_next_core_v54(
    uint8_t* frame, const uint8_t* cur_date, uintptr_t fast_step_at_va, uintptr_t fast_tiny_at_va,
    TeamGetNatFn get_team_nat, TeamGetNat2Fn get_team_nat2, PersonGetAgeFn get_age, PersonGetRepFn get_rep,
    PlaysPosFn fallback_plays_pos, IsListedFn is_listed_fn, Vt68Fn get_vt68, OrigNatFn orig_nat_fb,
    uint64_t* stat_skips, uint64_t* stat_club_skips, void** out_verified_cct = nullptr)
{
    if (out_verified_cct) *out_verified_cct = nullptr;
    int32_t* cur_ptr        = *reinterpret_cast<int32_t**>(frame + 0x30);
    int32_t  remaining      = *reinterpret_cast<int32_t*>(frame + 0x38);
    const uint8_t* db       = *reinterpret_cast<const uint8_t* const*>(frame + 0x40);
    const uint32_t pos_mask = *reinterpret_cast<const uint32_t*>(frame + 0x34);
    const uint8_t* search_tm= *reinterpret_cast<const uint8_t* const*>(frame + 0x94);
    const uint8_t* sclub    = *reinterpret_cast<const uint8_t* const*>(frame + 0x18);
    const uint8_t  no_forgn = *reinterpret_cast<const uint8_t*>(frame + 0xA8);

    StepArray* arr = *reinterpret_cast<StepArray* const*>(db + 4);
    const int32_t arr_cnt = arr->count;
    void** const arr_data = arr->data;
    const bool arr_direct = (arr_data != nullptr && arr->vtable != nullptr &&
                             reinterpret_cast<uintptr_t>(arr->vtable[10]) == fast_step_at_va);

    const AiSearchTeamCacheV52 sc = perf_hoist_search_team_v52(search_tm, get_team_nat);
    if (__builtin_expect(!sc.valid, 0)) {
        if (remaining > 0) {
            if (stat_skips) *stat_skips += static_cast<uint64_t>(remaining);
            cur_ptr  += remaining;
            remaining = 0;
        }
        *reinterpret_cast<int32_t**>(frame + 0x30) = cur_ptr;
        *reinterpret_cast<int32_t*>(frame + 0x38)  = remaining;
        return nullptr;
    }

    const HoistedClubInterestV54 hc = perf_hoist_club_interest_v54(sclub, fast_tiny_at_va, get_team_nat, get_team_nat2);

    uint32_t local_skips = 0u, local_cskips = 0u;
    using VoidNoArgFn = void*   (__thiscall*)(const void*);
    using ByteNoArgFn = uint8_t (__thiscall*)(const void*);

    for (; remaining > 0; --remaining, ++cur_ptr) {
        const int32_t idx = *cur_ptr;
        if (idx >= arr_cnt) { ++local_skips; continue; }
        const uint8_t* person = nullptr;
        if (__builtin_expect(arr_direct, 1)) {
            if (idx < 0) { ++local_skips; continue; }
            person = reinterpret_cast<const uint8_t*>(arr_data[idx]);
        } else {
            person = reinterpret_cast<const uint8_t*>(reinterpret_cast<AtElemFn>(arr->vtable[10])(arr, idx));
        }
        if (!person) { ++local_skips; continue; }

        const uintptr_t pvt = *reinterpret_cast<const uintptr_t*>(person);
        if (__builtin_expect(pvt == VA_VT_ACTUAL_PLAYER_PERSON || pvt == VA_VT_ACTUAL_PLAYER_AND_NP_PERS, 1)) {
            const int32_t vtordisp = *reinterpret_cast<const int32_t*>(person - 4);
            const uint8_t* p       = person - vtordisp + 0x100;
            if (((p[-0x88] | p[-0x98]) & 0xFEu) != 0u) { ++local_skips; continue; }
            const uint8_t* owner_team = *reinterpret_cast<const uint8_t* const*>(p - 0x8C);
            if (!owner_team || owner_team[0x40] != 0u) { ++local_skips; continue; }
            const uint8_t* club = *reinterpret_cast<const uint8_t* const*>(owner_team + 0x38);
            if (!club) { ++local_skips; continue; }
            const uint8_t* player = (pvt == VA_VT_ACTUAL_PLAYER_PERSON) ? (p - 0x1CC) : (p - 0x214);
            const uint8_t* pdata = *reinterpret_cast<const uint8_t* const*>(player + 0xAC);
            if (__builtin_expect(pdata != nullptr, 1)) {
                if (!perf_player_plays_position_core_v51(reinterpret_cast<const int8_t*>(pdata + 0x1C), pos_mask, 15)) {
                    ++local_skips; continue;
                }
            } else {
                if (!fallback_plays_pos(const_cast<uint8_t*>(player), pos_mask, 15)) { ++local_skips; continue; }
            }
            const uint8_t* pnat = *reinterpret_cast<const uint8_t* const*>(p - 0xAC);
            if (!perf_can_sign_hoisted_flag1_v52(person, pnat, sc, get_age, get_rep)) { ++local_skips; continue; }
            void* team0 = perf_club_get_team_at_core_v51(club, 0u, fast_tiny_at_va);
            if (!team0) { ++local_skips; continue; }

            // v54 hoisted search_club pre-filter (exact match to 0x004172CE..0x0041734B, zero bridge exits on rejects!)
            const uint8_t* verified_cct = nullptr;
            if (__builtin_expect(hc.valid, 1)) {
                if (perf_club_wants_player_hoisted_v54(hc, p, player, cur_date, get_team_nat, is_listed_fn) == 0u) {
                    ++local_cskips; continue;
                }
                uint8_t is_forgn = 0u;
                if (perf_club_wants_person_hoisted_core_v54(hc, person, p, player, fast_tiny_at_va, get_vt68, orig_nat_fb, &is_forgn) == 0u) {
                    ++local_cskips; continue;
                }
                if (no_forgn != 0u && is_forgn != 0u) {
                    ++local_cskips; continue;
                }
                const uint8_t* cct = reinterpret_cast<const uint8_t*>(perf_find_club_contract_core(p, fast_tiny_at_va));
                if (!cct || *reinterpret_cast<const void* const*>(cct + 8) == hc.club) {
                    ++local_cskips; continue;
                }
                verified_cct = cct;
            }

            if (out_verified_cct) *out_verified_cct = const_cast<uint8_t*>(verified_cct);
            *reinterpret_cast<const uint8_t**>(frame + 0x1C) = person;
            *reinterpret_cast<const uint8_t**>(frame + 0x58) = club;
            *reinterpret_cast<void**>(frame + 0x24)          = team0;
            *reinterpret_cast<int32_t**>(frame + 0x30)       = cur_ptr;
            *reinterpret_cast<int32_t*>(frame + 0x38)        = remaining;
            if (stat_skips) *stat_skips += static_cast<uint64_t>(local_skips);
            if (stat_club_skips) *stat_club_skips += static_cast<uint64_t>(local_cskips);
            return const_cast<uint8_t*>(player);
        }

        // Exact virtual fallback for any non-standard PERSON subclass
        void** vt = reinterpret_cast<void**>(pvt);
        const uint8_t* club = reinterpret_cast<const uint8_t*>(reinterpret_cast<VoidNoArgFn>(vt[0xF4 / 4])(person));
        if (!club) { ++local_skips; continue; }
        void* team0 = perf_club_get_team_at_core_v51(club, 0u, fast_tiny_at_va);
        if (!team0) { ++local_skips; continue; }
        const uint8_t* player = reinterpret_cast<const uint8_t*>(reinterpret_cast<VoidNoArgFn>(vt[0x278 / 4])(person));
        if (!player) { ++local_skips; continue; }
        const int32_t* vb = *reinterpret_cast<const int32_t* const*>(player + 4);
        const uint8_t* p2 = player + 4 + vb[1];
        void** p2_vt = *reinterpret_cast<void** const*>(p2);
        if ((reinterpret_cast<ByteNoArgFn>(p2_vt[0xF8 / 4])(p2) & 0xFEu) != 0u) { ++local_skips; continue; }
        if ((reinterpret_cast<ByteNoArgFn>(p2_vt[0xE4 / 4])(p2) & 0xFEu) != 0u) { ++local_skips; continue; }
        if (!fallback_plays_pos(const_cast<uint8_t*>(player), pos_mask, 15)) { ++local_skips; continue; }
        const uint8_t* pnat = reinterpret_cast<const uint8_t*>(reinterpret_cast<VoidNoArgFn>(vt[0xB0 / 4])(person));
        if (!perf_can_sign_hoisted_flag1_v52(person, pnat, sc, get_age, get_rep)) { ++local_skips; continue; }

        *reinterpret_cast<const uint8_t**>(frame + 0x1C) = person;
        *reinterpret_cast<const uint8_t**>(frame + 0x58) = club;
        *reinterpret_cast<void**>(frame + 0x24)          = team0;
        *reinterpret_cast<int32_t**>(frame + 0x30)       = cur_ptr;
        *reinterpret_cast<int32_t*>(frame + 0x38)        = remaining;
        if (stat_skips) *stat_skips += static_cast<uint64_t>(local_skips);
        if (stat_club_skips) *stat_club_skips += static_cast<uint64_t>(local_cskips);
        return const_cast<uint8_t*>(player);
    }

    *reinterpret_cast<int32_t**>(frame + 0x30) = cur_ptr;
    *reinterpret_cast<int32_t*>(frame + 0x38)  = remaining;
    if (stat_skips) *stat_skips += static_cast<uint64_t>(local_skips);
    if (stat_club_skips) *stat_club_skips += static_cast<uint64_t>(local_cskips);
    return nullptr;
}

static void* __cdecl perf_ai_loop2_find_next_live_v54(uint8_t* frame, void** out_cct) {
    if (out_cct) *out_cct = nullptr;
    if (!g_speedup_fast_club_wants_person || !g_speedup_fast_club_wants_player || !g_speedup_fast_person_foreign) {
        return perf_ai_loop2_find_next_live(frame);
    }
    using TeamNat2Fn       = void*   (__thiscall*)(void*);
    using PlayerIsListedFn = uint8_t (__thiscall*)(void*);
    using PersVt68Fn       = uint8_t (__thiscall*)(const void*);
    return perf_ai_loop2_find_next_core_v54(
        frame, reinterpret_cast<const uint8_t*>(0x014EAB34u), VA_STEP_ARR_AT_FAST, 0x0049A540u,
        [](void* tm) -> void* { return hook_team_get_nation(tm); },
        [](void* tm) -> void* { return reinterpret_cast<TeamNat2Fn>(0x00A18D10u)(tm); },
        &perf_live_person_get_age, &perf_live_person_get_rep,
        &perf_live_plays_pos_fallback,
        [](void* pl) -> bool { return reinterpret_cast<PlayerIsListedFn>(0x00A447F0u)(pl) != 0u; },
        [](const uint8_t* ps) -> uint8_t {
            void** vt = *reinterpret_cast<void** const*>(ps);
            return reinterpret_cast<PersVt68Fn>(vt[0x68 / 4])(ps);
        },
        [](void* ps, void* tn, uint8_t f1, uint8_t f2) -> uint8_t {
            return g_orig_person_is_foreign_nat ? g_orig_person_is_foreign_nat(ps, tn, f1, f2) : 1u;
        },
        &g_stat_fast_ai_loop2_skips, &g_stat_fast_loop2_club_skips,
        g_hdb_cfg.fast_ai_tail_opt ? out_cct : nullptr);
}

// ============================================================================
// 3e. v55 SSE2 2D Blit Kernels (0x00D14E80 + 0x00CAB1E6 = 14% of live v54 weekly CPU!)
//     & Devirtualized AI Club Helpers (0x00A2A570 + 0x00A2E040 + 0x004170F7 x87 floor)
// ============================================================================

// --- 3e.1 0x00D14E80: 1999 MMX 2-px alpha blender -> 100% bit-exact SSE2 4-px + 0-alpha quad skip ---
using AlphaBlitMmxFn = void (__cdecl*)(int32_t w, int32_t h, const uint32_t* src, int32_t src_stride_px,
                                       uint32_t* dst, int32_t dst_stride_px, uint32_t global_alpha);
static AlphaBlitMmxFn g_orig_alpha_blit_mmx = nullptr;

static inline uint32_t perf_blend_px_256_exact(uint32_t s, uint32_t d) {
    const uint32_t a = s >> 24;
    if (a == 0u) return d;
    const uint32_t s0 = s & 0xFFu, s1 = (s >> 8) & 0xFFu, s2 = (s >> 16) & 0xFFu, s3 = a;
    const uint32_t d0 = d & 0xFFu, d1 = (d >> 8) & 0xFFu, d2 = (d >> 16) & 0xFFu, d3 = d >> 24;
    const uint32_t inv = 256u - a;
    const uint32_t o0 = (s0 * a + d0 * inv) >> 8;
    const uint32_t o1 = (s1 * a + d1 * inv) >> 8;
    const uint32_t o2 = (s2 * a + d2 * inv) >> 8;
    const uint32_t o3 = (s3 * a + d3 * inv) >> 8;
    return o0 | (o1 << 8) | (o2 << 16) | (o3 << 24);
}

static void perf_alpha_blit_mmx_sse2_core_v55(int32_t w, int32_t h,
                                              const uint32_t* src, int32_t src_stride_px,
                                              uint32_t* dst, int32_t dst_stride_px) {
    if (w <= 0 || h <= 0 || !src || !dst) return;
    const __m128i zero = _mm_setzero_si128();
    for (int32_t y = 0; y < h; ++y) {
        const uint32_t* srow = src;
        uint32_t*       drow = dst;
        int32_t x = 0;
        for (; x + 4 <= w; x += 4) {
            // Exact fast-skip when all 4 pixels are fully transparent: (s*0 + d*256)>>8 == d
            if (((srow[x] | srow[x + 1] | srow[x + 2] | srow[x + 3]) & 0xFF000000u) == 0u) {
                continue;
            }
            const __m128i vs = _mm_loadu_si128(reinterpret_cast<const __m128i*>(srow + x));
            const __m128i vd = _mm_loadu_si128(reinterpret_cast<const __m128i*>(drow + x));

            const __m128i s_lo = _mm_unpacklo_epi8(vs, zero);
            const __m128i s_hi = _mm_unpackhi_epi8(vs, zero);
            const __m128i d_lo = _mm_unpacklo_epi8(vd, zero);
            const __m128i d_hi = _mm_unpackhi_epi8(vd, zero);

            __m128i a_lo = _mm_shufflelo_epi16(s_lo, _MM_SHUFFLE(3, 3, 3, 3));
            a_lo = _mm_shufflehi_epi16(a_lo, _MM_SHUFFLE(3, 3, 3, 3));
            __m128i a_hi = _mm_shufflelo_epi16(s_hi, _MM_SHUFFLE(3, 3, 3, 3));
            a_hi = _mm_shufflehi_epi16(a_hi, _MM_SHUFFLE(3, 3, 3, 3));

            // Identical 16-bit modular ops to MMX @ 0x00D14F52..0x00D14F83:
            // ((s - d) * a + (d << 8)) >> 8 == (s*a + d*(256 - a)) >> 8
            const __m128i o_lo = _mm_srli_epi16(
                _mm_add_epi16(_mm_mullo_epi16(_mm_sub_epi16(s_lo, d_lo), a_lo), _mm_slli_epi16(d_lo, 8)), 8);
            const __m128i o_hi = _mm_srli_epi16(
                _mm_add_epi16(_mm_mullo_epi16(_mm_sub_epi16(s_hi, d_hi), a_hi), _mm_slli_epi16(d_hi, 8)), 8);

            _mm_storeu_si128(reinterpret_cast<__m128i*>(drow + x), _mm_packus_epi16(o_lo, o_hi));
        }
        for (; x < w; ++x) {
            const uint32_t sv = srow[x];
            if ((sv & 0xFF000000u) != 0u) drow[x] = perf_blend_px_256_exact(sv, drow[x]);
        }
        src += src_stride_px;
        dst += dst_stride_px;
    }
}

static void __cdecl hook_fast_alpha_blit_mmx(int32_t w, int32_t h, const uint32_t* src, int32_t src_stride_px,
                                             uint32_t* dst, int32_t dst_stride_px, uint32_t global_alpha) {
    if ((global_alpha & 0xFFu) != 0xFFu) {
        if (g_orig_alpha_blit_mmx) g_orig_alpha_blit_mmx(w, h, src, src_stride_px, dst, dst_stride_px, global_alpha);
        return;
    }
    ++g_stat_fast_2d_blit_calls;
    perf_alpha_blit_mmx_sse2_core_v55(w, h, src, src_stride_px, dst, dst_stride_px);
}

// --- 3e.2 0x00CAB1E6 -> 0x00CAB3BA (IMAGE_SURFACE::blit_tiled alpha loop, 9% of live v54 weekly CPU!) ---
// Bit-exact match to 0x00CAB231..0x00CAB283: out_c = (uint8_t)((s_c * a + d_c * (255 - a)) >> 8) on all 4 channels!
static inline uint32_t perf_blend_px_255_exact(uint32_t s, uint32_t d) {
    const uint32_t a   = s >> 24;
    const uint32_t inv = 255u - a;
    const uint32_t s_rb = s & 0x00FF00FFu;
    const uint32_t d_rb = d & 0x00FF00FFu;
    const uint32_t s_ag = (s ^ s_rb) >> 8;
    const uint32_t d_ag = (d ^ d_rb) >> 8;
    const uint32_t o_rb = ((s_rb * a + d_rb * inv) >> 8) & 0x00FF00FFu;
    const uint32_t o_ag = (s_ag * a + d_ag * inv) & 0xFF00FF00u;
    return o_rb | o_ag;
}

static inline void perf_blit_tiled_span_sse2_v55(const uint32_t* s, uint32_t* d, int32_t n) {
    const __m128i zero = _mm_setzero_si128();
    const __m128i k255 = _mm_set1_epi16(255);
    int32_t i = 0;
    for (; i + 4 <= n; i += 4) {
        const __m128i vs = _mm_loadu_si128(reinterpret_cast<const __m128i*>(s + i));
        const __m128i vd = _mm_loadu_si128(reinterpret_cast<const __m128i*>(d + i));
        const __m128i s_lo = _mm_unpacklo_epi8(vs, zero);
        const __m128i s_hi = _mm_unpackhi_epi8(vs, zero);
        const __m128i d_lo = _mm_unpacklo_epi8(vd, zero);
        const __m128i d_hi = _mm_unpackhi_epi8(vd, zero);

        __m128i a_lo = _mm_shufflelo_epi16(s_lo, _MM_SHUFFLE(3, 3, 3, 3));
        a_lo = _mm_shufflehi_epi16(a_lo, _MM_SHUFFLE(3, 3, 3, 3));
        __m128i a_hi = _mm_shufflelo_epi16(s_hi, _MM_SHUFFLE(3, 3, 3, 3));
        a_hi = _mm_shufflehi_epi16(a_hi, _MM_SHUFFLE(3, 3, 3, 3));

        const __m128i inv_lo = _mm_sub_epi16(k255, a_lo);
        const __m128i inv_hi = _mm_sub_epi16(k255, a_hi);

        // Max product: 255*255 = 65025 <= 65535 (unsigned 16-bit exact, zero overflow!)
        const __m128i o_lo = _mm_srli_epi16(_mm_add_epi16(_mm_mullo_epi16(s_lo, a_lo), _mm_mullo_epi16(d_lo, inv_lo)), 8);
        const __m128i o_hi = _mm_srli_epi16(_mm_add_epi16(_mm_mullo_epi16(s_hi, a_hi), _mm_mullo_epi16(d_hi, inv_hi)), 8);
        _mm_storeu_si128(reinterpret_cast<__m128i*>(d + i), _mm_packus_epi16(o_lo, o_hi));
    }
    for (; i < n; ++i) {
        d[i] = perf_blend_px_255_exact(s[i], d[i]);
    }
}

static void perf_blit_tiled_alpha_core_v55(uint32_t* dst, int32_t dst_w, int32_t dst_h, int32_t dst_pitch_px,
                                           const uint32_t* src_row, int32_t src_pitch_px,
                                           int32_t src_tile_w, int32_t src_x_off_px,
                                           const uint32_t* src_tile_top, const uint32_t* src_tile_end) {
    if (dst_h <= 0 || dst_w <= 0 || !dst || !src_row) return;
    const bool fast_wrap = (src_tile_w > 0 && src_x_off_px >= 0 && src_x_off_px < src_tile_w);
    for (int32_t y = 0; y < dst_h; ++y) {
        if (__builtin_expect(fast_wrap, 1)) {
            int32_t rem = dst_w;
            int32_t sx  = src_x_off_px;
            uint32_t* d = dst;
            while (rem > 0) {
                int32_t run = src_tile_w - sx;
                if (run > rem) run = rem;
                perf_blit_tiled_span_sse2_v55(src_row + sx, d, run);
                d   += run;
                sx  += run;
                rem -= run;
                if (sx == src_tile_w) sx = 0;
            }
        } else {
            const uint32_t* s_end = src_row + src_tile_w;
            const uint32_t* s_ptr = src_row + src_x_off_px;
            for (int32_t x = 0; x < dst_w; ++x) {
                dst[x] = perf_blend_px_255_exact(*s_ptr, dst[x]);
                ++s_ptr;
                if (s_ptr == s_end) s_ptr = src_row;
            }
        }
        src_row += src_pitch_px;
        if (src_row == src_tile_end) src_row = src_tile_top;
        dst += dst_pitch_px;
    }
}

static void __cdecl perf_blit_tiled_alpha_sse2_v55(uint32_t* dst_ptr, int32_t src_tile_w, const uint8_t* frame) {
    ++g_stat_fast_2d_blit_calls;
    const int32_t dst_h        = static_cast<int32_t>(*reinterpret_cast<const int16_t*>(frame + 0x18));
    const int32_t dst_w        = static_cast<int32_t>(*reinterpret_cast<const int16_t*>(frame + 0x10));
    if (dst_h <= 0 || dst_w <= 0) return;
    const int32_t src_pitch_px = static_cast<int32_t>(*reinterpret_cast<const int16_t*>(frame + 0x14));
    const int32_t dst_pitch_px = static_cast<int32_t>(*reinterpret_cast<const int16_t*>(frame + 0x1C));
    const uint32_t* src_row    = *reinterpret_cast<const uint32_t* const*>(frame + 0x20);
    const int32_t src_x_off    = static_cast<int32_t>(*reinterpret_cast<const int16_t*>(frame + 0x24));
    const uint32_t* src_end    = *reinterpret_cast<const uint32_t* const*>(frame + 0x30);
    const uint32_t* src_top    = *reinterpret_cast<const uint32_t* const*>(frame + 0x34);
    perf_blit_tiled_alpha_core_v55(dst_ptr, dst_w, dst_h, dst_pitch_px,
                                   src_row, src_pitch_px, src_tile_w, src_x_off, src_top, src_end);
}

static bool perf_install_blit_tiled_bridge_v55() {
    static const uint8_t b_tile[14] = {
        0x66, 0x8B, 0x54, 0x24, 0x18, 0x66, 0x85, 0xD2,
        0x0F, 0x8E, 0xC6, 0x01, 0x00, 0x00
    };
    if (!verify_bytes(0x00CAB1E6u, b_tile, sizeof(b_tile))) return false;
    if (!g_tramp_page) {
        g_tramp_page = reinterpret_cast<uint8_t*>(
            VirtualAlloc(nullptr, TRAMP_PAGE_SIZE, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
        if (!g_tramp_page) return false;
    }
    if (g_tramp_used + 32u > TRAMP_PAGE_SIZE) return false;
    uint8_t* stub = g_tramp_page + g_tramp_used;
    size_t pos = 0u;
    // mov eax, esp; push eax (frame); push edi (src_tile_w); push ebp (dst_ptr)
    stub[pos++] = 0x89; stub[pos++] = 0xE0;
    stub[pos++] = 0x50;
    stub[pos++] = 0x57;
    stub[pos++] = 0x55;
    // call perf_blit_tiled_alpha_sse2_v55
    stub[pos++] = 0xE8;
    int32_t rel_call = static_cast<int32_t>(
        reinterpret_cast<uintptr_t>(&perf_blit_tiled_alpha_sse2_v55) - (reinterpret_cast<uintptr_t>(stub) + pos + 4u));
    memcpy(stub + pos, &rel_call, 4); pos += 4u;
    // add esp, 12; jmp 0x00CAB3BA (ebx & [esp+0x28] preserved by cdecl!)
    stub[pos++] = 0x83; stub[pos++] = 0xC4; stub[pos++] = 0x0C;
    stub[pos++] = 0xE9;
    int32_t rel_exit = static_cast<int32_t>(0x00CAB3BAu - (reinterpret_cast<uintptr_t>(stub) + pos + 4u));
    memcpy(stub + pos, &rel_exit, 4); pos += 4u;
    g_tramp_used = (g_tramp_used + pos + 15u) & ~size_t(15);

    uint8_t patch[14];
    patch[0] = 0xE9;
    int32_t rel_in = static_cast<int32_t>(reinterpret_cast<uintptr_t>(stub) - (0x00CAB1E6u + 5u));
    memcpy(patch + 1, &rel_in, 4);
    for (size_t i = 5u; i < sizeof(patch); ++i) patch[i] = 0x90;
    return patch_code_bytes(0x00CAB1E6u, patch, sizeof(patch));
}

// --- 3e.3 Devirtualized AI Club Helpers (0x00A2A570, 0x00A2E040) & Loop #2 SSE2 Floor (0x004170F7) ---
static inline int16_t perf_club_main_team_rep_core_v55(const uint8_t* club, uintptr_t fast_tiny_at_va) {
    if (*reinterpret_cast<const int8_t*>(club + 0x6C) <= 0) return 0x5DC;
    const uint8_t* team0 = reinterpret_cast<const uint8_t*>(perf_club_get_team_at_core_v51(club, 0u, fast_tiny_at_va));
    return team0 ? *reinterpret_cast<const int16_t*>(team0 + 0x6C) : static_cast<int16_t>(0x5DC);
}

static inline uint8_t perf_club_is_special_nat_odd_rep_core_v55(const uint8_t* club, uintptr_t fast_tiny_at_va) {
    const uint8_t* nat = *reinterpret_cast<const uint8_t* const*>(club + 0xDC);
    if (!nat || perf_get_uid_fast_v51(nat) != 0x17B) return 0u;
    const int16_t rep = perf_club_main_team_rep_core_v55(club, fast_tiny_at_va);
    return (rep & 1) ? 1u : 0u;
}

static int16_t __fastcall hook_fast_club_main_team_rep(void* club, void* /*edx*/) {
    ++g_stat_fast_ai_helper_hits;
    return perf_club_main_team_rep_core_v55(reinterpret_cast<const uint8_t*>(club), 0x0049A540u);
}

static uint8_t __fastcall hook_fast_club_special_nat_odd_rep(void* club, void* /*edx*/) {
    ++g_stat_fast_ai_helper_hits;
    return perf_club_is_special_nat_odd_rep_core_v55(reinterpret_cast<const uint8_t*>(club), 0x0049A540u);
}

// Eliminates x87 fnstcw/fldcw/fcompp/fistp pipeline stall at 0x004170F7..0x0041714A (v54 HOT #4 = 6%!)
// Exact match: d = (double)(*(int32_t*)(frame+0x20)) * 0.8; m = *(int32_t*)(frame+0x28);
//              r = (d > (double)m) ? (int32_t)d : m; [frame+0x20] = [frame+0x28] = r.
static int32_t __cdecl perf_ai_loop2_floor_v55(uint8_t* frame) {
    ++g_stat_fast_ai_helper_hits;
    const int32_t a = *reinterpret_cast<const int32_t*>(frame + 0x20);
    const int32_t m = *reinterpret_cast<const int32_t*>(frame + 0x28);
    const double  d = static_cast<double>(a) * 0.8;
    const int32_t r = (d > static_cast<double>(m)) ? static_cast<int32_t>(d) : m;
    *reinterpret_cast<int32_t*>(frame + 0x20) = r;
    *reinterpret_cast<int32_t*>(frame + 0x28) = r;
    return r;
}

static bool perf_install_ai_loop2_floor_bridge_v55() {
    static const uint8_t b_flr[10] = { 0xDB, 0x44, 0x24, 0x20, 0xDC, 0x0D, 0x08, 0x31, 0xE3, 0x00 };
    if (!verify_bytes(0x004170F7u, b_flr, sizeof(b_flr))) return false;
    if (!g_tramp_page) {
        g_tramp_page = reinterpret_cast<uint8_t*>(
            VirtualAlloc(nullptr, TRAMP_PAGE_SIZE, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
        if (!g_tramp_page) return false;
    }
    if (g_tramp_used + 32u > TRAMP_PAGE_SIZE) return false;
    uint8_t* stub = g_tramp_page + g_tramp_used;
    size_t pos = 0u;
    // mov eax, esp; push eax; call perf_ai_loop2_floor_v55; add esp, 4; jmp 0x00417193
    stub[pos++] = 0x89; stub[pos++] = 0xE0;
    stub[pos++] = 0x50;
    stub[pos++] = 0xE8;
    int32_t rel_call = static_cast<int32_t>(
        reinterpret_cast<uintptr_t>(&perf_ai_loop2_floor_v55) - (reinterpret_cast<uintptr_t>(stub) + pos + 4u));
    memcpy(stub + pos, &rel_call, 4); pos += 4u;
    stub[pos++] = 0x83; stub[pos++] = 0xC4; stub[pos++] = 0x04;
    stub[pos++] = 0xE9;
    int32_t rel_exit = static_cast<int32_t>(0x00417193u - (reinterpret_cast<uintptr_t>(stub) + pos + 4u));
    memcpy(stub + pos, &rel_exit, 4); pos += 4u;
    g_tramp_used = (g_tramp_used + pos + 15u) & ~size_t(15);

    uint8_t patch[10];
    patch[0] = 0xE9;
    int32_t rel_in = static_cast<int32_t>(reinterpret_cast<uintptr_t>(stub) - (0x004170F7u + 5u));
    memcpy(patch + 1, &rel_in, 4);
    for (size_t i = 5u; i < sizeof(patch); ++i) patch[i] = 0x90;
    return patch_code_bytes(0x004170F7u, patch, sizeof(patch));
}

// ============================================================================
// 3f. v56 L3-Resident Flat 18-Bucket Index (AiBucketFlatIndexV56)
//     Eliminates ~95-99% of random DRAM pointer chases in AI Transfer Scans
//     Loop #1 (0x00417BF0) & Loop #2 (0x004171E0) with 100% bit-exact parity:
//     - Contiguous 16-byte aligned uint32_t pos_masks (4-wide SSE2 skip!)
//     - Contiguous 16-byte BucketPlayerFlatV56 entries (~4-5 MB total, L3-hot)
//     - Dual-nationality safety: BPF_FLAG_HAS_DUAL_NAT bypasses ALL foreign
//       rejects so dual-citizens (e.g. South American + EU passport) ALWAYS
//       enter the full live check.
//     - Conservative bounds: exact (margin=0) strictly inside TM::init_new_game
//       (0x0079BE70), conservative (+300 rep, +500 cap, +1 cap step) during
//       gameplay, plus automatic lazy rebuild on cur_date / people_arr / bucket
//       changes and full free on TM::free_buckets / DATABASE::clear / RGM::load.
//     - Kill-switch: [Speedup] fast_ai_bucket_index=0 or FM2006_NO_FAST_AI_BUCKET_INDEX=1.
// ============================================================================
static constexpr int32_t  BPF_MAX_BUCKETS       = 18;
static constexpr int32_t  BPF_MAX_NATS          = 512;
static constexpr uint32_t BPF_POS_FALLBACK_BIT  = 0x80000000u;
static constexpr uint8_t  BPF_FLAG_VALID_PLAYER = 0x01u;
static constexpr uint8_t  BPF_FLAG_HAS_DUAL_NAT = 0x02u;
static constexpr uint8_t  BPF_FLAG_FALLBACK     = 0x04u;
static constexpr uint8_t  BPF_FLAG_IS_NP_HYBRID = 0x08u;
static constexpr uint8_t  BPF_FLAG_AGE_24_29    = 0x10u; // exact age in [24..29] on built_date_u32
static constexpr uint8_t  BPF_FLAG_AGE_30_PLUS  = 0x20u; // exact age >= 30 on built_date_u32
static constexpr uint8_t  BPF_FLAG_RECENT_JOIN_L1 = 0x40u; // v57A: days_at_club < (loyalty + 15) * 10 (pre-RNG reject at 0x00417D41!)
static constexpr uint8_t  BPF_FLAG_UNAVAILABLE  = 0x80u; // v57A: ((p[-0x88] | p[-0x98]) & 0xFEu) != 0u at build time

struct alignas(16) BucketPlayerFlatV56 {
    int32_t  rid;            // +0x00: original *cur_ptr RID
    int32_t  owner_club_uid; // +0x04: 0 if no club/free agent, else club->uid
    int16_t  rep_home;       // +0x08: *(int16_t*)(player + 0x10)
    int16_t  rep_world;      // +0x0A: *(int16_t*)(player + 0x12)
    uint16_t pnat_slot;      // +0x0C: 0..511 into nats[], 0xFFFFu if fallback
    uint8_t  flags;          // +0x0E: BPF_FLAG_*
    int8_t   caps;           // +0x0F: *(int8_t*)(p - 0xA4)
};
static_assert(sizeof(BucketPlayerFlatV56) == 16, "BucketPlayerFlatV56 must be 16 bytes");

struct BucketNatInfoV56 {
    const uint8_t* pnat;
    int32_t        uid;
    int32_t        cont_uid; // INT32_MIN if null
    int32_t        reg_uid;  // INT32_MIN if null
    int32_t        cap_step; // ((nrep * nrep) / 10000) / 20
    uint8_t        eec;      // pnat[0xE5]
};

struct BucketSliceV56 {
    const int32_t*       orig_base;
    const int32_t*       orig_end;
    uint32_t*            pos_masks; // 16-byte aligned, count entries + >=4 zero-padded tail
    BucketPlayerFlatV56* entries;   // 16-byte aligned, count entries
    int32_t              count;
};

// v57A: 1-entry MRU query cache keyed on (build_gen, search_tm, sclub, no_forgn, exact_margins) + 3ns live club check.
// Eliminates 99.9% of redundant per-reentry perf_hoist_search_team / perf_hoist_club_interest / 230-nation bitset rebuilds!
struct AiQueryCacheV57 {
    bool                   valid;
    uint32_t               gen;
    const uint8_t*         search_tm;
    const uint8_t*         sclub;
    uint8_t                no_forgn;
    bool                   exact_margins;
    int8_t                 sclub_tcnt;
    int8_t                 sclub_acnt;
    AiSearchTeamCacheV52   sc;
    HoistedClubInterestV54 hc;
    bool                   has_nat_rej_cs;
    bool                   hc_person_forgn_ok;
    bool                   forgn_never_wanted;
    bool                   forgn_never_wanted_fa;
    bool                   has_forgn_rep_cap;
    int32_t                hc_club_uid;
    int32_t                rep_m;
    int32_t                cap_m;
    int32_t                cap_step_m;
    int32_t                max_dom_rep_150;
    int32_t                max_dom_rep_135;
    int32_t                max_dom_fa_150;
    int32_t                max_dom_fa_135;
    int32_t                max_forgn_125;
    int32_t                max_forgn_115;
    int32_t                max_forgn_100;
    int32_t                forgn_min_rw;
    uint64_t               nat_rej_cs[8];
    uint64_t               nat_forgn_cnat[8];
    uint64_t               nat_forgn_p[8];
};

struct AiBucketFlatIndexV56 {
    bool                  valid;
    uint32_t              build_gen;
    int32_t               num_buckets;
    int32_t               last_bkt_hint;
    const int32_t* const* tm_bucket_ptrs;
    const StepArray*      people_arr;
    void* const*          people_data;
    int32_t               people_count;
    uint32_t              built_date_u32;
    void*                 slab;
    size_t                slab_bytes;
    uint32_t              total_entries;
    int32_t               nat_count;
    BucketNatInfoV56      nats[BPF_MAX_NATS];
    BucketSliceV56        buckets[BPF_MAX_BUCKETS];
    AiQueryCacheV57       l1_qcache;
    AiQueryCacheV57       l2_qcache;
};

static AiBucketFlatIndexV56 g_ai_bucket_idx = {};
static void perf_staff_bucket_index_invalidate(bool free_slab);

// Exact 30-bit position eligibility summary at min_rating == 15 (matches perf_player_plays_position_core_v51
// with 0 false negatives for EVERY possible uint32_t mask!). Bit 31 reserved for BPF_POS_FALLBACK_BIT.
static inline uint32_t perf_compute_pos15_mask_v56(const int8_t* p) {
    uint32_t m = 0u;
    if (p[0x00] >= 15) m |= (1u << 0);  // GK
    if (p[0x03] >= 15) m |= (1u << 1);  // DM any
    if (p[0x0F] >= 15) m |= (1u << 2);  // DMC
    if (p[0x17] >= 15) m |= (1u << 3);  // WBR
    if (p[0x18] >= 15) m |= (1u << 4);  // WBL
    if (p[0x01] >= 15) m |= (1u << 5);  // SW

    const bool s_R  = (p[0x0A] >= 15);
    const bool s_C  = (p[0x0B] >= 15);
    const bool s_L  = (p[0x09] >= 15);
    const bool s_RC = ((s_C || s_R) && p[0x0B] >= 10);
    const bool s_LC = ((s_C || s_L) && p[0x0B] >= 10);

    // Defender (0x0004)
    const bool rD = (p[0x02] >= 15);
    const bool dC = (p[0x0D] >= 15);
    if (rD)                            m |= (1u << 6);
    if (p[0x0C] >= 15 || (rD && s_R))  m |= (1u << 7);
    if (dC            || (rD && s_C))  m |= (1u << 8);
    if (p[0x0E] >= 15 || (rD && s_L))  m |= (1u << 9);
    if (dC            || (rD && s_RC)) m |= (1u << 10);
    if (dC            || (rD && s_LC)) m |= (1u << 11);

    // Midfielder (0x0010)
    const bool rM = (p[0x04] >= 15);
    const bool mC = (p[0x11] >= 15);
    if (rM)                            m |= (1u << 12);
    if (p[0x10] >= 15 || (rM && s_R))  m |= (1u << 13);
    if (mC            || (rM && s_C))  m |= (1u << 14);
    if (p[0x12] >= 15 || (rM && s_L))  m |= (1u << 15);
    if (mC            || (rM && s_RC)) m |= (1u << 16);
    if (mC            || (rM && s_LC)) m |= (1u << 17);

    // Attacking Midfielder (0x0020)
    const bool rAM = (p[0x05] >= 15);
    const bool amC = (p[0x14] >= 15);
    if (rAM)                            m |= (1u << 18);
    if (p[0x13] >= 15 || (rAM && s_R))  m |= (1u << 19);
    if (amC           || (rAM && s_C))  m |= (1u << 20);
    if (p[0x15] >= 15 || (rAM && s_L))  m |= (1u << 21);
    if (amC           || (rAM && s_RC)) m |= (1u << 22);
    if (amC           || (rAM && s_LC)) m |= (1u << 23);

    // Striker / Forward (0x0040)
    const bool rST = (p[0x06] >= 15);
    const bool stC = (p[0x16] >= 15);
    if (rST)                            m |= (1u << 24);
    if (p[0x13] >= 20 || (rST && s_R))  m |= (1u << 25);
    if (stC           || (rST && s_C))  m |= (1u << 26);
    if (p[0x15] >= 20 || (rST && s_L))  m |= (1u << 27);
    if (stC           || (rST && s_RC)) m |= (1u << 28);
    if (stC           || (rST && s_LC)) m |= (1u << 29);

    return m;
}

static inline uint32_t perf_pos_mask_to_query_v56(uint32_t mask) {
    uint32_t q = BPF_POS_FALLBACK_BIT; // ALWAYS include bit 31 so fallback entries never get skipped!
    if (mask & 0x0001u) q |= (1u << 0);
    if (mask & 0x0008u) {
        q |= (1u << 1);
        if (mask & 0x0700u) q |= (1u << 2);
        if (mask & 0x0080u) q |= (1u << 3);
        if (mask & 0x0800u) q |= (1u << 4);
    }
    if (mask & 0x0002u) q |= (1u << 5);
    const uint32_t sides = (mask & 0x0F80u);
    if (mask & 0x0004u) {
        if (sides == 0u) q |= (1u << 6);
        else {
            if (sides & 0x0080u) q |= (1u << 7);
            if (sides & 0x0200u) q |= (1u << 8);
            if (sides & 0x0800u) q |= (1u << 9);
            if (sides & 0x0100u) q |= (1u << 10);
            if (sides & 0x0400u) q |= (1u << 11);
        }
    }
    if (mask & 0x0010u) {
        if (sides == 0u) q |= (1u << 12);
        else {
            if (sides & 0x0080u) q |= (1u << 13);
            if (sides & 0x0200u) q |= (1u << 14);
            if (sides & 0x0800u) q |= (1u << 15);
            if (sides & 0x0100u) q |= (1u << 16);
            if (sides & 0x0400u) q |= (1u << 17);
        }
    }
    if (mask & 0x0020u) {
        if (sides == 0u) q |= (1u << 18);
        else {
            if (sides & 0x0080u) q |= (1u << 19);
            if (sides & 0x0200u) q |= (1u << 20);
            if (sides & 0x0800u) q |= (1u << 21);
            if (sides & 0x0100u) q |= (1u << 22);
            if (sides & 0x0400u) q |= (1u << 23);
        }
    }
    if (mask & 0x0040u) {
        if (sides == 0u) q |= (1u << 24);
        else {
            if (sides & 0x0080u) q |= (1u << 25);
            if (sides & 0x0200u) q |= (1u << 26);
            if (sides & 0x0800u) q |= (1u << 27);
            if (sides & 0x0100u) q |= (1u << 28);
            if (sides & 0x0400u) q |= (1u << 29);
        }
    }
    return q;
}

static inline void perf_bkt_invalidate_obj(AiBucketFlatIndexV56* idx, bool free_slab) {
    if (!idx) return;
    idx->valid          = false;
    ++idx->build_gen;
    idx->num_buckets    = 0;
    idx->last_bkt_hint  = 0;
    idx->tm_bucket_ptrs = nullptr;
    idx->people_arr     = nullptr;
    idx->people_data    = nullptr;
    idx->people_count   = 0;
    idx->built_date_u32 = 0u;
    idx->total_entries  = 0u;
    idx->nat_count      = 0;
    idx->l1_qcache.valid = false;
    idx->l2_qcache.valid = false;
    for (int32_t b = 0; b < BPF_MAX_BUCKETS; ++b) {
        idx->buckets[b] = BucketSliceV56{};
    }
    if (free_slab && idx->slab) {
        VirtualFree(idx->slab, 0, MEM_RELEASE);
        idx->slab       = nullptr;
        idx->slab_bytes = 0u;
    }
}

static void perf_ai_bucket_index_invalidate(bool free_slab) {
    season_on_game_replaced(); // Module 50 keeps nothing across a loaded or cleared game either
    if (free_slab) g_in_new_game_preseason = false;
    perf_bkt_invalidate_obj(&g_ai_bucket_idx, free_slab);
    perf_staff_bucket_index_invalidate(free_slab);
}

static inline uint16_t perf_bkt_intern_nat_v56(AiBucketFlatIndexV56* idx, uint16_t nat_ht[1024],
                                               const uint8_t* pnat) {
    if (!pnat) return 0xFFFFu;
    uint32_t h = (static_cast<uint32_t>(reinterpret_cast<uintptr_t>(pnat) >> 4) * 2654435761u) >> 22;
    for (uint32_t probe = 0u; probe < 1024u; ++probe) {
        const uint32_t pos = (h + probe) & 1023u;
        const uint16_t s   = nat_ht[pos];
        if (s == 0xFFFFu) {
            if (idx->nat_count >= BPF_MAX_NATS) return 0xFFFFu;
            const uint16_t ns = static_cast<uint16_t>(idx->nat_count++);
            BucketNatInfoV56& ni = idx->nats[ns];
            ni.pnat = pnat;
            ni.uid  = perf_get_uid_fast_v51(pnat);
            const uint8_t* pcont = *reinterpret_cast<const uint8_t* const*>(pnat + 0xC8);
            const uint8_t* preg  = *reinterpret_cast<const uint8_t* const*>(pnat + 0xCC);
            ni.cont_uid = pcont ? perf_get_uid_fast_v51(pcont) : static_cast<int32_t>(0x80000000u);
            ni.reg_uid  = preg  ? perf_get_uid_fast_v51(preg)  : static_cast<int32_t>(0x80000000u);
            const int32_t nrep  = static_cast<int32_t>(*reinterpret_cast<const int16_t*>(pnat + 0xFC));
            const int32_t nsc   = (nrep * nrep) / 10000;
            ni.cap_step = nsc / 20;
            ni.eec      = pnat[0xE5];
            nat_ht[pos] = ns;
            return ns;
        }
        if (idx->nats[s].pnat == pnat) return s;
    }
    return 0xFFFFu;
}

template <typename TeamGetNatFn, typename DaysSinceFn>
static bool perf_bkt_build_v57(AiBucketFlatIndexV56* idx,
                               const int32_t* const* bucket_ptrs,
                               const int32_t* bucket_counts,
                               int32_t num_buckets,
                               const StepArray* arr,
                               uintptr_t fast_step_at_va,
                               uintptr_t fast_tiny_at_va,
                               uint32_t cur_date_u32,
                               bool compute_recent_join,
                               TeamGetNatFn get_team_nat,
                               DaysSinceFn days_since_fn,
                               uint64_t* stat_builds = nullptr) {
    if (!idx || !bucket_ptrs || !bucket_counts || num_buckets <= 0 || num_buckets > BPF_MAX_BUCKETS || !arr) {
        perf_bkt_invalidate_obj(idx, false);
        return false;
    }
    const int32_t arr_cnt = arr->count;
    void* const* const arr_data = arr->data;
    if (arr_cnt <= 0 || !arr_data) {
        perf_bkt_invalidate_obj(idx, false);
        return false;
    }
    const bool arr_direct = (arr->vtable != nullptr &&
                             reinterpret_cast<uintptr_t>(arr->vtable[10]) == fast_step_at_va);

    // 1. Compute exact aligned slab size across all active buckets
    size_t need_bytes = 0u;
    uint32_t tot_entries = 0u;
    for (int32_t b = 0; b < num_buckets; ++b) {
        const int32_t cnt = (bucket_ptrs[b] && bucket_counts[b] > 0) ? bucket_counts[b] : 0;
        if (cnt <= 0) continue;
        // +4 tail elements rounded to 4-u32 (16B) boundary for branchless 4-wide SSE2 loads
        const size_t pm_u32   = (static_cast<size_t>(cnt) + 7u) & ~size_t(3);
        const size_t pm_bytes = (pm_u32 * sizeof(uint32_t) + 15u) & ~size_t(15);
        const size_t en_bytes = (static_cast<size_t>(cnt) * sizeof(BucketPlayerFlatV56) + 15u) & ~size_t(15);
        need_bytes += pm_bytes + en_bytes;
        tot_entries += static_cast<uint32_t>(cnt);
    }
    if (tot_entries == 0u || need_bytes == 0u) {
        perf_bkt_invalidate_obj(idx, false);
        return false;
    }
    if (need_bytes > idx->slab_bytes || !idx->slab) {
        if (idx->slab) {
            VirtualFree(idx->slab, 0, MEM_RELEASE);
            idx->slab = nullptr;
            idx->slab_bytes = 0u;
        }
        const size_t alloc_sz = (need_bytes + 65535u) & ~size_t(65535);
        void* mem = VirtualAlloc(nullptr, alloc_sz, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        if (!mem) {
            perf_bkt_invalidate_obj(idx, false);
            return false;
        }
        idx->slab = mem;
        idx->slab_bytes = alloc_sz;
    }

    idx->valid          = false;
    ++idx->build_gen;
    idx->l1_qcache.valid = false;
    idx->l2_qcache.valid = false;
    idx->num_buckets    = num_buckets;
    idx->last_bkt_hint  = 0;
    idx->tm_bucket_ptrs = bucket_ptrs;
    idx->people_arr     = arr;
    idx->people_data    = arr_data;
    idx->people_count   = arr_cnt;
    idx->built_date_u32 = cur_date_u32;
    idx->total_entries  = tot_entries;
    idx->nat_count      = 0;

    uint16_t nat_ht[1024];
    memset(nat_ht, 0xFF, sizeof(nat_ht));

    uint8_t* cursor = reinterpret_cast<uint8_t*>(idx->slab);
    using GetOtherAtFn = const uint8_t* (__thiscall*)(const void*, int32_t);
    const int16_t cur_day = static_cast<int16_t>(cur_date_u32 & 0xFFFFu);
    const int16_t cur_yr  = static_cast<int16_t>(cur_date_u32 >> 16);

    for (int32_t b = 0; b < num_buckets; ++b) {
        const int32_t* orig_b = bucket_ptrs[b];
        const int32_t cnt = (orig_b && bucket_counts[b] > 0) ? bucket_counts[b] : 0;
        BucketSliceV56& sl = idx->buckets[b];
        if (cnt <= 0) {
            sl = BucketSliceV56{};
            continue;
        }
        const size_t pm_u32   = (static_cast<size_t>(cnt) + 7u) & ~size_t(3);
        const size_t pm_bytes = (pm_u32 * sizeof(uint32_t) + 15u) & ~size_t(15);
        const size_t en_bytes = (static_cast<size_t>(cnt) * sizeof(BucketPlayerFlatV56) + 15u) & ~size_t(15);

        uint32_t*            pm = reinterpret_cast<uint32_t*>(cursor);
        BucketPlayerFlatV56* en = reinterpret_cast<BucketPlayerFlatV56*>(cursor + pm_bytes);
        cursor += pm_bytes + en_bytes;

        sl.orig_base = orig_b;
        sl.orig_end  = orig_b + cnt;
        sl.pos_masks = pm;
        sl.entries   = en;
        sl.count     = cnt;

        for (int32_t i = 0; i < cnt; ++i) {
            const int32_t rid = orig_b[i];
            BucketPlayerFlatV56& e = en[i];
            e.rid            = rid;
            e.owner_club_uid = 0;
            e.rep_home       = 0;
            e.rep_world      = 0;
            e.pnat_slot      = 0xFFFFu;
            e.flags          = static_cast<uint8_t>(BPF_FLAG_FALLBACK | BPF_FLAG_HAS_DUAL_NAT);
            e.caps           = 0;
            pm[i]            = 0xFFFFFFFFu;

            if (rid < 0 || rid >= arr_cnt) continue;
            const uint8_t* person = arr_direct
                ? reinterpret_cast<const uint8_t*>(arr_data[rid])
                : reinterpret_cast<const uint8_t*>(reinterpret_cast<AtElemFn>(arr->vtable[10])(const_cast<StepArray*>(arr), rid));
            if (!person) continue;

            const uintptr_t pvt = *reinterpret_cast<const uintptr_t*>(person);
            if (__builtin_expect(pvt != VA_VT_ACTUAL_PLAYER_PERSON && pvt != VA_VT_ACTUAL_PLAYER_AND_NP_PERS, 0)) {
                continue; // keep BPF_FLAG_FALLBACK + pm=0xFFFFFFFF
            }
            const int32_t vtordisp = *reinterpret_cast<const int32_t*>(person - 4);
            const uint8_t* p       = person - vtordisp + 0x100;
            const uint8_t* player  = (pvt == VA_VT_ACTUAL_PLAYER_PERSON) ? (p - 0x1CC) : (p - 0x214);
            const uint8_t* pdata   = *reinterpret_cast<const uint8_t* const*>(player + 0xAC);
            const uint8_t* pnat    = *reinterpret_cast<const uint8_t* const*>(p - 0xAC);
            if (!pdata || !pnat) continue; // keep fallback

            const uint16_t nslot = perf_bkt_intern_nat_v56(idx, nat_ht, pnat);
            if (nslot == 0xFFFFu) continue; // nation table full -> keep fallback

            pm[i] = perf_compute_pos15_mask_v56(reinterpret_cast<const int8_t*>(pdata + 0x1C));
            uint8_t fl = BPF_FLAG_VALID_PLAYER;
            if (pvt == VA_VT_ACTUAL_PLAYER_AND_NP_PERS) fl |= BPF_FLAG_IS_NP_HYBRID;
            if (((p[-0x88] | p[-0x98]) & 0xFEu) != 0u)  fl |= BPF_FLAG_UNAVAILABLE;
            {
                const int16_t dob_day = *reinterpret_cast<const int16_t*>(p - 0xB8);
                const int16_t dob_yr  = *reinterpret_cast<const int16_t*>(p - 0xB6);
                int32_t age = static_cast<int32_t>(cur_yr) - static_cast<int32_t>(dob_yr);
                if (dob_day > cur_day) --age;
                if (age > 0x17 && age < 0x1E) fl |= BPF_FLAG_AGE_24_29;
                else if (age >= 0x1E)         fl |= BPF_FLAG_AGE_30_PLUS;
            }

            // Requirement #1: detect ANY secondary nationality (rel_t == 7/8/9) so dual-passport
            // players (e.g. South Americans with EU second passport) ALWAYS go to full live check!
            const uint8_t* other_arr = *reinterpret_cast<const uint8_t* const*>(p - 0x34);
            if (other_arr) {
                const int32_t ocnt = static_cast<int32_t>(*reinterpret_cast<const int8_t*>(other_arr + 8));
                if (ocnt < 0 || ocnt > 64) {
                    fl |= BPF_FLAG_HAS_DUAL_NAT;
                } else if (ocnt > 0) {
                    void** avt = *reinterpret_cast<void** const*>(other_arr);
                    if (!avt) {
                        fl |= BPF_FLAG_HAS_DUAL_NAT;
                    } else {
                        auto at_fn = reinterpret_cast<GetOtherAtFn>(avt[0x1C / 4]);
                        for (int32_t j = 0; j < ocnt; ++j) {
                            const uint8_t* oent = at_fn(other_arr, j);
                            if (!oent) continue;
                            const uint8_t rt = oent[5];
                            if (rt == 7u || rt == 8u || rt == 9u) {
                                fl |= BPF_FLAG_HAS_DUAL_NAT;
                                break;
                            }
                        }
                    }
                }
            }

            // v57A: Pre-RNG recent-join flag for Loop #1 (exact match to 0x00417CF5..0x00417D83;
            // strictly enforced only when exact_margins == true inside TM::init_new_game!).
            if (compute_recent_join && (fl & BPF_FLAG_UNAVAILABLE) == 0u) {
                void* ctm = perf_person_get_club_team_core_v50(p, fast_tiny_at_va);
                if (ctm) {
                    const uint8_t* ctnat = reinterpret_cast<const uint8_t*>(get_team_nat(ctm));
                    if (ctnat) {
                        const uint8_t* pdet = *reinterpret_cast<const uint8_t* const*>(p - 0x38);
                        const int32_t loyal = pdet ? static_cast<int32_t>(*reinterpret_cast<const int8_t*>(pdet + 0x1E)) : 0;
                        const int32_t min_days = (loyal + 15) * 10;
                        const int32_t days = days_since_fn(p - 0x84);
                        if (days < min_days) {
                            const bool bra_2005_exc = (cur_yr == 2005 && perf_get_uid_fast_v51(ctnat) == 0x59B && days >= 30);
                            if (!bra_2005_exc) fl |= BPF_FLAG_RECENT_JOIN_L1;
                        }
                    }
                }
            }

            const uint8_t* owner_team = *reinterpret_cast<const uint8_t* const*>(p - 0x8C);
            int32_t oc_uid = 0;
            if (owner_team && owner_team[0x40] == 0u) {
                const uint8_t* oc = *reinterpret_cast<const uint8_t* const*>(owner_team + 0x38);
                if (oc) oc_uid = perf_get_uid_fast_v51(oc);
            }

            e.owner_club_uid = oc_uid;
            e.rep_home       = *reinterpret_cast<const int16_t*>(player + 0x10);
            e.rep_world      = *reinterpret_cast<const int16_t*>(player + 0x12);
            e.pnat_slot      = nslot;
            e.flags          = fl;
            e.caps           = *reinterpret_cast<const int8_t*>(p - 0xA4);
        }
        // Zero-pad tail for safe 4-wide SSE2 reads
        for (size_t i = static_cast<size_t>(cnt); i < pm_u32; ++i) pm[i] = 0u;
    }

    idx->valid = true;
    if (stat_builds) ++(*stat_builds);
    return true;
}

static bool perf_bkt_build_v56(AiBucketFlatIndexV56* idx,
                               const int32_t* const* bucket_ptrs,
                               const int32_t* bucket_counts,
                               int32_t num_buckets,
                               const StepArray* arr,
                               uintptr_t fast_step_at_va,
                               uint32_t cur_date_u32,
                               uint64_t* stat_builds = nullptr) {
    return perf_bkt_build_v57(
        idx, bucket_ptrs, bucket_counts, num_buckets, arr,
        fast_step_at_va, 0x0049A540u, cur_date_u32, false,
        [](void*) -> void* { return nullptr; },
        [](const void*) -> int32_t { return 9999; },
        stat_builds);
}

static inline int32_t perf_bkt_find_slice_v56(AiBucketFlatIndexV56* idx, const int32_t* cur_ptr, int32_t rem) {
    if (!idx || !idx->valid || !cur_ptr || rem <= 0) return -1;
    const int32_t h = idx->last_bkt_hint;
    if (h >= 0 && h < idx->num_buckets) {
        const BucketSliceV56& s = idx->buckets[h];
        if (cur_ptr >= s.orig_base && cur_ptr < s.orig_end && (cur_ptr + rem) <= s.orig_end) {
            return h;
        }
    }
    for (int32_t b = 0; b < idx->num_buckets; ++b) {
        const BucketSliceV56& s = idx->buckets[b];
        if (s.count > 0 && cur_ptr >= s.orig_base && cur_ptr < s.orig_end && (cur_ptr + rem) <= s.orig_end) {
            idx->last_bkt_hint = b;
            return b;
        }
    }
    return -1;
}

static inline void perf_bkt_build_nat_reject_cs_v56(const AiBucketFlatIndexV56* idx,
                                                    const AiSearchTeamCacheV52& sc,
                                                    uint64_t out_bits[8]) {
    memset(out_bits, 0, sizeof(uint64_t) * 8u);
    const int32_t ncnt = idx->nat_count;
    for (int32_t k = 0; k < ncnt; ++k) {
        const BucketNatInfoV56& nk = idx->nats[k];
        bool rej = false;
        if (nk.cont_uid == static_cast<int32_t>(0x80000000u) ||
            nk.reg_uid  == static_cast<int32_t>(0x80000000u)) {
            rej = true;
        } else {
            if (sc.ct_uid == 0xEF63E && nk.uid != 0x17B) rej = true;
            else if (sc.ct_uid == 0x622 && nk.uid == 0x315) rej = true;
            else if (sc.ct_uid == 0x1E06A && nk.uid != 0x59E) rej = true;
            else if (sc.ccont_uid == 6 && nk.cont_uid != 6 && nk.cont_uid != 1 && nk.uid != 0x17B) rej = true;
            else if (sc.cnat_uid == 0x71 && (nk.cont_uid == 3 || nk.cont_uid == 4)) rej = true;
            // NOTE: sc.cnat_uid == 0x186 && pcont_uid == 3 is age-dependent (<21), NEVER rejected here!
            else if (sc.cnat_uid == 0x17B) {
                if (nk.cont_uid == 3 || nk.uid == 0x186) rej = true;
                else if (nk.reg_uid == 0x0D && nk.uid != 0x31C && nk.uid != 0x314) rej = true;
                else if (nk.reg_uid == 0x0B || nk.reg_uid == 0x0E || nk.reg_uid == 5) rej = true;
            }
        }
        if (rej) out_bits[k >> 6] |= (1ull << (k & 63));
    }
}

static inline bool perf_bkt_is_special_forgn_nat(const uint8_t* nat) {
    if (!nat) return false;
    const int32_t u = perf_get_uid_fast_v51(nat);
    return (u == 0x314 || u == 0x317 || u == 0x2F6);
}

static inline bool perf_bkt_build_forgn_person_bits_v56(
    const AiBucketFlatIndexV56* idx,
    const uint8_t* team0_nat1, const uint8_t* team0_nat2, int32_t team0_cuid,
    uint64_t out_bits[8])
{
    memset(out_bits, 0, sizeof(uint64_t) * 8u);
    const bool use_n1 = (team0_cuid != 0x210B9 && team0_cuid != 0x55DBCD && team0_nat1 != nullptr);
    const bool use_n2 = (team0_nat2 != nullptr && team0_nat2 != team0_nat1);
    if ((use_n1 && perf_bkt_is_special_forgn_nat(team0_nat1)) ||
        (use_n2 && perf_bkt_is_special_forgn_nat(team0_nat2))) {
        return false; // special citizenship/residency rules -> skip foreign pre-reject
    }
    const int32_t ncnt = idx->nat_count;
    for (int32_t k = 0; k < ncnt; ++k) {
        const uint8_t* pnat = idx->nats[k].pnat;
        uint8_t is_f = 1u;
        if (use_n1 && perf_nation_is_foreign_core_v52(team0_nat1, pnat, 1u) == 0u) is_f = 0u;
        if (is_f && use_n2 && perf_nation_is_foreign_core_v52(team0_nat2, pnat, 1u) == 0u) is_f = 0u;
        if (is_f) out_bits[k >> 6] |= (1ull << (k & 63));
    }
    return true;
}

// v57A: Populate / validate 1-entry MRU query cache (eliminates 99.9% of redundant per-reentry nation/trophy loops!)
template <typename TeamGetNatFn, typename TeamGetNat2Fn>
static inline AiQueryCacheV57& perf_bkt_ensure_query_cache_v57(
    AiBucketFlatIndexV56* bkt_idx, AiQueryCacheV57& q,
    const uint8_t* search_tm, const uint8_t* sclub,
    uint8_t no_forgn, bool exact_margins,
    uintptr_t fast_tiny_at_va,
    TeamGetNatFn get_team_nat, TeamGetNat2Fn get_team_nat2,
    uint64_t* stat_qhits)
{
    bool hit = (q.valid && q.gen == bkt_idx->build_gen &&
                q.search_tm == search_tm && q.sclub == sclub &&
                q.no_forgn == no_forgn && q.exact_margins == exact_margins);
    if (__builtin_expect(hit, 1)) {
        if (q.hc.valid) {
            if (*reinterpret_cast<const int8_t*>(sclub + 0x6C) != q.sclub_tcnt ||
                *reinterpret_cast<const int8_t*>(sclub + 0x114) != q.sclub_acnt ||
                (q.hc.team0 && *reinterpret_cast<const int16_t*>(q.hc.team0 + 0x6C) != q.hc.t0_rep)) {
                hit = false;
            }
        }
        if (__builtin_expect(hit, 1)) {
            if (stat_qhits) ++(*stat_qhits);
            return q;
        }
    }

    q.valid         = true;
    q.gen           = bkt_idx->build_gen;
    q.search_tm     = search_tm;
    q.sclub         = sclub;
    q.no_forgn      = no_forgn;
    q.exact_margins = exact_margins;
    q.sclub_tcnt    = 0;
    q.sclub_acnt    = 0;
    q.sc            = perf_hoist_search_team_v52(search_tm, get_team_nat);
    q.hc            = HoistedClubInterestV54{};
    q.has_nat_rej_cs        = false;
    q.hc_person_forgn_ok    = false;
    q.forgn_never_wanted    = false;
    q.forgn_never_wanted_fa = false;
    q.has_forgn_rep_cap     = false;
    q.hc_club_uid           = 0;
    q.rep_m                 = exact_margins ? 0 : 300;
    q.cap_m                 = exact_margins ? 0 : 500;
    q.cap_step_m            = exact_margins ? 0 : 20;
    q.max_dom_rep_150       = 32767;
    q.max_dom_rep_135       = 32767;
    q.max_dom_fa_150        = 32767;
    q.max_dom_fa_135        = 32767;
    q.max_forgn_125         = 65535;
    q.max_forgn_115         = 65535;
    q.max_forgn_100         = 65535;
    q.forgn_min_rw          = 1000 - q.rep_m;

    if (!q.sc.valid) return q;

    q.has_nat_rej_cs = q.sc.has_special;
    if (__builtin_expect(q.has_nat_rej_cs, 0)) {
        perf_bkt_build_nat_reject_cs_v56(bkt_idx, q.sc, q.nat_rej_cs);
    }

    q.hc = perf_hoist_club_interest_v54(sclub, fast_tiny_at_va, get_team_nat, get_team_nat2);
    if (__builtin_expect(q.hc.valid, 1)) {
        q.sclub_tcnt  = *reinterpret_cast<const int8_t*>(sclub + 0x6C);
        q.sclub_acnt  = *reinterpret_cast<const int8_t*>(sclub + 0x114);
        q.hc_club_uid = perf_get_uid_fast_v51(q.hc.club);
        memset(q.nat_forgn_cnat, 0, sizeof(q.nat_forgn_cnat));
        memset(q.nat_forgn_p,    0, sizeof(q.nat_forgn_p));

        const int32_t ncnt = bkt_idx->nat_count;
        for (int32_t k = 0; k < ncnt; ++k) {
            if (perf_nation_is_foreign_core_v52(q.hc.club_nat, bkt_idx->nats[k].pnat, 1u) != 0u) {
                q.nat_forgn_cnat[k >> 6] |= (1ull << (k & 63));
            }
        }
        if (q.hc.team0 == nullptr) {
            q.hc_person_forgn_ok = true; // nat_forgn_p stays all-zero
        } else if (q.hc.team0_nat1 == q.hc.club_nat &&
                   (q.hc.team0_nat2 == nullptr || q.hc.team0_nat2 == q.hc.team0_nat1) &&
                   q.hc.team0_cuid != 0x210B9 && q.hc.team0_cuid != 0x55DBCD &&
                   !perf_bkt_is_special_forgn_nat(q.hc.team0_nat1)) {
            memcpy(q.nat_forgn_p, q.nat_forgn_cnat, sizeof(q.nat_forgn_p));
            q.hc_person_forgn_ok = true;
        } else {
            q.hc_person_forgn_ok = perf_bkt_build_forgn_person_bits_v56(
                bkt_idx, q.hc.team0_nat1, q.hc.team0_nat2, q.hc.team0_cuid, q.nat_forgn_p);
        }

        // Loop #2 domestic upper bound (owner_club always non-null -> max bonus +0x5DC listed)
        const int32_t dom_base = static_cast<int32_t>(q.hc.dom_adj_rep) + 0x5DC;
        q.max_dom_rep_150 = static_cast<int32_t>(static_cast<double>(dom_base) * 1.5)  + q.rep_m + 2;
        q.max_dom_rep_135 = static_cast<int32_t>(static_cast<double>(dom_base) * 1.35) + q.rep_m + 2;

        // Loop #1 domestic upper bound (may be free agent -> max bonus +0xBB8)
        const int32_t dom_fa_base = static_cast<int32_t>(q.hc.dom_adj_rep) + 0xBB8;
        q.max_dom_fa_150 = static_cast<int32_t>(static_cast<double>(dom_fa_base) * 1.5)  + q.rep_m + 2;
        q.max_dom_fa_135 = static_cast<int32_t>(static_cast<double>(dom_fa_base) * 1.35) + q.rep_m + 2;

        // Foreign upper bounds (Loop #2 +0x5DC listed; Loop #1 FA +0xBB8)
        int32_t ebp_raw = (q.hc.t0_rep > 0) ? static_cast<int32_t>(q.hc.t0_rep) : 0;
        if (q.hc.club[0xEA] != 1u)     ebp_raw = static_cast<int32_t>(static_cast<double>(ebp_raw) * 0.65);
        if (q.hc.club_nat[0xE4] != 1u) ebp_raw = static_cast<int32_t>(static_cast<double>(ebp_raw) * 0.5);
        const int32_t ebp_max = ebp_raw + 0x5DC;
        if (ebp_max < 0xABE) {
            q.forgn_never_wanted = true;
        } else if (ebp_max <= 0x1770) {
            q.has_forgn_rep_cap = true;
            q.max_forgn_125 = static_cast<int32_t>(static_cast<double>(ebp_max * 2) * 1.25) + 2 * q.rep_m + 2;
            q.max_forgn_115 = static_cast<int32_t>(static_cast<double>(ebp_max * 2) * 1.15) + 2 * q.rep_m + 2;
            q.max_forgn_100 = (ebp_max * 2) + 2 * q.rep_m + 2;
        }
        if ((ebp_raw + 0xBB8) < 0xABE) {
            q.forgn_never_wanted_fa = true;
        }
    }
    return q;
}

// v56/v57A Loop #1 with L3 Flat Bucket Index + MRU query cache + 4-wide SSE2 pos15_mask + pre-RNG L3 filters
template <typename TeamGetNatFn, typename TeamGetNat2Fn, typename PersonGetAgeFn,
          typename PersonGetRepFn, typename PlaysPosFn>
static inline void* perf_ai_loop1_find_next_core_v56(
    uint8_t* frame, AiBucketFlatIndexV56* bkt_idx,
    uintptr_t fast_step_at_va, uintptr_t fast_tiny_at_va,
    TeamGetNatFn get_team_nat, TeamGetNat2Fn get_team_nat2,
    PersonGetAgeFn get_age, PersonGetRepFn get_rep,
    PlaysPosFn fallback_plays_pos,
    uint64_t* stat_skips, uint64_t* stat_bkt_skips,
    bool exact_margins = false, bool enable_l1_post_filter = false,
    uint64_t* stat_qhits = nullptr)
{
    int32_t* cur_ptr        = *reinterpret_cast<int32_t**>(frame + 0x7C);
    int32_t  cur_i          = *reinterpret_cast<int32_t*>(frame + 0x68);
    const int32_t count     = *reinterpret_cast<const int32_t*>(frame + 0xAC);
    int32_t rem             = count - cur_i;

    const int32_t bkt_id = perf_bkt_find_slice_v56(bkt_idx, cur_ptr, rem);
    if (__builtin_expect(bkt_id < 0, 0)) {
        return perf_ai_loop1_find_next_core_v52(
            frame, fast_step_at_va, fast_tiny_at_va,
            get_team_nat, get_age, get_rep, fallback_plays_pos, stat_skips);
    }

    const uint8_t* db        = *reinterpret_cast<const uint8_t* const*>(frame + 0x8C);
    const uint8_t* search_tm = *reinterpret_cast<const uint8_t* const*>(frame + 0xD8);
    const uint32_t pos_mask  = *reinterpret_cast<const uint32_t*>(frame + 0x70);
    const uint8_t* sclub     = *reinterpret_cast<const uint8_t* const*>(frame + 0x1C);
    const uint8_t  no_forgn  = *reinterpret_cast<const uint8_t*>(frame + 0xF0);
    const uint8_t  search_md = *reinterpret_cast<const uint8_t*>(frame + 0x74);

    StepArray* arr = *reinterpret_cast<StepArray* const*>(db + 4);
    const int32_t arr_cnt = arr->count;
    void** const arr_data = arr->data;
    const bool arr_direct = (arr_data != nullptr && arr->vtable != nullptr &&
                             reinterpret_cast<uintptr_t>(arr->vtable[10]) == fast_step_at_va);

    const AiQueryCacheV57& q = perf_bkt_ensure_query_cache_v57(
        bkt_idx, bkt_idx->l1_qcache, search_tm, sclub, no_forgn, exact_margins,
        fast_tiny_at_va, get_team_nat, get_team_nat2, stat_qhits);
    if (__builtin_expect(!q.sc.valid, 0)) {
        if (rem > 0) {
            if (stat_skips) *stat_skips += static_cast<uint64_t>(rem);
            cur_ptr += rem;
            cur_i    = count;
        }
        *reinterpret_cast<int32_t**>(frame + 0x7C) = cur_ptr;
        *reinterpret_cast<int32_t*>(frame + 0x68)  = cur_i;
        return nullptr;
    }

    const BucketSliceV56& sl = bkt_idx->buckets[bkt_id];
    const uint32_t*            b_masks   = sl.pos_masks;
    const BucketPlayerFlatV56* b_entries = sl.entries;
    int32_t off = static_cast<int32_t>(cur_ptr - sl.orig_base);

    const uint32_t pos_q = perf_pos_mask_to_query_v56(pos_mask);
    const __m128i  vq    = _mm_set1_epi32(static_cast<int32_t>(pos_q));
    const __m128i  vzero = _mm_setzero_si128();
    const bool can_skip_pdata = ((pos_mask & 0x0002u) == 0u || (pos_mask & 0x0F80u) == 0u);
    const bool can_rej_forgn  = (no_forgn != 0u && q.hc.valid && q.hc_person_forgn_ok);
    const uint8_t l1_exact_rej_mask = enable_l1_post_filter
        ? static_cast<uint8_t>(BPF_FLAG_RECENT_JOIN_L1 | BPF_FLAG_UNAVAILABLE)
        : static_cast<uint8_t>(BPF_FLAG_UNAVAILABLE);

    uint32_t local_skips = 0u, local_bkt_skips = 0u;
    int32_t fetched = 0;
    using VoidNoArgFn = void*   (__thiscall*)(const void*);
    using ByteNoArgFn = uint8_t (__thiscall*)(const void*);

    while (rem > 0) {
        // 4-wide SSE2 position eligibility scan over L2/L3 contiguous uint32_t pos_masks!
        while (rem >= 4) {
            const __m128i pm = _mm_loadu_si128(reinterpret_cast<const __m128i*>(b_masks + off));
            const int zmask  = _mm_movemask_epi8(_mm_cmpeq_epi32(_mm_and_si128(pm, vq), vzero));
            if (zmask == 0xFFFF) {
                off += 4; cur_ptr += 4; rem -= 4; local_bkt_skips += 4u;
                continue;
            }
            const uint32_t hit4 = (~static_cast<uint32_t>(zmask)) & 0x1111u;
            if ((hit4 & 0x0001u) == 0u) {
                int32_t adv = (hit4 & 0x0010u) ? 1 : ((hit4 & 0x0100u) ? 2 : 3);
                off += adv; cur_ptr += adv; rem -= adv; local_bkt_skips += static_cast<uint32_t>(adv);
            }
            break;
        }
        if (rem <= 0) break;
        if (rem < 4 && (b_masks[off] & pos_q) == 0u) {
            ++off; ++cur_ptr; --rem; ++local_bkt_skips;
            continue;
        }

        // L3 flat-entry filter (zero PERSON* DRAM dereference on rejects!)
        const BucketPlayerFlatV56& e = b_entries[off];
        const bool is_std_flat = ((e.flags & BPF_FLAG_FALLBACK) == 0u);
        if (__builtin_expect(is_std_flat, 1)) {
            if (exact_margins && (e.flags & l1_exact_rej_mask) != 0u) {
                ++off; ++cur_ptr; --rem; ++local_bkt_skips;
                continue;
            }
            const uint16_t slot = e.pnat_slot;
            if (__builtin_expect(q.has_nat_rej_cs, 0)) {
                if ((q.nat_rej_cs[slot >> 6] >> (slot & 63u)) & 1ull) {
                    ++off; ++cur_ptr; --rem; ++local_bkt_skips;
                    continue;
                }
            }
            // Requirement #1: NEVER reject dual-nationality players by primary pnat!
            if ((e.flags & BPF_FLAG_HAS_DUAL_NAT) == 0u) {
                if (can_rej_forgn && ((q.nat_forgn_p[slot >> 6] >> (slot & 63u)) & 1ull) != 0ull) {
                    ++off; ++cur_ptr; --rem; ++local_bkt_skips;
                    continue;
                }
                // v57A: Zero-RNG domestic & high-rep foreign post-0x00417CEF L3 pre-filter!
                // Domestic (!is_f_p) bypasses rng(50) at 0x00417E52; rep_home > 7000 bypasses rng(50) at 0x00417DDA!
                if (enable_l1_post_filter && q.hc.valid && q.hc_person_forgn_ok) {
                    const bool is_f_p  = (((q.nat_forgn_p[slot >> 6] >> (slot & 63u)) & 1ull) != 0ull);
                    const bool is_f_cn = (((q.nat_forgn_cnat[slot >> 6] >> (slot & 63u)) & 1ull) != 0ull);
                    if (!is_f_p) {
                        if (search_md == 5u && (e.flags & (BPF_FLAG_AGE_24_29 | BPF_FLAG_AGE_30_PLUS)) != 0u) {
                            ++off; ++cur_ptr; --rem; ++local_bkt_skips;
                            continue;
                        }
                        if (!is_f_cn) {
                            const int32_t dom_cap = (e.flags & BPF_FLAG_AGE_24_29) ? q.max_dom_fa_150 : q.max_dom_fa_135;
                            if (static_cast<int32_t>(e.rep_home) > dom_cap) {
                                ++off; ++cur_ptr; --rem; ++local_bkt_skips;
                                continue;
                            }
                        }
                    } else if (q.forgn_never_wanted_fa && is_f_cn &&
                               static_cast<int32_t>(e.rep_home) > (7000 + q.rep_m)) {
                        ++off; ++cur_ptr; --rem; ++local_bkt_skips;
                        continue;
                    }
                }
            }
        }

        // Surviving candidate -> exact full live check (bit-exact with v52/vanilla!)
        if (g_season_judge && arr_direct) perf_fetch_ahead_v60(b_masks, pos_q, cur_ptr, off, rem, arr_data, arr_cnt, &fetched);
        const int32_t idx = *cur_ptr;
        if (idx >= arr_cnt) { ++off; ++cur_ptr; --rem; ++local_skips; continue; }
        const uint8_t* person = nullptr;
        if (__builtin_expect(arr_direct, 1)) {
            if (idx < 0) { ++off; ++cur_ptr; --rem; ++local_skips; continue; }
            person = reinterpret_cast<const uint8_t*>(arr_data[idx]);
        } else {
            person = reinterpret_cast<const uint8_t*>(reinterpret_cast<AtElemFn>(arr->vtable[10])(arr, idx));
        }
        if (!person) { ++off; ++cur_ptr; --rem; ++local_skips; continue; }

        const uintptr_t pvt = *reinterpret_cast<const uintptr_t*>(person);
        if (__builtin_expect(pvt == VA_VT_ACTUAL_PLAYER_PERSON || pvt == VA_VT_ACTUAL_PLAYER_AND_NP_PERS, 1)) {
            const int32_t vtordisp = *reinterpret_cast<const int32_t*>(person - 4);
            const uint8_t* p       = person - vtordisp + 0x100;
            if (((p[-0x88] | p[-0x98]) & 0xFEu) != 0u) { ++off; ++cur_ptr; --rem; ++local_skips; continue; }
            const uint8_t* player  = (pvt == VA_VT_ACTUAL_PLAYER_PERSON) ? (p - 0x1CC) : (p - 0x214);
            if (!(is_std_flat && can_skip_pdata)) {
                const uint8_t* pdata = *reinterpret_cast<const uint8_t* const*>(player + 0xAC);
                if (__builtin_expect(pdata != nullptr, 1)) {
                    if (!perf_player_plays_position_core_v51(reinterpret_cast<const int8_t*>(pdata + 0x1C), pos_mask, 15)) {
                        ++off; ++cur_ptr; --rem; ++local_skips; continue;
                    }
                } else {
                    if (!fallback_plays_pos(const_cast<uint8_t*>(player), pos_mask, 15)) { ++off; ++cur_ptr; --rem; ++local_skips; continue; }
                }
            }
            if (is_std_flat) {
                const BucketNatInfoV56& ni = bkt_idx->nats[e.pnat_slot];
                if (__builtin_expect(q.sc.cnat_uid == 0x186 && ni.cont_uid == 3, 0)) {
                    if (get_age(person) < 0x15) { ++off; ++cur_ptr; --rem; ++local_skips; continue; }
                }
                if (__builtin_expect(q.sc.creg_uid != 0x0E && ni.reg_uid == 0x0E, 0)) {
                    const int32_t pid = *reinterpret_cast<const int32_t*>(person + 0x18);
                    if ((pid % 50) != 0 && get_rep(person) < 0x1676) { ++off; ++cur_ptr; --rem; ++local_skips; continue; }
                }
            } else {
                const uint8_t* pnat = *reinterpret_cast<const uint8_t* const*>(p - 0xAC);
                if (!perf_can_sign_hoisted_flag1_v52(person, pnat, q.sc, get_age, get_rep)) { ++off; ++cur_ptr; --rem; ++local_skips; continue; }
            }
            if (g_season_judge && g_season_judge({ frame, person, p, player, &e, bkt_idx, &q })) { ++off; ++cur_ptr; --rem; ++local_skips; continue; }
            void* club_team = perf_person_get_club_team_core_v50(p, fast_tiny_at_va);
            if (club_team == search_tm) { ++off; ++cur_ptr; --rem; ++local_skips; continue; }
            const uint8_t* ctb = reinterpret_cast<const uint8_t*>(club_team);
            void* club = (ctb && ctb[0x40] == 0u) ? *reinterpret_cast<void* const*>(ctb + 0x38) : nullptr;

            *reinterpret_cast<const uint8_t**>(frame + 0x14) = person;
            *reinterpret_cast<uint8_t*>(frame + 0x13)        = 0u;
            *reinterpret_cast<void**>(frame + 0x50)          = club_team;
            *reinterpret_cast<void**>(frame + 0x40)          = club;
            *reinterpret_cast<int32_t**>(frame + 0x7C)       = cur_ptr;
            *reinterpret_cast<int32_t*>(frame + 0x68)        = count - rem;
            if (stat_skips)     *stat_skips     += static_cast<uint64_t>(local_skips + local_bkt_skips);
            if (stat_bkt_skips) *stat_bkt_skips += static_cast<uint64_t>(local_bkt_skips);
            return const_cast<uint8_t*>(player);
        }

        // Exact virtual fallback for non-standard PERSON subclass
        void** vt = reinterpret_cast<void**>(pvt);
        void* club_team = reinterpret_cast<VoidNoArgFn>(vt[0x164 / 4])(person);
        if (club_team == search_tm) { ++off; ++cur_ptr; --rem; ++local_skips; continue; }
        const uint8_t* player = reinterpret_cast<const uint8_t*>(reinterpret_cast<VoidNoArgFn>(vt[0x278 / 4])(person));
        if (!player) { ++off; ++cur_ptr; --rem; ++local_skips; continue; }
        const int32_t* vb = *reinterpret_cast<const int32_t* const*>(player + 4);
        const uint8_t* p2 = player + 4 + vb[1];
        void** p2_vt = *reinterpret_cast<void** const*>(p2);
        if ((reinterpret_cast<ByteNoArgFn>(p2_vt[0xF8 / 4])(p2) & 0xFEu) != 0u) { ++off; ++cur_ptr; --rem; ++local_skips; continue; }
        if ((reinterpret_cast<ByteNoArgFn>(p2_vt[0xE4 / 4])(p2) & 0xFEu) != 0u) { ++off; ++cur_ptr; --rem; ++local_skips; continue; }
        if (!fallback_plays_pos(const_cast<uint8_t*>(player), pos_mask, 15)) { ++off; ++cur_ptr; --rem; ++local_skips; continue; }
        const uint8_t* pnat = reinterpret_cast<const uint8_t*>(reinterpret_cast<VoidNoArgFn>(vt[0xB0 / 4])(person));
        if (!perf_can_sign_hoisted_flag1_v52(person, pnat, q.sc, get_age, get_rep)) { ++off; ++cur_ptr; --rem; ++local_skips; continue; }
        const uint8_t* ctb = reinterpret_cast<const uint8_t*>(club_team);
        void* club = (ctb && ctb[0x40] == 0u) ? *reinterpret_cast<void* const*>(ctb + 0x38) : nullptr;

        *reinterpret_cast<const uint8_t**>(frame + 0x14) = person;
        *reinterpret_cast<uint8_t*>(frame + 0x13)        = 0u;
        *reinterpret_cast<void**>(frame + 0x50)          = club_team;
        *reinterpret_cast<void**>(frame + 0x40)          = club;
        *reinterpret_cast<int32_t**>(frame + 0x7C)       = cur_ptr;
        *reinterpret_cast<int32_t*>(frame + 0x68)        = count - rem;
        if (stat_skips)     *stat_skips     += static_cast<uint64_t>(local_skips + local_bkt_skips);
        if (stat_bkt_skips) *stat_bkt_skips += static_cast<uint64_t>(local_bkt_skips);
        return const_cast<uint8_t*>(player);
    }

    *reinterpret_cast<int32_t**>(frame + 0x7C) = cur_ptr;
    *reinterpret_cast<int32_t*>(frame + 0x68)  = count - rem;
    if (stat_skips)     *stat_skips     += static_cast<uint64_t>(local_skips + local_bkt_skips);
    if (stat_bkt_skips) *stat_bkt_skips += static_cast<uint64_t>(local_bkt_skips);
    return nullptr;
}

// v56/v57A Loop #2 with L3 Flat Bucket Index + MRU query cache + 4-wide SSE2 pos15_mask + dual-nat-safe & conservative rep/cap bounds
template <typename TeamGetNatFn, typename TeamGetNat2Fn, typename PersonGetAgeFn, typename PersonGetRepFn,
          typename PlaysPosFn, typename IsListedFn, typename Vt68Fn, typename OrigNatFn>
static inline void* perf_ai_loop2_find_next_core_v56(
    uint8_t* frame, const uint8_t* cur_date, AiBucketFlatIndexV56* bkt_idx, bool exact_margins,
    uintptr_t fast_step_at_va, uintptr_t fast_tiny_at_va,
    TeamGetNatFn get_team_nat, TeamGetNat2Fn get_team_nat2, PersonGetAgeFn get_age, PersonGetRepFn get_rep,
    PlaysPosFn fallback_plays_pos, IsListedFn is_listed_fn, Vt68Fn get_vt68, OrigNatFn orig_nat_fb,
    uint64_t* stat_skips, uint64_t* stat_club_skips, uint64_t* stat_bkt_skips,
    uint64_t* stat_qhits = nullptr, void** out_verified_cct = nullptr)
{
    if (out_verified_cct) *out_verified_cct = nullptr;
    int32_t* cur_ptr    = *reinterpret_cast<int32_t**>(frame + 0x30);
    int32_t  remaining  = *reinterpret_cast<int32_t*>(frame + 0x38);

    const int32_t bkt_id = perf_bkt_find_slice_v56(bkt_idx, cur_ptr, remaining);
    if (__builtin_expect(bkt_id < 0, 0)) {
        return perf_ai_loop2_find_next_core_v54(
            frame, cur_date, fast_step_at_va, fast_tiny_at_va,
            get_team_nat, get_team_nat2, get_age, get_rep,
            fallback_plays_pos, is_listed_fn, get_vt68, orig_nat_fb,
            stat_skips, stat_club_skips, out_verified_cct);
    }

    const uint8_t* db        = *reinterpret_cast<const uint8_t* const*>(frame + 0x40);
    const uint32_t pos_mask  = *reinterpret_cast<const uint32_t*>(frame + 0x34);
    const uint8_t* search_tm = *reinterpret_cast<const uint8_t* const*>(frame + 0x94);
    const uint8_t* sclub     = *reinterpret_cast<const uint8_t* const*>(frame + 0x18);
    const uint8_t  no_forgn  = *reinterpret_cast<const uint8_t*>(frame + 0xA8);

    StepArray* arr = *reinterpret_cast<StepArray* const*>(db + 4);
    const int32_t arr_cnt = arr->count;
    void** const arr_data = arr->data;
    const bool arr_direct = (arr_data != nullptr && arr->vtable != nullptr &&
                             reinterpret_cast<uintptr_t>(arr->vtable[10]) == fast_step_at_va);

    const AiQueryCacheV57& q = perf_bkt_ensure_query_cache_v57(
        bkt_idx, bkt_idx->l2_qcache, search_tm, sclub, no_forgn, exact_margins,
        fast_tiny_at_va, get_team_nat, get_team_nat2, stat_qhits);
    if (__builtin_expect(!q.sc.valid, 0)) {
        if (remaining > 0) {
            if (stat_skips) *stat_skips += static_cast<uint64_t>(remaining);
            cur_ptr  += remaining;
            remaining = 0;
        }
        *reinterpret_cast<int32_t**>(frame + 0x30) = cur_ptr;
        *reinterpret_cast<int32_t*>(frame + 0x38)  = remaining;
        return nullptr;
    }

    const BucketSliceV56& sl = bkt_idx->buckets[bkt_id];
    const uint32_t*            b_masks   = sl.pos_masks;
    const BucketPlayerFlatV56* b_entries = sl.entries;
    int32_t off = static_cast<int32_t>(cur_ptr - sl.orig_base);

    const uint32_t pos_q = perf_pos_mask_to_query_v56(pos_mask);
    const __m128i  vq    = _mm_set1_epi32(static_cast<int32_t>(pos_q));
    const __m128i  vzero = _mm_setzero_si128();
    const bool can_skip_pdata = ((pos_mask & 0x0002u) == 0u || (pos_mask & 0x0F80u) == 0u);

    uint32_t local_skips = 0u, local_cskips = 0u, local_bkt_skips = 0u;
    int32_t fetched = 0;
    using VoidNoArgFn = void*   (__thiscall*)(const void*);
    using ByteNoArgFn = uint8_t (__thiscall*)(const void*);

    while (remaining > 0) {
        // 4-wide SSE2 position eligibility scan over L2/L3 contiguous uint32_t pos_masks!
        while (remaining >= 4) {
            const __m128i pm = _mm_loadu_si128(reinterpret_cast<const __m128i*>(b_masks + off));
            const int zmask  = _mm_movemask_epi8(_mm_cmpeq_epi32(_mm_and_si128(pm, vq), vzero));
            if (zmask == 0xFFFF) {
                off += 4; cur_ptr += 4; remaining -= 4; local_bkt_skips += 4u;
                continue;
            }
            const uint32_t hit4 = (~static_cast<uint32_t>(zmask)) & 0x1111u;
            if ((hit4 & 0x0001u) == 0u) {
                int32_t adv = (hit4 & 0x0010u) ? 1 : ((hit4 & 0x0100u) ? 2 : 3);
                off += adv; cur_ptr += adv; remaining -= adv; local_bkt_skips += static_cast<uint32_t>(adv);
            }
            break;
        }
        if (remaining <= 0) break;
        if (remaining < 4 && (b_masks[off] & pos_q) == 0u) {
            ++off; ++cur_ptr; --remaining; ++local_bkt_skips;
            continue;
        }

        // L3 flat-entry filter (zero PERSON* DRAM chase for ~97-99% of pos-matches!)
        const BucketPlayerFlatV56& e = b_entries[off];
        const bool is_std_flat = ((e.flags & BPF_FLAG_FALLBACK) == 0u);
        if (__builtin_expect(is_std_flat, 1)) {
            if (exact_margins && (e.flags & BPF_FLAG_UNAVAILABLE) != 0u) {
                ++off; ++cur_ptr; --remaining; ++local_bkt_skips;
                continue;
            }
            const uint16_t slot = e.pnat_slot;
            if (__builtin_expect(q.has_nat_rej_cs, 0)) {
                if ((q.nat_rej_cs[slot >> 6] >> (slot & 63u)) & 1ull) {
                    ++off; ++cur_ptr; --remaining; ++local_bkt_skips;
                    continue;
                }
            }
            // Requirement #1: players with dual citizenship (BPF_FLAG_HAS_DUAL_NAT) bypass ALL foreign-based rejects!
            if (__builtin_expect(q.hc.valid && (e.flags & BPF_FLAG_HAS_DUAL_NAT) == 0u, 1)) {
                const bool is_f_p  = q.hc_person_forgn_ok && (((q.nat_forgn_p[slot >> 6] >> (slot & 63u)) & 1ull) != 0ull);
                const bool is_f_cn = (((q.nat_forgn_cnat[slot >> 6] >> (slot & 63u)) & 1ull) != 0ull);

                // Reject A: no_forgn flag
                if (no_forgn != 0u && q.hc_person_forgn_ok && is_f_p) {
                    ++off; ++cur_ptr; --remaining; ++local_bkt_skips;
                    continue;
                }
                // Reject B: wants_player_by_rep upper bound (with exact current-date age bracket!)
                if (!is_f_cn) {
                    const int32_t dom_cap = (e.flags & BPF_FLAG_AGE_24_29) ? q.max_dom_rep_150 : q.max_dom_rep_135;
                    if (static_cast<int32_t>(e.rep_home) > dom_cap) {
                        ++off; ++cur_ptr; --remaining; ++local_bkt_skips;
                        continue;
                    }
                } else {
                    if (q.forgn_never_wanted) {
                        ++off; ++cur_ptr; --remaining; ++local_bkt_skips;
                        continue;
                    }
                    if (q.has_forgn_rep_cap) {
                        const int32_t fgn_cap = (e.flags & BPF_FLAG_AGE_24_29) ? q.max_forgn_125
                            : ((e.flags & BPF_FLAG_AGE_30_PLUS) ? q.max_forgn_115 : q.max_forgn_100);
                        if ((static_cast<int32_t>(e.rep_home) + static_cast<int32_t>(e.rep_world)) > fgn_cap) {
                            ++off; ++cur_ptr; --remaining; ++local_bkt_skips;
                            continue;
                        }
                    }
                }
                // Reject C: wants_person_interest lower bound (never reject own club players; skip if special_forgn)
                if (q.hc_person_forgn_ok && e.owner_club_uid != q.hc_club_uid) {
                    if (is_f_p) {
                        if (static_cast<int32_t>(e.rep_world) < q.forgn_min_rw) {
                            ++off; ++cur_ptr; --remaining; ++local_bkt_skips;
                            continue;
                        }
                        int32_t cb = q.cap_m;
                        if (e.caps > 0) {
                            int32_t cf = (e.caps > 20) ? 9 : ((e.caps > 5) ? static_cast<int32_t>(static_cast<double>(e.caps - 5) * 0.25 + 5.0) : static_cast<int32_t>(e.caps));
                            if (!exact_margins && cf < 9) ++cf;
                            cb = (bkt_idx->nats[slot].cap_step + q.cap_step_m) * cf;
                        }
                        const int32_t thr = q.hc.base_other - cb;
                        if ((static_cast<int32_t>(e.rep_world) + q.rep_m) * 3 < thr * 2 - 2) {
                            ++off; ++cur_ptr; --remaining; ++local_bkt_skips;
                            continue;
                        }
                    } else {
                        int32_t cb = q.cap_m;
                        if (e.caps > 0) {
                            int32_t cf = (e.caps > 20) ? 9 : ((e.caps > 5) ? static_cast<int32_t>(static_cast<double>(e.caps - 5) * 0.25 + 5.0) : static_cast<int32_t>(e.caps));
                            if (!exact_margins && cf < 9) ++cf;
                            cb = (bkt_idx->nats[slot].cap_step + q.cap_step_m) * cf;
                        }
                        const int32_t thr = q.hc.base_other - cb;
                        // Max int8_t squad_status * 10 = 127 * 10 = 1270
                        if ((static_cast<int32_t>(e.rep_home) + 1270 + q.rep_m) * 3 < thr * 2 - 2) {
                            ++off; ++cur_ptr; --remaining; ++local_bkt_skips;
                            continue;
                        }
                    }
                }
            }
        }

        // Surviving ~0.5%-1.5% candidate -> exact full live check (bit-exact with v54/vanilla!)
        if (g_season_judge && arr_direct) perf_fetch_ahead_v60(b_masks, pos_q, cur_ptr, off, remaining, arr_data, arr_cnt, &fetched);
        const int32_t idx = *cur_ptr;
        if (idx >= arr_cnt) { ++off; ++cur_ptr; --remaining; ++local_skips; continue; }
        const uint8_t* person = nullptr;
        if (__builtin_expect(arr_direct, 1)) {
            if (idx < 0) { ++off; ++cur_ptr; --remaining; ++local_skips; continue; }
            person = reinterpret_cast<const uint8_t*>(arr_data[idx]);
        } else {
            person = reinterpret_cast<const uint8_t*>(reinterpret_cast<AtElemFn>(arr->vtable[10])(arr, idx));
        }
        if (!person) { ++off; ++cur_ptr; --remaining; ++local_skips; continue; }

        const uintptr_t pvt = *reinterpret_cast<const uintptr_t*>(person);
        if (__builtin_expect(pvt == VA_VT_ACTUAL_PLAYER_PERSON || pvt == VA_VT_ACTUAL_PLAYER_AND_NP_PERS, 1)) {
            const int32_t vtordisp = *reinterpret_cast<const int32_t*>(person - 4);
            const uint8_t* p       = person - vtordisp + 0x100;
            if (((p[-0x88] | p[-0x98]) & 0xFEu) != 0u) { ++off; ++cur_ptr; --remaining; ++local_skips; continue; }
            const uint8_t* owner_team = *reinterpret_cast<const uint8_t* const*>(p - 0x8C);
            if (!owner_team || owner_team[0x40] != 0u) { ++off; ++cur_ptr; --remaining; ++local_skips; continue; }
            const uint8_t* club = *reinterpret_cast<const uint8_t* const*>(owner_team + 0x38);
            if (!club) { ++off; ++cur_ptr; --remaining; ++local_skips; continue; }
            const uint8_t* player = (pvt == VA_VT_ACTUAL_PLAYER_PERSON) ? (p - 0x1CC) : (p - 0x214);
            if (!(is_std_flat && can_skip_pdata)) {
                const uint8_t* pdata = *reinterpret_cast<const uint8_t* const*>(player + 0xAC);
                if (__builtin_expect(pdata != nullptr, 1)) {
                    if (!perf_player_plays_position_core_v51(reinterpret_cast<const int8_t*>(pdata + 0x1C), pos_mask, 15)) {
                        ++off; ++cur_ptr; --remaining; ++local_skips; continue;
                    }
                } else {
                    if (!fallback_plays_pos(const_cast<uint8_t*>(player), pos_mask, 15)) { ++off; ++cur_ptr; --remaining; ++local_skips; continue; }
                }
            }
            if (is_std_flat) {
                const BucketNatInfoV56& ni = bkt_idx->nats[e.pnat_slot];
                if (__builtin_expect(q.sc.cnat_uid == 0x186 && ni.cont_uid == 3, 0)) {
                    if (get_age(person) < 0x15) { ++off; ++cur_ptr; --remaining; ++local_skips; continue; }
                }
                if (__builtin_expect(q.sc.creg_uid != 0x0E && ni.reg_uid == 0x0E, 0)) {
                    const int32_t pid = *reinterpret_cast<const int32_t*>(person + 0x18);
                    if ((pid % 50) != 0 && get_rep(person) < 0x1676) { ++off; ++cur_ptr; --remaining; ++local_skips; continue; }
                }
            } else {
                const uint8_t* pnat = *reinterpret_cast<const uint8_t* const*>(p - 0xAC);
                if (!perf_can_sign_hoisted_flag1_v52(person, pnat, q.sc, get_age, get_rep)) { ++off; ++cur_ptr; --remaining; ++local_skips; continue; }
            }
            void* team0 = perf_club_get_team_at_core_v51(club, 0u, fast_tiny_at_va);
            if (!team0) { ++off; ++cur_ptr; --remaining; ++local_skips; continue; }

            const uint8_t* verified_cct = nullptr;
            if (__builtin_expect(q.hc.valid, 1)) {
                if (perf_club_wants_player_by_switch_v60(q.hc, p, player, cur_date, get_team_nat, is_listed_fn) == 0u) {
                    ++off; ++cur_ptr; --remaining; ++local_cskips; continue;
                }
                uint8_t is_forgn = 0u;
                if (perf_club_wants_person_hoisted_core_v54(q.hc, person, p, player, fast_tiny_at_va, get_vt68, orig_nat_fb, &is_forgn) == 0u) {
                    ++off; ++cur_ptr; --remaining; ++local_cskips; continue;
                }
                if (no_forgn != 0u && is_forgn != 0u) {
                    ++off; ++cur_ptr; --remaining; ++local_cskips; continue;
                }
                const uint8_t* cct = reinterpret_cast<const uint8_t*>(perf_find_club_contract_core(p, fast_tiny_at_va));
                if (!cct || *reinterpret_cast<const void* const*>(cct + 8) == q.hc.club) {
                    ++off; ++cur_ptr; --remaining; ++local_cskips; continue;
                }
                verified_cct = cct;
            }

            if (out_verified_cct) *out_verified_cct = const_cast<uint8_t*>(verified_cct);
            *reinterpret_cast<const uint8_t**>(frame + 0x1C) = person;
            *reinterpret_cast<const uint8_t**>(frame + 0x58) = club;
            *reinterpret_cast<void**>(frame + 0x24)          = team0;
            *reinterpret_cast<int32_t**>(frame + 0x30)       = cur_ptr;
            *reinterpret_cast<int32_t*>(frame + 0x38)        = remaining;
            if (stat_skips)      *stat_skips      += static_cast<uint64_t>(local_skips + local_bkt_skips);
            if (stat_club_skips) *stat_club_skips += static_cast<uint64_t>(local_cskips);
            if (stat_bkt_skips)  *stat_bkt_skips  += static_cast<uint64_t>(local_bkt_skips);
            return const_cast<uint8_t*>(player);
        }

        // Exact virtual fallback for any non-standard PERSON subclass
        void** vt = reinterpret_cast<void**>(pvt);
        const uint8_t* club = reinterpret_cast<const uint8_t*>(reinterpret_cast<VoidNoArgFn>(vt[0xF4 / 4])(person));
        if (!club) { ++off; ++cur_ptr; --remaining; ++local_skips; continue; }
        void* team0 = perf_club_get_team_at_core_v51(club, 0u, fast_tiny_at_va);
        if (!team0) { ++off; ++cur_ptr; --remaining; ++local_skips; continue; }
        const uint8_t* player = reinterpret_cast<const uint8_t*>(reinterpret_cast<VoidNoArgFn>(vt[0x278 / 4])(person));
        if (!player) { ++off; ++cur_ptr; --remaining; ++local_skips; continue; }
        const int32_t* vb = *reinterpret_cast<const int32_t* const*>(player + 4);
        const uint8_t* p2 = player + 4 + vb[1];
        void** p2_vt = *reinterpret_cast<void** const*>(p2);
        if ((reinterpret_cast<ByteNoArgFn>(p2_vt[0xF8 / 4])(p2) & 0xFEu) != 0u) { ++off; ++cur_ptr; --remaining; ++local_skips; continue; }
        if ((reinterpret_cast<ByteNoArgFn>(p2_vt[0xE4 / 4])(p2) & 0xFEu) != 0u) { ++off; ++cur_ptr; --remaining; ++local_skips; continue; }
        if (!fallback_plays_pos(const_cast<uint8_t*>(player), pos_mask, 15)) { ++off; ++cur_ptr; --remaining; ++local_skips; continue; }
        const uint8_t* pnat = reinterpret_cast<const uint8_t*>(reinterpret_cast<VoidNoArgFn>(vt[0xB0 / 4])(person));
        if (!perf_can_sign_hoisted_flag1_v52(person, pnat, q.sc, get_age, get_rep)) { ++off; ++cur_ptr; --remaining; ++local_skips; continue; }

        *reinterpret_cast<const uint8_t**>(frame + 0x1C) = person;
        *reinterpret_cast<const uint8_t**>(frame + 0x58) = club;
        *reinterpret_cast<void**>(frame + 0x24)          = team0;
        *reinterpret_cast<int32_t**>(frame + 0x30)       = cur_ptr;
        *reinterpret_cast<int32_t*>(frame + 0x38)        = remaining;
        if (stat_skips)      *stat_skips      += static_cast<uint64_t>(local_skips + local_bkt_skips);
        if (stat_club_skips) *stat_club_skips += static_cast<uint64_t>(local_cskips);
        if (stat_bkt_skips)  *stat_bkt_skips  += static_cast<uint64_t>(local_bkt_skips);
        return const_cast<uint8_t*>(player);
    }

    *reinterpret_cast<int32_t**>(frame + 0x30) = cur_ptr;
    *reinterpret_cast<int32_t*>(frame + 0x38)  = remaining;
    if (stat_skips)      *stat_skips      += static_cast<uint64_t>(local_skips + local_bkt_skips);
    if (stat_club_skips) *stat_club_skips += static_cast<uint64_t>(local_cskips);
    if (stat_bkt_skips)  *stat_bkt_skips  += static_cast<uint64_t>(local_bkt_skips);
    return nullptr;
}

static struct StaffBucketFlatIndexV57* perf_staff_bucket_index_ensure_live(const StepArray* people_arr);

// Live TM (0x013304C0) bucket index ensure & lifecycle hooks
static inline AiBucketFlatIndexV56* perf_ai_bucket_index_ensure_live(const StepArray* people_arr) {
    if (!g_speedup_fast_ai_bucket_index || !people_arr || !people_arr->data || people_arr->count <= 0) {
        return nullptr;
    }
    const int32_t* const* tm_ptrs = *reinterpret_cast<const int32_t* const* const*>(0x01330514u); // TM + 0x54
    const int32_t*        tm_cnts =  reinterpret_cast<const int32_t*>(0x013304CCu);              // TM + 0x0C
    if (!tm_ptrs) return nullptr;
    const uint32_t cur_date_u32 = *reinterpret_cast<const uint32_t*>(0x014EAB34u + 4u);
    if (__builtin_expect(g_ai_bucket_idx.valid &&
                         g_ai_bucket_idx.tm_bucket_ptrs == tm_ptrs &&
                         g_ai_bucket_idx.people_arr     == people_arr &&
                         g_ai_bucket_idx.people_data    == people_arr->data &&
                         g_ai_bucket_idx.people_count   == people_arr->count &&
                         g_ai_bucket_idx.built_date_u32 == cur_date_u32, 1)) {
        return &g_ai_bucket_idx;
    }
    using DaysSinceLiveFn = int32_t (__thiscall*)(const void*, const void*);
    if (perf_bkt_build_v57(&g_ai_bucket_idx, tm_ptrs, tm_cnts, BPF_MAX_BUCKETS,
                           people_arr, VA_STEP_ARR_AT_FAST, 0x0049A540u, cur_date_u32,
                           true,
                           [](void* tm) -> void* { return hook_team_get_nation(tm); },
                           [](const void* dt_ptr) -> int32_t {
                               return reinterpret_cast<DaysSinceLiveFn>(0x00C56210u)(
                                   reinterpret_cast<const void*>(0x014EAB34u), dt_ptr);
                           },
                           &g_stat_bkt_builds)) {
        g_stat_bkt_entries = g_ai_bucket_idx.total_entries;
        return &g_ai_bucket_idx;
    }
    return nullptr;
}

using TmBuildBucketsFn = void (__thiscall*)(void* tm, uint32_t show_progress);
using TmFreeBucketsFn  = void (__thiscall*)(void* tm);
using TmInitNewGameFn  = void (__thiscall*)(void* tm, uint32_t flag);
static TmBuildBucketsFn g_orig_tm_build_buckets = nullptr;
static TmFreeBucketsFn  g_orig_tm_free_buckets  = nullptr;
static TmInitNewGameFn  g_orig_tm_init_new_game = nullptr;

static void __fastcall hook_tm_build_buckets(void* tm, void* /*edx*/, uint32_t show_progress) {
    perf_ai_bucket_index_invalidate(false);
    if (g_orig_tm_build_buckets) g_orig_tm_build_buckets(tm, show_progress);
    if ((g_speedup_fast_ai_bucket_index || g_speedup_fast_staff_bucket_index) &&
        tm == reinterpret_cast<void*>(0x013304C0u)) {
        const uint8_t* db = *reinterpret_cast<const uint8_t* const*>(0x014EAA54u);
        if (db) {
            const StepArray* arr = *reinterpret_cast<const StepArray* const*>(db + 4);
            if (arr) {
                if (g_speedup_fast_ai_bucket_index)    perf_ai_bucket_index_ensure_live(arr);
                if (g_speedup_fast_staff_bucket_index) perf_staff_bucket_index_ensure_live(arr);
            }
        }
    }
}

static void __fastcall hook_tm_free_buckets(void* tm, void* /*edx*/) {
    perf_ai_bucket_index_invalidate(true);
    if (g_orig_tm_free_buckets) g_orig_tm_free_buckets(tm);
}

static void __fastcall hook_tm_init_new_game(void* tm, void* /*edx*/, uint32_t flag) {
    g_in_new_game_preseason = true;
    if (g_orig_tm_init_new_game) g_orig_tm_init_new_game(tm, flag);
    g_in_new_game_preseason = false;
}

static void* __cdecl perf_ai_loop1_find_next_live_v56(uint8_t* frame) {
    if (g_season_enter) g_season_enter(frame);
    if (!g_speedup_fast_ai_bucket_index) {
        return perf_ai_loop1_find_next_live(frame);
    }
    const uint8_t* db = *reinterpret_cast<const uint8_t* const*>(frame + 0x8C);
    const StepArray* arr = db ? *reinterpret_cast<const StepArray* const*>(db + 4) : nullptr;
    AiBucketFlatIndexV56* idx = perf_ai_bucket_index_ensure_live(arr);
    using TeamNat2Fn = void* (__thiscall*)(void*);
    const bool en_l1_post = (g_speedup_fast_club_wants_player && g_speedup_fast_person_foreign);
    return perf_ai_loop1_find_next_core_v56(
        frame, idx, VA_STEP_ARR_AT_FAST, 0x0049A540u,
        [](void* tm) -> void* { return hook_team_get_nation(tm); },
        [](void* tm) -> void* { return reinterpret_cast<TeamNat2Fn>(0x00A18D10u)(tm); },
        &perf_live_person_get_age, &perf_live_person_get_rep,
        &perf_live_plays_pos_fallback,
        &g_stat_fast_ai_loop1_skips, &g_stat_bkt_skips,
        g_in_new_game_preseason, en_l1_post, &g_stat_bkt_qhits);
}

static void* __cdecl perf_ai_loop2_find_next_live_v56(uint8_t* frame, void** out_cct) {
    if (out_cct) *out_cct = nullptr;
    if (!g_speedup_fast_club_wants_person || !g_speedup_fast_club_wants_player || !g_speedup_fast_person_foreign) {
        return perf_ai_loop2_find_next_live(frame);
    }
    if (!g_speedup_fast_ai_bucket_index) {
        return perf_ai_loop2_find_next_live_v54(frame, out_cct);
    }
    const uint8_t* db = *reinterpret_cast<const uint8_t* const*>(frame + 0x40);
    const StepArray* arr = db ? *reinterpret_cast<const StepArray* const*>(db + 4) : nullptr;
    AiBucketFlatIndexV56* idx = perf_ai_bucket_index_ensure_live(arr);
    using TeamNat2Fn       = void*   (__thiscall*)(void*);
    using PlayerIsListedFn = uint8_t (__thiscall*)(void*);
    using PersVt68Fn       = uint8_t (__thiscall*)(const void*);
    return perf_ai_loop2_find_next_core_v56(
        frame, reinterpret_cast<const uint8_t*>(0x014EAB34u), idx, g_in_new_game_preseason,
        VA_STEP_ARR_AT_FAST, 0x0049A540u,
        [](void* tm) -> void* { return hook_team_get_nation(tm); },
        [](void* tm) -> void* { return reinterpret_cast<TeamNat2Fn>(0x00A18D10u)(tm); },
        &perf_live_person_get_age, &perf_live_person_get_rep,
        &perf_live_plays_pos_fallback,
        [](void* pl) -> bool { return reinterpret_cast<PlayerIsListedFn>(0x00A447F0u)(pl) != 0u; },
        [](const uint8_t* ps) -> uint8_t {
            void** vt = *reinterpret_cast<void** const*>(ps);
            return reinterpret_cast<PersVt68Fn>(vt[0x68 / 4])(ps);
        },
        [](void* ps, void* tn, uint8_t f1, uint8_t f2) -> uint8_t {
            return g_orig_person_is_foreign_nat ? g_orig_person_is_foreign_nat(ps, tn, f1, f2) : 1u;
        },
        &g_stat_fast_ai_loop2_skips, &g_stat_fast_loop2_club_skips, &g_stat_bkt_skips,
        &g_stat_bkt_qhits, g_hdb_cfg.fast_ai_tail_opt ? out_cct : nullptr);
}

// ============================================================================
// 3g. v57B Hot AI Evaluation Helpers (from live v56 HANG_SAMPLER & STARTUP_TOP10_EIP):
//     (1) CLUB::get_effective_nation  (0x00A2F090, HANG_SAMPLER r=14,15 = 10%)
//     (2) PLAYER::is_transfer_listed  (0x00A447F0, STARTUP #6 = 1.8% + Loop #2)
//     (3) PLAYER::vt[0x164]           (0x00A3D360, HANG_SAMPLER r=3,18 = 10%, 3x/player)
//     Kill-switch: [Speedup] fast_ai_eval_helpers=0 or FM2006_NO_FAST_AI_EVAL_HELPERS=1.
// ============================================================================
using PlayerIsListedV57Fn = uint8_t (__thiscall*)(void* player);
using PlayerVt164V57Fn    = int32_t (__thiscall*)(void* player, uint32_t arg);
static PlayerIsListedV57Fn g_orig_player_is_listed_v57 = nullptr;
static PlayerVt164V57Fn    g_orig_player_vt164_v57     = nullptr;

// Exact match to TEAM::get_division (0x00A1E6A0) without virtual calls on standard TINY_ARRAY
static inline const uint8_t* perf_team_get_division_core_v57(const uint8_t* tm, uintptr_t fast_tiny_at_va) {
    for (int depth = 0; tm && depth < 4; ++depth) {
        const uint8_t* div = *reinterpret_cast<const uint8_t* const*>(tm + 0x68);
        if (div) return div;
        const uint8_t* club = *reinterpret_cast<const uint8_t* const*>(tm + 0x38);
        if (!club) return nullptr;
        const int8_t tcnt = *reinterpret_cast<const int8_t*>(club + 0x6C);
        const uint8_t* t0 = (tcnt > 0)
            ? reinterpret_cast<const uint8_t*>(perf_club_get_team_at_core_v51(club, 0u, fast_tiny_at_va))
            : nullptr;
        if (tm == t0) return nullptr;
        tm = t0;
    }
    return nullptr;
}

// Exact match to CLUB::get_effective_nation (0x00A2F090..0x00A2F140)
template <typename FindNatByUidFn>
static inline void* perf_club_get_effective_nation_core_v57(const uint8_t* club, uintptr_t fast_tiny_at_va,
                                                            FindNatByUidFn find_nat_by_uid) {
    if (!club) return nullptr;
    const int8_t tcnt = *reinterpret_cast<const int8_t*>(club + 0x6C);
    const uint8_t* div = nullptr;
    if (tcnt != 0) {
        const uint8_t* t0 = (tcnt > 0)
            ? reinterpret_cast<const uint8_t*>(perf_club_get_team_at_core_v51(club, 0u, fast_tiny_at_va))
            : nullptr;
        if (t0) div = perf_team_get_division_core_v57(t0, fast_tiny_at_va);
    }
    const int32_t cuid = perf_get_uid_fast_v51(club);
    if (__builtin_expect(cuid == 0x55DE9F, 0)) return find_nat_by_uid(0x6E);
    if (__builtin_expect(cuid == 0x70EA44 || cuid == 0x20A2D || cuid == 0x55CC0C ||
                         cuid == 0x70ECB7 || cuid == 0x70EE2E, 0)) {
        return find_nat_by_uid(0x2FD);
    }
    if (div) {
        const uint8_t* comp_p = *reinterpret_cast<const uint8_t* const*>(div + 0x2C);
        if (comp_p) {
            const uint8_t* nat = *reinterpret_cast<const uint8_t* const*>(comp_p + 0x2C);
            if (nat && *reinterpret_cast<const void* const*>(nat + 0xC8) != nullptr) {
                return const_cast<uint8_t*>(nat);
            }
        }
    }
    return *reinterpret_cast<void* const*>(club + 0xDC);
}

static void* __fastcall hook_fast_club_get_effective_nation(void* club, void* /*edx*/) {
    ++g_stat_fast_eval_hits;
    using FindNatUidFn = void* (__thiscall*)(void*, int32_t);
    return perf_club_get_effective_nation_core_v57(
        reinterpret_cast<const uint8_t*>(club), 0x0049A540u,
        [](int32_t uid) -> void* {
            void* tbl = *reinterpret_cast<void* const*>(0x014EAA4Cu);
            return tbl ? reinterpret_cast<FindNatUidFn>(0x00582440u)(tbl, uid) : nullptr;
        });
}

// Exact match to PLAYER::is_transfer_listed (0x00A447F0..0x00A448BA):
// Co-ownership (0x00A41AA0) requires >= 2 contracts (ebp != 0 && ecx != 0), so contract_count <= 1
// skips 0x00A41AA0 completely (99.5% of players!), while contract_count >= 2 uses exact original!
template <typename OrigListedFn>
static inline uint8_t perf_player_is_transfer_listed_core_v57(const uint8_t* player, uintptr_t fast_tiny_at_va,
                                                              OrigListedFn orig_fb) {
    if (!player) return 0u;
    const uint32_t pl_vt = *reinterpret_cast<const uint32_t*>(player);
    if (__builtin_expect(pl_vt == VA_VT_ACTUAL_PLAYER || pl_vt == VA_VT_ACTUAL_PLAYER_AND_NONPLAY, 1)) {
        const int32_t* vb = *reinterpret_cast<const int32_t* const*>(player + 4);
        const uint8_t* person = player + 4 + vb[1];
        const uintptr_t pvt = *reinterpret_cast<const uintptr_t*>(person);
        if (__builtin_expect(pvt == VA_VT_ACTUAL_PLAYER_PERSON || pvt == VA_VT_ACTUAL_PLAYER_AND_NP_PERS, 1)) {
            const int32_t vtordisp = *reinterpret_cast<const int32_t*>(person - 4);
            const uint8_t* p = person - vtordisp + 0x100;
            const int8_t cnt = *reinterpret_cast<const int8_t*>(p - 0x64);
            if (cnt <= 0) return 0u;
            if (__builtin_expect(cnt == 1, 1)) {
                const uint8_t* ct = reinterpret_cast<const uint8_t*>(perf_find_club_contract_core(p, fast_tiny_at_va));
                return (ct && (ct[0x26] & 9u) != 0u) ? 1u : 0u;
            }
        }
    }
    return orig_fb(const_cast<uint8_t*>(player));
}

static uint8_t __fastcall hook_fast_player_is_listed(void* player, void* /*edx*/) {
    ++g_stat_fast_eval_hits;
    return perf_player_is_transfer_listed_core_v57(
        reinterpret_cast<const uint8_t*>(player), 0x0049A540u,
        [](void* pl) -> uint8_t { return g_orig_player_is_listed_v57 ? g_orig_player_is_listed_v57(pl) : 0u; });
}

// Exact match to PLAYER::vt[0x164] (0x00A3D360): arg==0 is directly attr 0x49 (scaled=1, clamp=0)
template <typename OrigVt164Fn>
static inline int32_t perf_player_vt164_core_v57(const uint8_t* player, uint32_t arg, OrigVt164Fn orig_fb) {
    if (__builtin_expect((arg & 0xFFu) == 0u && player != nullptr, 1)) {
        const uint32_t pl_vt = *reinterpret_cast<const uint32_t*>(player);
        if (__builtin_expect(pl_vt == VA_VT_ACTUAL_PLAYER || pl_vt == VA_VT_ACTUAL_PLAYER_AND_NONPLAY, 1)) {
            const uint8_t* pdata = *reinterpret_cast<const uint8_t* const*>(player + 0xAC);
            if (__builtin_expect(pdata != nullptr, 1)) {
                return static_cast<int32_t>(perf_player_attr_fast_eval(pdata, 0x49, 1u, 0u));
            }
        }
    }
    return orig_fb(const_cast<uint8_t*>(player), arg);
}

static int32_t __fastcall hook_fast_player_vt164(void* player, void* /*edx*/, uint32_t arg) {
    ++g_stat_fast_eval_hits;
    return perf_player_vt164_core_v57(
        reinterpret_cast<const uint8_t*>(player), arg,
        [](void* pl, uint32_t a) -> int32_t { return g_orig_player_vt164_v57 ? g_orig_player_vt164_v57(pl, a) : 0; });
}

// ============================================================================
// 3h. v57C L3-Resident Flat Staff Index & Loop #3 Bridge (0x0078DD53, HANG_SAMPLER r=11,13,16,17 = 20%)
//     Scans bucket 15 (~35k-55k NON_PLAYER staff) from contiguous 16-byte StaffBucketFlatV57 (~720 KB,
//     L2/L3-hot) with ZERO RNG impact, dual-nat safety, conservative bounds, and 1-entry MRU query cache.
//     Kill-switch: [Speedup] fast_staff_bucket_index=0 or FM2006_NO_FAST_STAFF_BUCKET_INDEX=1.
// ============================================================================
static constexpr uint16_t SBF_SLOT_MASK         = 0x01FFu; // bits 0..8: nation slot 0..511
static constexpr uint16_t SBF_FLAG_FALLBACK     = 0x0200u; // bit 9: custom subclass / null nat / CA out of [0..250]
static constexpr uint16_t SBF_FLAG_HAS_DUAL_NAT = 0x0400u; // bit 10: secondary nationality present (rel_t 7/8/9)
static constexpr uint16_t SBF_FLAG_IS_PL_HYBRID = 0x0800u; // bit 11: ACTUAL_PLAYER_AND_NP_PERS (uses PLAYER rep in wants_person!)
static constexpr uint16_t SBF_FLAG_RETIRED_BAD  = 0x1000u; // bit 12: (*(uint16_t*)(person + 0x1C) & 0x0401u) != 0u
static constexpr uint16_t SBF_FLAG_IS_PHYSIO    = 0x2000u; // bit 13: ((p[-0x88] & 0xFEu) == 0x0Cu || (p[-0x88] & 0xFEu) == 0x32u)

struct alignas(16) StaffBucketFlatV57 {
    int32_t  pid;            // +0x00: *(int32_t*)(person + 0x18)
    int32_t  owner_club_uid; // +0x04: 0 if no club, else owner_club->uid
    int16_t  rep_home;       // +0x08: np->vt[0x10]() (np + 0x0A)
    int16_t  rep_world;      // +0x0A: np->vt[0x0C]() (np + 0x0C)
    uint16_t slot_flags;     // +0x0C: pnat_slot (0..511) | SBF_FLAG_*
    uint8_t  ca_u8;          // +0x0E: np->vt[0x04]() (np + 0x0E) when in [0..250]
    int8_t   caps;           // +0x0F: *(int8_t*)(p - 0xA4)
};
static_assert(sizeof(StaffBucketFlatV57) == 16, "StaffBucketFlatV57 must be 16 bytes");

struct StaffQueryCacheV57 {
    bool                   valid;
    uint32_t               gen;
    const uint8_t*         search_tm;
    const uint8_t*         sclub;
    bool                   exact_margins;
    int8_t                 sclub_tcnt;
    int8_t                 sclub_acnt;
    AiSearchTeamCacheV52   sc;
    HoistedClubInterestV54 hc;
    bool                   hc_person_forgn_ok;
    bool                   is_club_nat_307;
    int32_t                hc_club_uid;
    int32_t                club_main_rep;
    int32_t                max_rep;
    int32_t                base_forgn_min;
    int32_t                rep_m;
    int32_t                cap_m;
    int32_t                cap_step_m;
    int32_t                forgn_min_rw;
    uint64_t               staff_nat_rej[8];
    uint64_t               nat_forgn_p[8];
};

struct StaffBucketFlatIndexV57 {
    bool                valid;
    uint32_t            build_gen;
    const int32_t*      orig_base;
    const int32_t*      orig_end;
    int32_t             count;
    const StepArray*    people_arr;
    void* const*        people_data;
    int32_t             people_count;
    uint32_t            built_date_u32;
    void*               slab;
    size_t              slab_bytes;
    StaffBucketFlatV57* entries;
    int32_t             nat_count;
    BucketNatInfoV56    nats[BPF_MAX_NATS];
    StaffQueryCacheV57  qcache;
};

static StaffBucketFlatIndexV57 g_staff_bucket_idx = {};

static inline void perf_staff_bkt_invalidate_obj(StaffBucketFlatIndexV57* idx, bool free_slab) {
    if (!idx) return;
    idx->valid          = false;
    ++idx->build_gen;
    idx->orig_base      = nullptr;
    idx->orig_end       = nullptr;
    idx->count          = 0;
    idx->people_arr     = nullptr;
    idx->people_data    = nullptr;
    idx->people_count   = 0;
    idx->built_date_u32 = 0u;
    idx->entries        = nullptr;
    idx->nat_count      = 0;
    idx->qcache.valid   = false;
    if (free_slab && idx->slab) {
        VirtualFree(idx->slab, 0, MEM_RELEASE);
        idx->slab       = nullptr;
        idx->slab_bytes = 0u;
    }
}

static void perf_staff_bucket_index_invalidate(bool free_slab) {
    perf_staff_bkt_invalidate_obj(&g_staff_bucket_idx, free_slab);
}

static inline uint16_t perf_staff_intern_nat_v57(StaffBucketFlatIndexV57* idx, uint16_t nat_ht[1024],
                                                 const uint8_t* pnat) {
    if (!pnat) return 0xFFFFu;
    uint32_t h = (static_cast<uint32_t>(reinterpret_cast<uintptr_t>(pnat) >> 4) * 2654435761u) >> 22;
    for (uint32_t probe = 0u; probe < 1024u; ++probe) {
        const uint32_t pos = (h + probe) & 1023u;
        const uint16_t s   = nat_ht[pos];
        if (s == 0xFFFFu) {
            if (idx->nat_count >= BPF_MAX_NATS) return 0xFFFFu;
            const uint16_t ns = static_cast<uint16_t>(idx->nat_count++);
            BucketNatInfoV56& ni = idx->nats[ns];
            ni.pnat = pnat;
            ni.uid  = perf_get_uid_fast_v51(pnat);
            const uint8_t* pcont = *reinterpret_cast<const uint8_t* const*>(pnat + 0xC8);
            const uint8_t* preg  = *reinterpret_cast<const uint8_t* const*>(pnat + 0xCC);
            ni.cont_uid = pcont ? perf_get_uid_fast_v51(pcont) : static_cast<int32_t>(0x80000000u);
            ni.reg_uid  = preg  ? perf_get_uid_fast_v51(preg)  : static_cast<int32_t>(0x80000000u);
            const int32_t nrep  = static_cast<int32_t>(*reinterpret_cast<const int16_t*>(pnat + 0xFC));
            const int32_t nsc   = (nrep * nrep) / 10000;
            ni.cap_step = nsc / 20;
            ni.eec      = pnat[0xE5];
            nat_ht[pos] = ns;
            return ns;
        }
        if (idx->nats[s].pnat == pnat) return s;
    }
    return 0xFFFFu;
}

static bool perf_staff_bkt_build_v57(StaffBucketFlatIndexV57* idx,
                                     const int32_t* bkt15_ptr, int32_t bkt15_cnt,
                                     const StepArray* arr, uintptr_t fast_step_at_va,
                                     uint32_t cur_date_u32, uint64_t* stat_builds = nullptr) {
    if (!idx || !bkt15_ptr || bkt15_cnt <= 0 || !arr || arr->count <= 0 || !arr->data) {
        perf_staff_bkt_invalidate_obj(idx, false);
        return false;
    }
    const size_t need_bytes = (static_cast<size_t>(bkt15_cnt) * sizeof(StaffBucketFlatV57) + 15u) & ~size_t(15);
    if (need_bytes > idx->slab_bytes || !idx->slab) {
        if (idx->slab) {
            VirtualFree(idx->slab, 0, MEM_RELEASE);
            idx->slab = nullptr;
            idx->slab_bytes = 0u;
        }
        const size_t alloc_sz = (need_bytes + 65535u) & ~size_t(65535);
        void* mem = VirtualAlloc(nullptr, alloc_sz, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        if (!mem) {
            perf_staff_bkt_invalidate_obj(idx, false);
            return false;
        }
        idx->slab = mem;
        idx->slab_bytes = alloc_sz;
    }

    idx->valid          = false;
    ++idx->build_gen;
    idx->qcache.valid   = false;
    idx->orig_base      = bkt15_ptr;
    idx->orig_end       = bkt15_ptr + bkt15_cnt;
    idx->count          = bkt15_cnt;
    idx->people_arr     = arr;
    idx->people_data    = arr->data;
    idx->people_count   = arr->count;
    idx->built_date_u32 = cur_date_u32;
    idx->entries        = reinterpret_cast<StaffBucketFlatV57*>(idx->slab);
    idx->nat_count      = 0;

    const int32_t arr_cnt = arr->count;
    void* const* const arr_data = arr->data;
    const bool arr_direct = (arr->vtable != nullptr &&
                             reinterpret_cast<uintptr_t>(arr->vtable[10]) == fast_step_at_va);

    uint16_t nat_ht[1024];
    memset(nat_ht, 0xFF, sizeof(nat_ht));
    using GetOtherAtFn = const uint8_t* (__thiscall*)(const void*, int32_t);
    using GetI16Fn     = int16_t        (__thiscall*)(const void*);

    for (int32_t i = 0; i < bkt15_cnt; ++i) {
        const int32_t rid = bkt15_ptr[i];
        StaffBucketFlatV57& e = idx->entries[i];
        e.pid            = -1;
        e.owner_club_uid = 0;
        e.rep_home       = 0;
        e.rep_world      = 0;
        e.slot_flags     = static_cast<uint16_t>(SBF_FLAG_FALLBACK | SBF_FLAG_HAS_DUAL_NAT);
        e.ca_u8          = 0u;
        e.caps           = 0;

        if (rid < 0 || rid >= arr_cnt) continue;
        const uint8_t* person = arr_direct
            ? reinterpret_cast<const uint8_t*>(arr_data[rid])
            : reinterpret_cast<const uint8_t*>(reinterpret_cast<AtElemFn>(arr->vtable[10])(const_cast<StepArray*>(arr), rid));
        if (!person) continue;

        const uintptr_t pvt = *reinterpret_cast<const uintptr_t*>(person);
        const bool is_np_only  = (pvt == VA_VT_ACTUAL_NON_PLAYER_PERSON);
        const bool is_pl_hyb   = (pvt == VA_VT_ACTUAL_PLAYER_AND_NP_PERS);
        if (__builtin_expect(!is_np_only && !is_pl_hyb, 0)) continue;

        const int32_t vtordisp = *reinterpret_cast<const int32_t*>(person - 4);
        const uint8_t* p       = person - vtordisp + 0x100;
        const uint8_t* np      = is_np_only ? (p - 0x144) : (p - 0x14C);
        const uint8_t* pnat    = *reinterpret_cast<const uint8_t* const*>(p - 0xAC);
        if (!pnat) continue;

        const uint16_t nslot = perf_staff_intern_nat_v57(idx, nat_ht, pnat);
        if (nslot == 0xFFFFu) continue;

        int16_t rep_home = 0, rep_world = 0, ca = 0;
        const uintptr_t np_vt = *reinterpret_cast<const uintptr_t*>(np);
        if (__builtin_expect(np_vt == VA_VT_ACTUAL_NON_PLAYER, 1)) {
            rep_home  = *reinterpret_cast<const int16_t*>(np + 0x0A);
            rep_world = *reinterpret_cast<const int16_t*>(np + 0x0C);
            ca        = *reinterpret_cast<const int16_t*>(np + 0x0E);
        } else {
            void** nvt = reinterpret_cast<void**>(np_vt);
            rep_home  = reinterpret_cast<GetI16Fn>(nvt[0x10 / 4])(np);
            rep_world = reinterpret_cast<GetI16Fn>(nvt[0x0C / 4])(np);
            ca        = reinterpret_cast<GetI16Fn>(nvt[0x04 / 4])(np);
        }
        if (ca < 0 || ca > 250) continue; // keep SBF_FLAG_FALLBACK

        uint16_t fl = nslot;
        if (is_pl_hyb) fl |= SBF_FLAG_IS_PL_HYBRID;
        if ((*reinterpret_cast<const uint16_t*>(person + 0x1C) & 0x0401u) != 0u) fl |= SBF_FLAG_RETIRED_BAD;
        const uint8_t jb = static_cast<uint8_t>(p[-0x88] & 0xFEu);
        if (jb == 0x0Cu || jb == 0x32u) fl |= SBF_FLAG_IS_PHYSIO;

        const uint8_t* other_arr = *reinterpret_cast<const uint8_t* const*>(p - 0x34);
        if (other_arr) {
            const int32_t ocnt = static_cast<int32_t>(*reinterpret_cast<const int8_t*>(other_arr + 8));
            if (ocnt < 0 || ocnt > 64) {
                fl |= SBF_FLAG_HAS_DUAL_NAT;
            } else if (ocnt > 0) {
                void** avt = *reinterpret_cast<void** const*>(other_arr);
                if (!avt) {
                    fl |= SBF_FLAG_HAS_DUAL_NAT;
                } else {
                    auto at_fn = reinterpret_cast<GetOtherAtFn>(avt[0x1C / 4]);
                    for (int32_t j = 0; j < ocnt; ++j) {
                        const uint8_t* oent = at_fn(other_arr, j);
                        if (!oent) continue;
                        const uint8_t rt = oent[5];
                        if (rt == 7u || rt == 8u || rt == 9u) {
                            fl |= SBF_FLAG_HAS_DUAL_NAT;
                            break;
                        }
                    }
                }
            }
        }

        const uint8_t* owner_team = *reinterpret_cast<const uint8_t* const*>(p - 0x8C);
        int32_t oc_uid = 0;
        if (owner_team && owner_team[0x40] == 0u) {
            const uint8_t* oc = *reinterpret_cast<const uint8_t* const*>(owner_team + 0x38);
            if (oc) oc_uid = perf_get_uid_fast_v51(oc);
        }

        e.pid            = *reinterpret_cast<const int32_t*>(person + 0x18);
        e.owner_club_uid = oc_uid;
        e.rep_home       = rep_home;
        e.rep_world      = rep_world;
        e.slot_flags     = fl;
        e.ca_u8          = static_cast<uint8_t>(ca);
        e.caps           = *reinterpret_cast<const int8_t*>(p - 0xA4);
    }

    idx->valid = true;
    if (stat_builds) ++(*stat_builds);
    return true;
}

// Exact match to can_sign_nation_rules(person, search_tm, flag1=0, flag2=0) across all interned staff nations
static inline void perf_staff_build_nat_reject_f0_v57(const StaffBucketFlatIndexV57* idx,
                                                      const AiSearchTeamCacheV52& sc,
                                                      uint64_t out_bits[8]) {
    memset(out_bits, 0, sizeof(uint64_t) * 8u);
    const int32_t ncnt = idx->nat_count;
    for (int32_t k = 0; k < ncnt; ++k) {
        const BucketNatInfoV56& nk = idx->nats[k];
        bool rej = false;
        if (nk.cont_uid == static_cast<int32_t>(0x80000000u) ||
            nk.reg_uid  == static_cast<int32_t>(0x80000000u)) {
            rej = true;
        } else {
            if ((nk.uid == 0x322 && sc.cnat_uid == 0x2F9) ||
                (nk.uid == 0x2F9 && sc.cnat_uid == 0x322)) rej = true;
            else if (sc.ccont_uid == 6 && nk.cont_uid != 6) rej = true;
            else if (sc.cnat_uid == 0x71 && (nk.cont_uid == 3 || nk.cont_uid == 4)) rej = true;
            else if (sc.cnat_uid == 0x17B) {
                if (nk.reg_uid == 0x0D && nk.uid != 0x31C && nk.uid != 0x314) rej = true;
                else if (nk.reg_uid == 0x0B || nk.reg_uid == 0x0E || nk.reg_uid == 5) rej = true;
            }
        }
        if (rej) out_bits[k >> 6] |= (1ull << (k & 63));
    }
}

template <typename TeamGetNatFn, typename TeamGetNat2Fn>
static inline StaffQueryCacheV57& perf_staff_ensure_query_cache_v57(
    StaffBucketFlatIndexV57* sidx,
    const uint8_t* search_tm, const uint8_t* sclub, bool exact_margins,
    uintptr_t fast_tiny_at_va, TeamGetNatFn get_team_nat, TeamGetNat2Fn get_team_nat2,
    uint64_t* stat_qhits)
{
    StaffQueryCacheV57& q = sidx->qcache;
    bool hit = (q.valid && q.gen == sidx->build_gen &&
                q.search_tm == search_tm && q.sclub == sclub &&
                q.exact_margins == exact_margins);
    if (__builtin_expect(hit, 1)) {
        if (q.hc.valid) {
            if (*reinterpret_cast<const int8_t*>(sclub + 0x6C) != q.sclub_tcnt ||
                *reinterpret_cast<const int8_t*>(sclub + 0x114) != q.sclub_acnt ||
                (q.hc.team0 && *reinterpret_cast<const int16_t*>(q.hc.team0 + 0x6C) != q.hc.t0_rep)) {
                hit = false;
            }
        }
        if (__builtin_expect(hit, 1)) {
            if (stat_qhits) ++(*stat_qhits);
            return q;
        }
    }

    q.valid           = true;
    q.gen             = sidx->build_gen;
    q.search_tm       = search_tm;
    q.sclub           = sclub;
    q.exact_margins   = exact_margins;
    q.sclub_tcnt      = 0;
    q.sclub_acnt      = 0;
    q.sc              = perf_hoist_search_team_v52(search_tm, get_team_nat);
    q.hc              = HoistedClubInterestV54{};
    q.hc_person_forgn_ok = false;
    q.is_club_nat_307 = false;
    q.hc_club_uid     = 0;
    q.rep_m           = exact_margins ? 0 : 300;
    q.cap_m           = exact_margins ? 0 : 500;
    q.cap_step_m      = exact_margins ? 0 : 20;
    q.forgn_min_rw    = 1000 - q.rep_m;
    q.club_main_rep   = sclub ? static_cast<int32_t>(perf_club_main_team_rep_core_v55(sclub, fast_tiny_at_va)) : 0x5DC;
    {
        int32_t m14 = static_cast<int32_t>(static_cast<double>(q.club_main_rep) * 1.4);
        if (m14 < 4000) m14 = 4000;
        q.max_rep = m14 + q.rep_m + 2;
    }
    q.base_forgn_min  = 0;
    memset(q.staff_nat_rej, 0, sizeof(q.staff_nat_rej));
    memset(q.nat_forgn_p,   0, sizeof(q.nat_forgn_p));

    if (!q.sc.valid) return q;
    perf_staff_build_nat_reject_f0_v57(sidx, q.sc, q.staff_nat_rej);

    if (sclub) {
        const uint8_t* cnat = *reinterpret_cast<const uint8_t* const*>(sclub + 0xDC);
        q.is_club_nat_307 = (cnat != nullptr && perf_get_uid_fast_v51(cnat) == 0x307);
    }
    q.hc = perf_hoist_club_interest_v54(sclub, fast_tiny_at_va, get_team_nat, get_team_nat2);
    if (__builtin_expect(q.hc.valid, 1)) {
        q.sclub_tcnt     = *reinterpret_cast<const int8_t*>(sclub + 0x6C);
        q.sclub_acnt     = *reinterpret_cast<const int8_t*>(sclub + 0x114);
        q.hc_club_uid    = perf_get_uid_fast_v51(q.hc.club);
        q.base_forgn_min = (q.hc.base_other < q.hc.base_forgn_fa) ? q.hc.base_other : q.hc.base_forgn_fa;

        const bool use_n1 = (q.hc.team0 != nullptr && q.hc.team0_cuid != 0x210B9 &&
                             q.hc.team0_cuid != 0x55DBCD && q.hc.team0_nat1 != nullptr);
        const bool use_n2 = (q.hc.team0 != nullptr && q.hc.team0_nat2 != nullptr &&
                             q.hc.team0_nat2 != q.hc.team0_nat1);
        if (q.hc.team0 == nullptr) {
            q.hc_person_forgn_ok = true; // nat_forgn_p stays all-zero
        } else if ((use_n1 && perf_bkt_is_special_forgn_nat(q.hc.team0_nat1)) ||
                   (use_n2 && perf_bkt_is_special_forgn_nat(q.hc.team0_nat2))) {
            q.hc_person_forgn_ok = false;
        } else {
            const int32_t ncnt = sidx->nat_count;
            for (int32_t k = 0; k < ncnt; ++k) {
                const uint8_t* pnat = sidx->nats[k].pnat;
                uint8_t is_f = 1u;
                if (use_n1 && perf_nation_is_foreign_core_v52(q.hc.team0_nat1, pnat, 1u) == 0u) is_f = 0u;
                if (is_f && use_n2 && perf_nation_is_foreign_core_v52(q.hc.team0_nat2, pnat, 1u) == 0u) is_f = 0u;
                if (is_f) q.nat_forgn_p[k >> 6] |= (1ull << (k & 63));
            }
            q.hc_person_forgn_ok = true;
        }
    }
    return q;
}

// v57C Staff Search Loop #3 (0x0078DD53..0x0078DF9B + pre-filter for 0x0078E066..0x0078E129, ZERO RNG!)
template <typename TeamGetNatFn, typename TeamGetNat2Fn, typename LeagueParentFn,
          typename DaysSinceFn, typename Vt1D8Fn>
static inline void* perf_staff_loop3_find_next_core_v57(
    uint8_t* frame, StaffBucketFlatIndexV57* sidx, bool exact_margins,
    uintptr_t fast_step_at_va, uintptr_t fast_tiny_at_va,
    TeamGetNatFn get_team_nat, TeamGetNat2Fn get_team_nat2,
    LeagueParentFn get_league_parent, DaysSinceFn days_since_fn, Vt1D8Fn check_vt1d8_p,
    uint64_t* stat_skips, uint64_t* stat_qhits = nullptr)
{
    int32_t* cur_ptr          = *reinterpret_cast<int32_t**>(frame + 0x44);
    int32_t  remaining        = *reinterpret_cast<int32_t*>(frame + 0x48);
    if (!cur_ptr || remaining <= 0) return nullptr;

    const uint8_t* db         = *reinterpret_cast<const uint8_t* const*>(frame + 0x50);
    const uint8_t* sclub      = *reinterpret_cast<const uint8_t* const*>(frame + 0x14);
    const uint8_t* search_tm  = *reinterpret_cast<const uint8_t* const*>(frame + 0x78);
    const uint8_t* job_req    = *reinterpret_cast<const uint8_t* const*>(frame + 0x7C);
    const int32_t  excl_pid   = *reinterpret_cast<const int32_t*>(frame + 0x80);
    const uint8_t* excl_pids  = *reinterpret_cast<const uint8_t* const*>(frame + 0x84);
    const uint8_t  flag_emp180= *reinterpret_cast<const uint8_t*>(frame + 0x11);
    const bool     want_phys  = (job_req != nullptr && job_req[0x24] == 0x0Cu);

    StepArray* arr = *reinterpret_cast<StepArray* const*>(db + 4);
    const int32_t arr_cnt = arr->count;
    void** const arr_data = arr->data;
    const bool arr_direct = (arr_data != nullptr && arr->vtable != nullptr &&
                             reinterpret_cast<uintptr_t>(arr->vtable[10]) == fast_step_at_va);

    const bool use_l3 = (sidx != nullptr && sidx->valid && sidx->entries != nullptr &&
                         cur_ptr >= sidx->orig_base && cur_ptr < sidx->orig_end &&
                         (cur_ptr + remaining) <= sidx->orig_end);

    StaffQueryCacheV57 local_q{};
    const StaffQueryCacheV57* qp = nullptr;
    int32_t off = 0;
    const StaffBucketFlatV57* b_entries = nullptr;
    if (__builtin_expect(use_l3, 1)) {
        qp = &perf_staff_ensure_query_cache_v57(
            sidx, search_tm, sclub, exact_margins, fast_tiny_at_va,
            get_team_nat, get_team_nat2, stat_qhits);
        if (__builtin_expect(!qp->sc.valid, 0)) {
            if (stat_skips) *stat_skips += static_cast<uint64_t>(remaining);
            cur_ptr  += remaining;
            remaining = 0;
            *reinterpret_cast<int32_t**>(frame + 0x44) = cur_ptr;
            *reinterpret_cast<int32_t*>(frame + 0x48)  = remaining;
            return nullptr;
        }
        off       = static_cast<int32_t>(cur_ptr - sidx->orig_base);
        b_entries = sidx->entries;
    } else {
        local_q.sc = perf_hoist_search_team_v52(search_tm, get_team_nat);
        if (!local_q.sc.valid) {
            if (stat_skips) *stat_skips += static_cast<uint64_t>(remaining);
            cur_ptr  += remaining;
            remaining = 0;
            *reinterpret_cast<int32_t**>(frame + 0x44) = cur_ptr;
            *reinterpret_cast<int32_t*>(frame + 0x48)  = remaining;
            return nullptr;
        }
        if (sclub) {
            const uint8_t* cnat = *reinterpret_cast<const uint8_t* const*>(sclub + 0xDC);
            local_q.is_club_nat_307 = (cnat != nullptr && perf_get_uid_fast_v51(cnat) == 0x307);
        }
        qp = &local_q;
    }
    const StaffQueryCacheV57& q = *qp;

    // Pre-decode exclude_pids tiny array once outside the loop
    int32_t excl_cnt = 0;
    void**  excl_vt  = nullptr;
    const int32_t* excl_data = nullptr;
    bool    excl_dir = false;
    if (excl_pids) {
        excl_cnt = static_cast<int32_t>(*reinterpret_cast<const int8_t*>(excl_pids + 8));
        if (excl_cnt > 0) {
            excl_vt   = *reinterpret_cast<void** const*>(excl_pids);
            excl_data = *reinterpret_cast<const int32_t* const*>(excl_pids + 4);
            excl_dir  = (excl_data != nullptr && excl_vt != nullptr &&
                         reinterpret_cast<uintptr_t>(excl_vt[0x28 / 4]) == fast_tiny_at_va);
        }
    }

    uint32_t local_skips = 0u;
    using VoidNoArgFn = void*   (__thiscall*)(const void*);
    using ByteNoArgFn = uint8_t (__thiscall*)(const void*);
    using GetCtTmFn   = void*   (__thiscall*)(const void*, void*);
    using TinyI32AtFn = int32_t (__thiscall*)(const void*, int32_t);

    auto is_excluded_pid = [&](int32_t pid) -> bool {
        if (pid == excl_pid) return true;
        if (__builtin_expect(excl_cnt <= 0, 1)) return false;
        if (__builtin_expect(excl_dir, 1)) {
            for (int32_t j = 0; j < excl_cnt; ++j) {
                if (excl_data[j] == pid) return true;
            }
        } else {
            auto at_fn = reinterpret_cast<TinyI32AtFn>(excl_vt[0x28 / 4]);
            for (int32_t j = 0; j < excl_cnt; ++j) {
                if (at_fn(excl_pids, j) == pid) return true;
            }
        }
        return false;
    };

    for (; remaining > 0; --remaining, ++cur_ptr, ++off) {
        bool l3_nat_verified = false;
        if (__builtin_expect(use_l3, 1)) {
            const StaffBucketFlatV57& e = b_entries[off];
            if (__builtin_expect((e.slot_flags & SBF_FLAG_FALLBACK) == 0u, 1)) {
                if (exact_margins && (e.slot_flags & SBF_FLAG_RETIRED_BAD) != 0u) {
                    ++local_skips; continue;
                }
                if (exact_margins && (((e.slot_flags & SBF_FLAG_IS_PHYSIO) != 0u) != want_phys)) {
                    ++local_skips; continue;
                }
                if (e.pid == excl_pid) {
                    ++local_skips; continue;
                }
                const uint16_t slot = e.slot_flags & SBF_SLOT_MASK;
                if ((q.staff_nat_rej[slot >> 6] >> (slot & 63u)) & 1ull) {
                    ++local_skips; continue;
                }
                l3_nat_verified = true;
                if (static_cast<int32_t>(e.rep_home) > q.max_rep ||
                    static_cast<int32_t>(e.ca_u8) * 50 > q.max_rep) {
                    ++local_skips; continue;
                }
                if (q.hc.valid && q.hc_person_forgn_ok &&
                    (e.slot_flags & (SBF_FLAG_HAS_DUAL_NAT | SBF_FLAG_IS_PL_HYBRID)) == 0u &&
                    e.owner_club_uid != q.hc_club_uid) {
                    const bool is_f_p = (((q.nat_forgn_p[slot >> 6] >> (slot & 63u)) & 1ull) != 0ull);
                    int32_t cb = q.cap_m;
                    if (e.caps > 0) {
                        int32_t cf = (e.caps > 20) ? 9 : ((e.caps > 5) ? static_cast<int32_t>(static_cast<double>(e.caps - 5) * 0.25 + 5.0) : static_cast<int32_t>(e.caps));
                        if (!exact_margins && cf < 9) ++cf;
                        cb = (sidx->nats[slot].cap_step + q.cap_step_m) * cf;
                    }
                    if (is_f_p) {
                        if (static_cast<int32_t>(e.rep_world) < q.forgn_min_rw) {
                            ++local_skips; continue;
                        }
                        const int32_t thr = q.base_forgn_min - cb;
                        if ((static_cast<int32_t>(e.rep_world) + q.rep_m) * 3 < thr * 2 - 2) {
                            ++local_skips; continue;
                        }
                    } else {
                        const int32_t thr = q.hc.base_other - cb;
                        if ((static_cast<int32_t>(e.rep_home) + q.rep_m) * 3 < thr * 2 - 2) {
                            ++local_skips; continue;
                        }
                    }
                }
            }
        }

        // Surviving ~3-8% candidate -> exact live check (0x0078DD53..0x0078DF9B)
        const int32_t rid = *cur_ptr;
        if (rid >= arr_cnt) { ++local_skips; continue; }
        const uint8_t* person = nullptr;
        if (__builtin_expect(arr_direct, 1)) {
            if (rid < 0) { ++local_skips; continue; }
            person = reinterpret_cast<const uint8_t*>(arr_data[rid]);
        } else {
            person = reinterpret_cast<const uint8_t*>(reinterpret_cast<AtElemFn>(arr->vtable[10])(arr, rid));
        }
        if (!person) { ++local_skips; continue; }

        const uintptr_t pvt = *reinterpret_cast<const uintptr_t*>(person);
        const bool is_np_only = (pvt == VA_VT_ACTUAL_NON_PLAYER_PERSON);
        const bool is_pl_hyb  = (pvt == VA_VT_ACTUAL_PLAYER_AND_NP_PERS);
        if (__builtin_expect(is_np_only || is_pl_hyb, 1)) {
            if ((*reinterpret_cast<const uint16_t*>(person + 0x1C) & 0x0401u) != 0u) { ++local_skips; continue; }
            const int32_t vtordisp = *reinterpret_cast<const int32_t*>(person - 4);
            const uint8_t* p       = person - vtordisp + 0x100;
            // Live physio job check BEFORE contract / date / vt[0x1D8] checks (cheapest live reject!)
            const uint8_t jb = static_cast<uint8_t>(p[-0x88] & 0xFEu);
            const bool is_phys = (jb == 0x0Cu || jb == 0x32u);
            if (is_phys != want_phys) { ++local_skips; continue; }
            if (is_excluded_pid(*reinterpret_cast<const int32_t*>(person + 0x18))) { ++local_skips; continue; }
            if (flag_emp180 != 0u && q.is_club_nat_307 && is_pl_hyb) {
                void** vt = reinterpret_cast<void**>(pvt);
                if (reinterpret_cast<VoidNoArgFn>(vt[0x26C / 4])(person) != nullptr) { ++local_skips; continue; }
            }
            if (__builtin_expect(p[-0x30] != 0u, 0)) {
                if (check_vt1d8_p(p) != 0u) { ++local_skips; continue; }
            }
            if (!l3_nat_verified) {
                const uint8_t* pnat = *reinterpret_cast<const uint8_t* const*>(p - 0xAC);
                if (!pnat) { ++local_skips; continue; }
                const uint8_t* pcont = *reinterpret_cast<const uint8_t* const*>(pnat + 0xC8);
                const uint8_t* preg  = *reinterpret_cast<const uint8_t* const*>(pnat + 0xCC);
                if (!pcont || !preg) { ++local_skips; continue; }
                const int32_t pnat_uid  = perf_get_uid_fast_v51(pnat);
                const int32_t pcont_uid = perf_get_uid_fast_v51(pcont);
                if ((pnat_uid == 0x322 && q.sc.cnat_uid == 0x2F9) ||
                    (pnat_uid == 0x2F9 && q.sc.cnat_uid == 0x322)) { ++local_skips; continue; }
                if (q.sc.ccont_uid == 6 && pcont_uid != 6) { ++local_skips; continue; }
                if (q.sc.cnat_uid == 0x71 && (pcont_uid == 3 || pcont_uid == 4)) { ++local_skips; continue; }
                if (q.sc.cnat_uid == 0x17B) {
                    const int32_t preg_uid = perf_get_uid_fast_v51(preg);
                    if ((preg_uid == 0x0D && pnat_uid != 0x31C && pnat_uid != 0x314) ||
                        preg_uid == 0x0B || preg_uid == 0x0E || preg_uid == 5) {
                        ++local_skips; continue;
                    }
                }
            }
            const uint8_t* owner_team = *reinterpret_cast<const uint8_t* const*>(p - 0x8C);
            void* owner_club = (owner_team && owner_team[0x40] == 0u)
                ? *reinterpret_cast<void* const*>(owner_team + 0x38) : nullptr;
            void* contract = owner_team
                ? perf_person_get_contract_for_team_core_v50(p, owner_team, fast_tiny_at_va, get_league_parent)
                : nullptr;
            if (contract && flag_emp180 != 0u) {
                if (days_since_fn(reinterpret_cast<const uint8_t*>(contract) + 0x14) < 180) {
                    ++local_skips; continue;
                }
            }
            const uint8_t* np = is_np_only ? (p - 0x144) : (p - 0x14C);

            *reinterpret_cast<const uint8_t**>(frame + 0x1C) = person;
            *reinterpret_cast<void**>(frame + 0x58)          = owner_club;
            *reinterpret_cast<const uint8_t**>(frame + 0x54) = owner_team;
            *reinterpret_cast<void**>(frame + 0x24)          = contract;
            *reinterpret_cast<int32_t**>(frame + 0x44)       = cur_ptr;
            *reinterpret_cast<int32_t*>(frame + 0x48)        = remaining;
            if (stat_skips) *stat_skips += static_cast<uint64_t>(local_skips);
            return const_cast<uint8_t*>(np);
        }

        // Exact virtual fallback for any custom PERSON/NON_PLAYER subclass
        void** vt = reinterpret_cast<void**>(pvt);
        const uint8_t* np = reinterpret_cast<const uint8_t*>(reinterpret_cast<VoidNoArgFn>(vt[0x270 / 4])(person));
        if (!np) { ++local_skips; continue; }
        const int32_t* vb = *reinterpret_cast<const int32_t* const*>(np + 4);
        const uint8_t* p2 = np + 4 + vb[1];
        if ((*reinterpret_cast<const uint16_t*>(p2 + 0x1C) & 0x0401u) != 0u) { ++local_skips; continue; }
        void** p2_vt = *reinterpret_cast<void** const*>(p2);
        if (reinterpret_cast<ByteNoArgFn>(p2_vt[0x1CC / 4])(p2) != 0u) { ++local_skips; continue; }
        if (reinterpret_cast<ByteNoArgFn>(p2_vt[0x1D8 / 4])(p2) != 0u) { ++local_skips; continue; }
        if (flag_emp180 == 0u) {
            if (reinterpret_cast<ByteNoArgFn>(p2_vt[0x1C4 / 4])(p2) != 0u) { ++local_skips; continue; }
        } else if (q.is_club_nat_307) {
            if (reinterpret_cast<VoidNoArgFn>(vt[0x26C / 4])(person) != nullptr) { ++local_skips; continue; }
        }
        void* owner_club = reinterpret_cast<VoidNoArgFn>(p2_vt[0xF4 / 4])(p2);
        void* owner_team = reinterpret_cast<VoidNoArgFn>(p2_vt[0xEC / 4])(p2);
        void* contract   = reinterpret_cast<GetCtTmFn>(p2_vt[0x15C / 4])(p2, owner_team);
        if (contract && flag_emp180 != 0u) {
            if (days_since_fn(reinterpret_cast<const uint8_t*>(contract) + 0x14) < 180) { ++local_skips; continue; }
        }
        const uint8_t* pnat = reinterpret_cast<const uint8_t*>(reinterpret_cast<VoidNoArgFn>(vt[0xB0 / 4])(person));
        if (!pnat) { ++local_skips; continue; }
        const uint8_t* pcont = *reinterpret_cast<const uint8_t* const*>(pnat + 0xC8);
        const uint8_t* preg  = *reinterpret_cast<const uint8_t* const*>(pnat + 0xCC);
        if (!pcont || !preg) { ++local_skips; continue; }
        const int32_t pnat_uid  = perf_get_uid_fast_v51(pnat);
        const int32_t pcont_uid = perf_get_uid_fast_v51(pcont);
        if ((pnat_uid == 0x322 && q.sc.cnat_uid == 0x2F9) ||
            (pnat_uid == 0x2F9 && q.sc.cnat_uid == 0x322)) { ++local_skips; continue; }
        if (q.sc.ccont_uid == 6 && pcont_uid != 6) { ++local_skips; continue; }
        if (q.sc.cnat_uid == 0x71 && (pcont_uid == 3 || pcont_uid == 4)) { ++local_skips; continue; }
        if (q.sc.cnat_uid == 0x17B) {
            const int32_t preg_uid = perf_get_uid_fast_v51(preg);
            if ((preg_uid == 0x0D && pnat_uid != 0x31C && pnat_uid != 0x314) ||
                preg_uid == 0x0B || preg_uid == 0x0E || preg_uid == 5) { ++local_skips; continue; }
        }
        const uint8_t jb = static_cast<uint8_t>(reinterpret_cast<ByteNoArgFn>(p2_vt[0xF8 / 4])(p2) & 0xFEu);
        const bool is_phys = (jb == 0x0Cu || jb == 0x32u);
        if (is_phys != want_phys) { ++local_skips; continue; }
        if (is_excluded_pid(*reinterpret_cast<const int32_t*>(person + 0x18))) { ++local_skips; continue; }

        *reinterpret_cast<const uint8_t**>(frame + 0x1C) = person;
        *reinterpret_cast<void**>(frame + 0x58)          = owner_club;
        *reinterpret_cast<void**>(frame + 0x54)          = owner_team;
        *reinterpret_cast<void**>(frame + 0x24)          = contract;
        *reinterpret_cast<int32_t**>(frame + 0x44)       = cur_ptr;
        *reinterpret_cast<int32_t*>(frame + 0x48)        = remaining;
        if (stat_skips) *stat_skips += static_cast<uint64_t>(local_skips);
        return const_cast<uint8_t*>(np);
    }

    *reinterpret_cast<int32_t**>(frame + 0x44) = cur_ptr;
    *reinterpret_cast<int32_t*>(frame + 0x48)  = remaining;
    if (stat_skips) *stat_skips += static_cast<uint64_t>(local_skips);
    return nullptr;
}

static StaffBucketFlatIndexV57* perf_staff_bucket_index_ensure_live(const StepArray* people_arr) {
    if (!g_speedup_fast_staff_bucket_index || !people_arr || !people_arr->data || people_arr->count <= 0) {
        return nullptr;
    }
    const int32_t* const* tm_ptrs = *reinterpret_cast<const int32_t* const* const*>(0x01330514u); // TM + 0x54
    const int32_t*        tm_cnts =  reinterpret_cast<const int32_t*>(0x013304CCu);              // TM + 0x0C
    if (!tm_ptrs || !tm_ptrs[15] || tm_cnts[15] <= 0) return nullptr;
    const uint32_t cur_date_u32 = *reinterpret_cast<const uint32_t*>(0x014EAB34u + 4u);
    if (__builtin_expect(g_staff_bucket_idx.valid &&
                         g_staff_bucket_idx.orig_base      == tm_ptrs[15] &&
                         g_staff_bucket_idx.count          == tm_cnts[15] &&
                         g_staff_bucket_idx.people_arr     == people_arr &&
                         g_staff_bucket_idx.people_data    == people_arr->data &&
                         g_staff_bucket_idx.people_count   == people_arr->count &&
                         g_staff_bucket_idx.built_date_u32 == cur_date_u32, 1)) {
        return &g_staff_bucket_idx;
    }
    if (perf_staff_bkt_build_v57(&g_staff_bucket_idx, tm_ptrs[15], tm_cnts[15],
                                 people_arr, VA_STEP_ARR_AT_FAST, cur_date_u32, &g_stat_staff_builds)) {
        g_stat_staff_entries = static_cast<uint32_t>(g_staff_bucket_idx.count);
        return &g_staff_bucket_idx;
    }
    return nullptr;
}

static void* __cdecl perf_staff_loop3_find_next_live_v57(uint8_t* frame) {
    const uint8_t* db = *reinterpret_cast<const uint8_t* const*>(frame + 0x50);
    const StepArray* arr = db ? *reinterpret_cast<const StepArray* const*>(db + 4) : nullptr;
    StaffBucketFlatIndexV57* sidx = g_speedup_fast_staff_bucket_index ? perf_staff_bucket_index_ensure_live(arr) : nullptr;
    using TeamNat2Fn    = void*   (__thiscall*)(void*);
    using LeagueClubFn  = void*   (__thiscall*)(void*);
    using DaysSinceFn   = int32_t (__thiscall*)(const void*, const void*);
    using Vt1D8BodyFn   = uint8_t (__thiscall*)(const void*);
    return perf_staff_loop3_find_next_core_v57(
        frame, sidx, g_in_new_game_preseason,
        VA_STEP_ARR_AT_FAST, 0x0049A540u,
        [](void* tm) -> void* { return hook_team_get_nation(tm); },
        [](void* tm) -> void* { return reinterpret_cast<TeamNat2Fn>(0x00A18D10u)(tm); },
        [](void* ct) -> void* { return reinterpret_cast<LeagueClubFn>(0x00A6BFF0u)(ct); },
        [](const void* dt_ptr) -> int32_t {
            return reinterpret_cast<DaysSinceFn>(0x00C56210u)(reinterpret_cast<const void*>(0x014EAB34u), dt_ptr);
        },
        [](const uint8_t* p) -> uint8_t { return reinterpret_cast<Vt1D8BodyFn>(0x007CA800u)(p); },
        &g_stat_staff_skips, &g_stat_bkt_qhits);
}

static bool perf_install_staff_loop3_bridge_v57() {
    static const uint8_t b_l3[9] = { 0x8B, 0x01, 0x8B, 0x54, 0x24, 0x50, 0x8B, 0x4A, 0x04 };
    if (!verify_bytes(0x0078DD53u, b_l3, sizeof(b_l3))) return false;
    if (!g_tramp_page) {
        g_tramp_page = reinterpret_cast<uint8_t*>(
            VirtualAlloc(nullptr, TRAMP_PAGE_SIZE, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
        if (!g_tramp_page) return false;
    }
    if (g_tramp_used + 64u > TRAMP_PAGE_SIZE) return false;
    uint8_t* stub = g_tramp_page + g_tramp_used;
    size_t pos = 0u;
    // mov eax, esp; push eax
    stub[pos++] = 0x89; stub[pos++] = 0xE0;
    stub[pos++] = 0x50;
    // call perf_staff_loop3_find_next_live_v57
    stub[pos++] = 0xE8;
    int32_t rel_call = static_cast<int32_t>(
        reinterpret_cast<uintptr_t>(&perf_staff_loop3_find_next_live_v57) - (reinterpret_cast<uintptr_t>(stub) + pos + 4u));
    memcpy(stub + pos, &rel_call, 4); pos += 4u;
    // add esp, 4; test eax, eax
    stub[pos++] = 0x83; stub[pos++] = 0xC4; stub[pos++] = 0x04;
    stub[pos++] = 0x85; stub[pos++] = 0xC0;
    // jz 0x0078E2ED (exhausted!)
    stub[pos++] = 0x0F; stub[pos++] = 0x84;
    int32_t rel_exh = static_cast<int32_t>(0x0078E2EDu - (reinterpret_cast<uintptr_t>(stub) + pos + 4u));
    memcpy(stub + pos, &rel_exh, 4); pos += 4u;
    // mov esi, eax; mov ebp, [esp+0x1C]; mov ebx, [esp+0x24]; mov edi, [esp+0x14]
    stub[pos++] = 0x89; stub[pos++] = 0xC6;
    stub[pos++] = 0x8B; stub[pos++] = 0x6C; stub[pos++] = 0x24; stub[pos++] = 0x1C;
    stub[pos++] = 0x8B; stub[pos++] = 0x5C; stub[pos++] = 0x24; stub[pos++] = 0x24;
    stub[pos++] = 0x8B; stub[pos++] = 0x7C; stub[pos++] = 0x24; stub[pos++] = 0x14;
    // jmp 0x0078DF9C (PASS!)
    stub[pos++] = 0xE9;
    int32_t rel_pass = static_cast<int32_t>(0x0078DF9Cu - (reinterpret_cast<uintptr_t>(stub) + pos + 4u));
    memcpy(stub + pos, &rel_pass, 4); pos += 4u;

    g_tramp_used = (g_tramp_used + pos + 15u) & ~size_t(15);

    uint8_t jmp_buf[9];
    jmp_buf[0] = 0xE9;
    int32_t rel_entry = static_cast<int32_t>(reinterpret_cast<uintptr_t>(stub) - (0x0078DD53u + 5u));
    memcpy(jmp_buf + 1, &rel_entry, 4);
    for (size_t i = 5u; i < sizeof(jmp_buf); ++i) jmp_buf[i] = 0x90;
    return patch_code_bytes(0x0078DD53u, jmp_buf, sizeof(jmp_buf));
}

// ============================================================================
// 4. Lightweight EIP Hotspot Histogram + v36 Startup / New Game Phase Profiler
// ============================================================================
static constexpr uint32_t PERF_EIP_SLOTS         = 1024u;
static constexpr uint32_t PERF_STARTUP_EIP_SLOTS = 2048u; // 64-byte aligned buckets for startup precision

struct PerfEipBucket {
    uint32_t addr;
    uint32_t hits;
};

static PerfEipBucket g_perf_eip_buckets[PERF_EIP_SLOTS]                 = {};
static uint32_t      g_perf_eip_total                                   = 0;

static PerfEipBucket g_startup_eip_buckets[PERF_STARTUP_EIP_SLOTS]      = {};
static volatile uint32_t g_startup_eip_total                            = 0;
static volatile bool     g_startup_flushed                              = false;

static constexpr uint32_t PERF_BOOT_EIP_SLOTS                           = 1024u;
static PerfEipBucket g_boot_eip_buckets[PERF_BOOT_EIP_SLOTS]            = {};
static volatile uint32_t g_boot_eip_total                               = 0;
static volatile bool     g_boot_flushed                                 = false;
static uint64_t          g_boot_t0_qpc                                  = 0;

enum StartupPhaseId : int {
    PHASE_SRV_CLI_DB    = 0,  // DATABASE::load_server_or_client (0x00A12120)
    PHASE_LANG_TOC      = 1,  // DATABASE::load_lang_toc         (0x009E56B0)
    PHASE_LANG_LOAD     = 2,  // DATABASE::load_lang_one         (0x009E1DD0)
    PHASE_PL_HIST_IDX   = 3,  // DATABASE::load_pl_hist_index    (0x009E5860)
    PHASE_PEOPLE_DB     = 4,  // DATABASE::load_people_db native (0x00A11060)
    PHASE_POST_LOAD_MOD = 5,  // DLL Modules 14/15 post-load     (inside 0x00A11060)
    PHASE_PRUNE_CLUBS   = 6,  // DATABASE::prune_unused_clubs    (0x009FC720)
    PHASE_POP_SQUADS    = 7,  // DATABASE::populate_squads/regen (0x00A01840)
    PHASE_INIT_ENTITIES = 8,  // DATABASE::init_entities         (0x009E74F0)
    PHASE_SETUP_COMPS   = 9,  // RGM::setup_new_game / calendars (0x00AE2A00)
    PHASE_NEW_GAME_TOT  = 10, // GAME::create_new_game total     (0x00463310)
    PHASE_COUNT         = 11
};

static const char* const kStartupPhaseNames[PHASE_COUNT] = {
    "server_client_db", "lang_db_toc", "lang_db_load", "pl_hist_index",
    "people_db_read",   "post_load_mods", "prune_clubs", "populate_squads",
    "init_entities",    "setup_comps", "create_new_game_total"
};

struct StartupPhaseStat {
    uint64_t ticks;
    uint32_t calls;
};
static StartupPhaseStat g_startup_phases[PHASE_COUNT] = {};
static uint64_t g_startup_snap_find = 0, g_startup_snap_lf = 0;
static uint64_t g_startup_snap_builds = 0, g_startup_snap_bsearch = 0, g_startup_snap_appends = 0;
static uint64_t g_startup_snap_rtti = 0, g_startup_snap_rtti_hit = 0;
static uint64_t g_startup_snap_new  = 0, g_startup_snap_free = 0;
static uint64_t g_startup_snap_ram_b = 0, g_startup_snap_ram_ref = 0, g_startup_snap_prim = 0;
static uint64_t g_startup_snap_wfs_ok = 0, g_startup_snap_wfs_fail = 0;
static uint64_t g_startup_snap_mfo = 0, g_startup_snap_attr = 0, g_startup_snap_wattr = 0;
static uint64_t g_startup_snap_ppos = 0, g_startup_snap_xelig = 0;
static uint64_t g_startup_snap_ct  = 0, g_startup_snap_pclub = 0, g_startup_snap_int = 0;
static uint64_t g_startup_snap_cmt_vopen = 0, g_startup_snap_cmt_rb_vopen = 0, g_startup_snap_cmt_rw = 0, g_startup_snap_cmt_fl = 0;
static uint64_t g_startup_snap_bkt_bld = 0, g_startup_snap_bkt_skp = 0, g_startup_snap_bkt_qhit = 0;
static uint64_t g_startup_snap_stf_bld = 0, g_startup_snap_stf_skp = 0, g_startup_snap_eval = 0;

static void perf_reset_startup_stats() {
    memset(g_startup_phases, 0, sizeof(g_startup_phases));
    memset(g_startup_eip_buckets, 0, sizeof(g_startup_eip_buckets));
    g_startup_eip_total     = 0;
    g_startup_flushed       = false;
    g_startup_snap_find     = g_stat_find_calls;
    g_startup_snap_lf       = g_stat_find_lockfree;
    g_startup_snap_builds   = g_stat_find_builds;
    g_startup_snap_bsearch  = g_stat_find_bsearch;
    g_startup_snap_appends  = g_stat_find_appends;
    g_startup_snap_rtti     = g_stat_rtti_calls;
    g_startup_snap_rtti_hit = g_stat_rtti_hits;
    g_startup_snap_new      = g_stat_direct_new;
    g_startup_snap_free     = g_stat_direct_free;
    g_startup_snap_ram_b    = g_stat_ram_bytes_read;
    g_startup_snap_ram_ref  = g_stat_ram_refills;
    g_startup_snap_prim     = g_stat_fast_prim_reads;
    g_startup_snap_wfs_ok   = g_stat_wfsopen_ok;
    g_startup_snap_wfs_fail = g_stat_wfsopen_fail;
    g_startup_snap_mfo      = g_stat_mmap_fast_opens;
    g_startup_snap_attr     = g_stat_fast_attr_hits;
    g_startup_snap_wattr    = g_stat_fast_attr_weighted;
    g_startup_snap_ppos     = g_stat_fast_plays_pos_hits;
    g_startup_snap_xelig    = g_stat_fast_xfer_elig_hits;
    g_startup_snap_ct       = g_stat_fast_contract_hits;
    g_startup_snap_pclub    = g_stat_fast_person_club_hits;
    g_startup_snap_int      = g_stat_fast_intern_hits;
    g_startup_snap_cmt_vopen   = g_stat_cmt_vopens;
    g_startup_snap_cmt_rb_vopen= g_stat_cmt_rb_vopens;
    g_startup_snap_cmt_rw      = g_stat_cmt_rw_ops;
    g_startup_snap_cmt_fl   = g_stat_cmt_flushes;
    g_startup_snap_bkt_bld  = g_stat_bkt_builds;
    g_startup_snap_bkt_skp  = g_stat_bkt_skips;
    g_startup_snap_bkt_qhit = g_stat_bkt_qhits;
    g_startup_snap_stf_bld  = g_stat_staff_builds;
    g_startup_snap_stf_skp  = g_stat_staff_skips;
    g_startup_snap_eval     = g_stat_fast_eval_hits;
}

static bool perf_startup_phase_in_progress() {
    return g_startup_active_depth > 0;
}

static inline bool perf_is_startup_sampling_active() {
    if (!g_speedup_startup_profile || !g_speedup_eip_sampler) return false;
    if (g_startup_active_depth > 0) return true;
    return !g_boot_flushed;
}

static void perf_eip_insert_bucket(PerfEipBucket* tbl, uint32_t slots, uint32_t align_mask,
                                   uint32_t shift, uint32_t pc, volatile uint32_t* total) {
    uint32_t b = pc & align_mask;
    uint32_t idx = (b >> shift) * 2654435761u;
    idx &= (slots - 1u);
    for (uint32_t p = 0; p < 16u; ++p) {
        uint32_t s = (idx + p) & (slots - 1u);
        if (tbl[s].addr == b) {
            ++tbl[s].hits;
            if (total) ++(*total);
            return;
        }
        if (tbl[s].addr == 0) {
            tbl[s].addr = b;
            tbl[s].hits = 1;
            if (total) ++(*total);
            return;
        }
    }
}

static int perf_extract_top_eip(PerfEipBucket* tbl, uint32_t slots, PerfEipBucket* out, int max_k, bool reset_tbl) {
    memset(out, 0, sizeof(PerfEipBucket) * static_cast<size_t>(max_k));
    for (uint32_t i = 0; i < slots; ++i) {
        if (tbl[i].hits == 0) continue;
        PerfEipBucket cur = tbl[i];
        if (reset_tbl) { tbl[i].addr = 0; tbl[i].hits = 0; }
        for (int k = 0; k < max_k; ++k) {
            if (cur.hits > out[k].hits) {
                for (int m = max_k - 1; m > k; --m) out[m] = out[m - 1];
                out[k] = cur;
                break;
            }
        }
    }
    int n = 0;
    while (n < max_k && out[n].hits > 0) ++n;
    return n;
}

static void perf_record_eip_sample(uint32_t pc) {
    if (!g_mem_perf_log || !g_speedup_eip_sampler || pc == 0) return;
    if (g_speedup_startup_profile && g_startup_active_depth > 0) {
        perf_eip_insert_bucket(g_startup_eip_buckets, PERF_STARTUP_EIP_SLOTS, ~0x3Fu, 6u, pc, &g_startup_eip_total);
    } else if (g_speedup_startup_profile && !g_boot_flushed) {
        perf_eip_insert_bucket(g_boot_eip_buckets, PERF_BOOT_EIP_SLOTS, ~0x3Fu, 6u, pc, &g_boot_eip_total);
    } else {
        perf_eip_insert_bucket(g_perf_eip_buckets, PERF_EIP_SLOTS, ~0xFFu, 8u, pc, &g_perf_eip_total);
    }
}

static void perf_format_addr_mod(uint32_t addr, char* out, size_t cap) {
    if (addr >= 0x00400000u && addr < 0x01600000u) {
        snprintf(out, cap, "0x%08X(exe+0x%X)", addr, addr - 0x00400000u);
        return;
    }
    HMODULE mod = nullptr;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCSTR>(static_cast<uintptr_t>(addr)), &mod) && mod) {
        char mpath[MAX_PATH] = {};
        if (GetModuleFileNameA(mod, mpath, MAX_PATH) > 0) {
            const char* bn = strrchr(mpath, '\\');
            bn = bn ? (bn + 1) : mpath;
            uintptr_t off = static_cast<uintptr_t>(addr) - reinterpret_cast<uintptr_t>(mod);
            snprintf(out, cap, "0x%08X(%s+0x%X)", addr, bn, static_cast<unsigned>(off));
            return;
        }
    }
    snprintf(out, cap, "0x%08X", addr);
}

static void perf_write_profile_line(const char* line) {
    char path[MAX_PATH] = {};
    HMODULE self = nullptr;
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       reinterpret_cast<LPCSTR>(&perf_write_profile_line), &self);
    if (!self || GetModuleFileNameA(self, path, MAX_PATH) == 0) return;
    char* sl = strrchr(path, '\\');
    if (!sl) return;
    strcpy(sl + 1, "perf_profile.log");
    FILE* f = fopen(path, "a");
    if (f) {
        SYSTEMTIME st; GetLocalTime(&st);
        fprintf(f, "[%04u-%02u-%02u %02u:%02u:%02u.%03u] %s\n",
                st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond, st.wMilliseconds, line);
        fclose(f);
    }
}

static uint64_t perf_phase_enter(int phase_id) {
    if (!g_speedup_startup_profile) return 0;
    if (phase_id >= 0 && phase_id < PHASE_COUNT) {
        InterlockedIncrement(&g_startup_active_depth);
    }
    return perf_qpc_now();
}

static void perf_phase_leave(int phase_id, uint64_t t0) {
    if (!g_speedup_startup_profile || t0 == 0) return;
    uint64_t dt = perf_qpc_now() - t0;
    if (phase_id >= 0 && phase_id < PHASE_COUNT) {
        g_startup_phases[phase_id].ticks += dt;
        g_startup_phases[phase_id].calls += 1u;
        InterlockedDecrement(&g_startup_active_depth);
    }
}

static void perf_format_startup_top10(PerfEipBucket* tbl, uint32_t slots, uint32_t tot_s,
                                      char* out, size_t out_cap, bool reset_tbl) {
    PerfEipBucket top[10];
    int n = perf_extract_top_eip(tbl, slots, top, 10, reset_tbl);
    if (tot_s == 0 || n == 0) {
        snprintf(out, out_cap, "none");
        return;
    }
    size_t pos = 0;
    out[0] = '\0';
    for (int k = 0; k < n && pos + 32 < out_cap; ++k) {
        char mstr[64];
        perf_format_addr_mod(top[k].addr, mstr, sizeof(mstr));
        double pct = 100.0 * static_cast<double>(top[k].hits) / static_cast<double>(tot_s);
        pos += static_cast<size_t>(snprintf(out + pos, out_cap - pos, "%s#%d %s=%u(%.1f%%)",
                                            k ? ", " : "", k + 1, mstr, top[k].hits, pct));
    }
}

static void perf_flush_boot_profile(const char* trigger_tag) {
    if (!g_mem_perf_log || !g_speedup_startup_profile || g_boot_flushed) return;
    g_boot_flushed = true;
    const double boot_s = (g_boot_t0_qpc > 0) ? (perf_qpc_ms(perf_qpc_now() - g_boot_t0_qpc) / 1000.0) : 0.0;
    static GetPmiFn pmi = reinterpret_cast<GetPmiFn>(GetProcAddress(GetModuleHandleA("kernel32.dll"), "K32GetProcessMemoryInfo"));
    MemPmc pmc{}; pmc.cb = sizeof(pmc);
    double mem_mb = (pmi && pmi(GetCurrentProcess(), &pmc, sizeof(pmc))) ? pmc.PagefileUsage / 1048576.0 : 0.0;
    char wfs_top[256] = "none";
    perf_wfs_format_top4(wfs_top, sizeof(wfs_top), true);
    char line1[896];
    snprintf(line1, sizeof(line1),
             "BOOT_PROFILE[%s] wall=%.2fs mem=%.0fMB wfs=%llu/%llu[%s] findEx=%u dirSkip=%u intIdx=%llu/%llu symMap=%llu/%llu streq=%llu setdt=%llu sfolder=%llu/%llu new/free=%llu/%llu rtti=%llu(hit=%.1f%%)",
             trigger_tag, boot_s, mem_mb,
             static_cast<unsigned long long>(g_stat_wfsopen_ok),
             static_cast<unsigned long long>(g_stat_wfsopen_fail), wfs_top,
             g_stat_fast_find_ex_calls, g_stat_fast_dir_skips,
             static_cast<unsigned long long>(g_stat_fast_intern_idx_hits),
             static_cast<unsigned long long>(g_stat_fast_intern_idx_ins),
             static_cast<unsigned long long>(g_stat_fast_sym_map_hits),
             static_cast<unsigned long long>(g_stat_fast_sym_map_ins),
             static_cast<unsigned long long>(g_stat_fast_streq_hits),
             static_cast<unsigned long long>(g_stat_fast_setdate_hits),
             static_cast<unsigned long long>(g_stat_fast_sfolder_hits),
             static_cast<unsigned long long>(g_stat_fast_sfolder_misses),
             static_cast<unsigned long long>(g_stat_direct_new),
             static_cast<unsigned long long>(g_stat_direct_free),
             static_cast<unsigned long long>(g_stat_rtti_calls),
             g_stat_rtti_calls ? (100.0 * g_stat_rtti_hits / g_stat_rtti_calls) : 0.0);
    perf_write_profile_line(line1);
    uint32_t tot_s = g_boot_eip_total;
    g_boot_eip_total = 0;
    char top10[900];
    perf_format_startup_top10(g_boot_eip_buckets, PERF_BOOT_EIP_SLOTS, tot_s, top10, sizeof(top10), true);
    char line2[1024];
    snprintf(line2, sizeof(line2), "BOOT_TOP10_EIP[%u samples @40Hz, 64B]: %s", tot_s, top10);
    perf_write_profile_line(line2);
    log_newgame_diag("%s", line1);
    log_newgame_diag("%s", line2);
}

static void perf_flush_startup_profile(const char* trigger_tag) {
    if (!g_boot_flushed) perf_flush_boot_profile("BEFORE_STARTUP");
    if (!g_mem_perf_log || !g_speedup_startup_profile || g_startup_flushed) return;
    g_startup_flushed = true;

    double ms[PHASE_COUNT];
    for (int i = 0; i < PHASE_COUNT; ++i) ms[i] = perf_qpc_ms(g_startup_phases[i].ticks);
    double ng_sub_ms = ms[PHASE_PEOPLE_DB] + ms[PHASE_POST_LOAD_MOD] + ms[PHASE_PRUNE_CLUBS] +
                       ms[PHASE_POP_SQUADS] + ms[PHASE_INIT_ENTITIES] + ms[PHASE_SETUP_COMPS];
    double presim_ms = (ms[PHASE_NEW_GAME_TOT] > ng_sub_ms) ? (ms[PHASE_NEW_GAME_TOT] - ng_sub_ms) : 0.0;
    double grand_ms  = ms[PHASE_SRV_CLI_DB] + ms[PHASE_NEW_GAME_TOT];

    uint64_t df   = g_stat_find_calls     - g_startup_snap_find;
    uint64_t dlf  = g_stat_find_lockfree  - g_startup_snap_lf;
    uint64_t dbld = g_stat_find_builds    - g_startup_snap_builds;
    uint64_t dbs  = g_stat_find_bsearch   - g_startup_snap_bsearch;
    uint64_t dapp = g_stat_find_appends   - g_startup_snap_appends;
    uint64_t dr   = g_stat_rtti_calls     - g_startup_snap_rtti;
    uint64_t drh  = g_stat_rtti_hits      - g_startup_snap_rtti_hit;
    uint64_t dn   = g_stat_direct_new     - g_startup_snap_new;
    uint64_t dfr  = g_stat_direct_free    - g_startup_snap_free;
    uint64_t dram = g_stat_ram_bytes_read - g_startup_snap_ram_b;
    uint64_t dref = g_stat_ram_refills    - g_startup_snap_ram_ref;
    uint64_t dprm = g_stat_fast_prim_reads- g_startup_snap_prim;
    uint64_t dwok = g_stat_wfsopen_ok     - g_startup_snap_wfs_ok;
    uint64_t dwfl = g_stat_wfsopen_fail   - g_startup_snap_wfs_fail;
    uint64_t dmfo  = g_stat_mmap_fast_opens       - g_startup_snap_mfo;
    uint64_t datr  = g_stat_fast_attr_hits        - g_startup_snap_attr;
    uint64_t dwatr = g_stat_fast_attr_weighted    - g_startup_snap_wattr;
    uint64_t dppos = g_stat_fast_plays_pos_hits   - g_startup_snap_ppos;
    uint64_t dxel  = g_stat_fast_xfer_elig_hits   - g_startup_snap_xelig;
    uint64_t dct   = g_stat_fast_contract_hits    - g_startup_snap_ct;
    uint64_t dpcl  = g_stat_fast_person_club_hits - g_startup_snap_pclub;
    uint64_t dint  = g_stat_fast_intern_hits      - g_startup_snap_int;
    uint64_t dcmto = g_stat_cmt_vopens            - g_startup_snap_cmt_vopen;
    uint64_t dcmtrb= g_stat_cmt_rb_vopens         - g_startup_snap_cmt_rb_vopen;
    uint64_t dcmtr = g_stat_cmt_rw_ops            - g_startup_snap_cmt_rw;
    uint64_t dcmtf = g_stat_cmt_flushes           - g_startup_snap_cmt_fl;
    uint64_t dbktb = g_stat_bkt_builds            - g_startup_snap_bkt_bld;
    uint64_t dbkts = g_stat_bkt_skips             - g_startup_snap_bkt_skp;
    uint64_t dqhit = g_stat_bkt_qhits             - g_startup_snap_bkt_qhit;
    uint64_t dstfb = g_stat_staff_builds          - g_startup_snap_stf_bld;
    uint64_t dstfs = g_stat_staff_skips           - g_startup_snap_stf_skp;
    uint64_t deval = g_stat_fast_eval_hits        - g_startup_snap_eval;

    // v55: Release startup-only lang_db.dat mmap immediately once New Game creation finishes
    ram_unmap_startup_only_mmaps();

    static GetPmiFn pmi = reinterpret_cast<GetPmiFn>(GetProcAddress(GetModuleHandleA("kernel32.dll"), "K32GetProcessMemoryInfo"));
    MemPmc pmc{}; pmc.cb = sizeof(pmc);
    double mem_mb = (pmi && pmi(GetCurrentProcess(), &pmc, sizeof(pmc))) ? pmc.PagefileUsage / 1048576.0 : 0.0;

    char wfs_top[192] = "none";
    perf_wfs_format_top4(wfs_top, sizeof(wfs_top), true);

    char line1[1600];
    snprintf(line1, sizeof(line1),
             "STARTUP[%s] total=%.2fs (srv_cli=%.2fs new_game=%.2fs) mem=%.0fMB alloc=%s | "
             "db_ram=%d(mmap=%u/%u vopen=%llu full=%u win=%u read=%.1fMB refills=%llu prim=%llu priv=%.1fMB) | "
             "cmt_ram(vopen=%llu rb=%llu rw=%llu fl=%llu mb=%.1f) | bkt_idx(bld=%llu skp=%llu qhit=%llu ent=%u) staff_idx(bld=%llu skp=%llu ent=%u) eval=%llu | "
             "wfs=%llu/%llu[%s] | fast(attr=%llu wattr=%llu ppos=%llu xelig=%llu ct=%llu pclub=%llu int=%llu) | new/free=%llu/%llu find=%llu(lf=%.0f%% bld=%llu bs=%llu app=%llu) rtti=%llu(hit=%.1f%%)",
             trigger_tag, grand_ms / 1000.0, ms[PHASE_SRV_CLI_DB] / 1000.0, ms[PHASE_NEW_GAME_TOT] / 1000.0,
             mem_mb, g_mem_mimalloc ? "mimalloc" : "windows",
             g_speedup_db_ram_cache ? 1 : 0, g_stat_mmap_maps, g_stat_mmap_hits,
             static_cast<unsigned long long>(dmfo),
             g_stat_ram_files_full, g_stat_ram_files_win,
             dram / 1048576.0, static_cast<unsigned long long>(dref), static_cast<unsigned long long>(dprm),
             g_stat_ram_cur_bytes / 1048576.0,
             static_cast<unsigned long long>(dcmto), static_cast<unsigned long long>(dcmtrb),
             static_cast<unsigned long long>(dcmtr), static_cast<unsigned long long>(dcmtf), g_cmt_total_bytes / 1048576.0,
             static_cast<unsigned long long>(dbktb), static_cast<unsigned long long>(dbkts),
             static_cast<unsigned long long>(dqhit), g_stat_bkt_entries,
             static_cast<unsigned long long>(dstfb), static_cast<unsigned long long>(dstfs), g_stat_staff_entries,
             static_cast<unsigned long long>(deval),
             static_cast<unsigned long long>(dwok), static_cast<unsigned long long>(dwfl), wfs_top,
             static_cast<unsigned long long>(datr), static_cast<unsigned long long>(dwatr),
             static_cast<unsigned long long>(dppos), static_cast<unsigned long long>(dxel),
             static_cast<unsigned long long>(dct), static_cast<unsigned long long>(dpcl),
             static_cast<unsigned long long>(dint),
             static_cast<unsigned long long>(dn), static_cast<unsigned long long>(dfr),
             static_cast<unsigned long long>(df), df ? (100.0 * dlf / df) : 0.0,
             static_cast<unsigned long long>(dbld), static_cast<unsigned long long>(dbs),
             static_cast<unsigned long long>(dapp),
             static_cast<unsigned long long>(dr), dr ? (100.0 * drh / dr) : 0.0);
    perf_write_profile_line(line1);

    char line2[640];
    snprintf(line2, sizeof(line2),
             "STARTUP_PHASES(ms): srv_cli=%.0f(x%u) [lang_toc=%.0f lang_load=%.0f(x%u) pl_hist_idx=%.0f] | "
             "people_db=%.0f post_load_mods=%.0f prune_clubs=%.0f populate_squads=%.0f init_entities=%.0f setup_comps=%.0f preseason_other=%.0f",
             ms[PHASE_SRV_CLI_DB], g_startup_phases[PHASE_SRV_CLI_DB].calls,
             ms[PHASE_LANG_TOC], ms[PHASE_LANG_LOAD], g_startup_phases[PHASE_LANG_LOAD].calls, ms[PHASE_PL_HIST_IDX],
             ms[PHASE_PEOPLE_DB], ms[PHASE_POST_LOAD_MOD], ms[PHASE_PRUNE_CLUBS],
             ms[PHASE_POP_SQUADS], ms[PHASE_INIT_ENTITIES], ms[PHASE_SETUP_COMPS], presim_ms);
    perf_write_profile_line(line2);

    uint32_t tot_s = g_startup_eip_total;
    g_startup_eip_total = 0;
    char top10[900];
    perf_format_startup_top10(g_startup_eip_buckets, PERF_STARTUP_EIP_SLOTS, tot_s, top10, sizeof(top10), true);
    char line3[1024];
    snprintf(line3, sizeof(line3), "STARTUP_TOP10_EIP[%u samples @40Hz, 64B]: %s", tot_s, top10);
    perf_write_profile_line(line3);

    log_newgame_diag("%s", line1);
    log_newgame_diag("%s", line2);
    log_newgame_diag("%s", line3);
}

static void perf_flush_7day_summary(uint32_t date, double cpu_s, double wall_s, double mem_mb) {
    if (!g_mem_perf_log) return;
    static uint64_t prev_find = 0, prev_lf = 0, prev_bld = 0, prev_rtti = 0, prev_rtti_hit = 0, prev_new = 0, prev_free = 0;
    static uint64_t prev_wfs_ok = 0, prev_wfs_fail = 0, prev_mfo = 0, prev_attr = 0, prev_wattr = 0;
    static uint64_t prev_ppos = 0, prev_xel = 0, prev_ct = 0, prev_pclub = 0;
    static uint64_t prev_sf = 0, prev_forgn = 0, prev_ail1 = 0, prev_ail2 = 0, prev_pfor = 0, prev_cwant = 0;
    static uint64_t prev_cper = 0, prev_l2cs = 0, prev_iidx = 0, prev_sym = 0;
    static uint64_t prev_cmto = 0, prev_cmtrb = 0, prev_cmtr = 0, prev_blit2d = 0, prev_aihlp = 0;
    static uint64_t prev_bktb = 0, prev_bkts = 0, prev_qhit = 0, prev_stfb = 0, prev_stfs = 0, prev_eval = 0;
    uint64_t cur_find = g_stat_find_calls, cur_lf = g_stat_find_lockfree, cur_bld = g_stat_find_builds;
    uint64_t cur_rtti = g_stat_rtti_calls, cur_rh = g_stat_rtti_hits;
    uint64_t cur_new  = g_stat_direct_new, cur_fr = g_stat_direct_free;
    uint64_t cur_wok  = g_stat_wfsopen_ok, cur_wfl = g_stat_wfsopen_fail;
    uint64_t cur_mfo  = g_stat_mmap_fast_opens, cur_attr = g_stat_fast_attr_hits, cur_wattr = g_stat_fast_attr_weighted;
    uint64_t cur_ppos = g_stat_fast_plays_pos_hits, cur_xel = g_stat_fast_xfer_elig_hits;
    uint64_t cur_ct   = g_stat_fast_contract_hits, cur_pclub = g_stat_fast_person_club_hits;
    uint64_t cur_sf   = g_stat_fast_sfolder_hits, cur_forgn = g_stat_fast_foreign_hits;
    uint64_t cur_ail1 = g_stat_fast_ai_loop1_skips, cur_ail2 = g_stat_fast_ai_loop2_skips;
    uint64_t cur_pfor = g_stat_fast_pforeign_hits, cur_cwant = g_stat_fast_cwants_hits;
    uint64_t cur_cper = g_stat_fast_cperson_hits, cur_l2cs = g_stat_fast_loop2_club_skips;
    uint64_t cur_iidx = g_stat_fast_intern_idx_hits + g_stat_fast_intern_idx_ins;
    uint64_t cur_sym  = g_stat_fast_sym_map_hits + g_stat_fast_sym_map_ins;
    uint64_t cur_cmto = g_stat_cmt_vopens, cur_cmtrb = g_stat_cmt_rb_vopens, cur_cmtr = g_stat_cmt_rw_ops;
    uint64_t cur_b2d  = g_stat_fast_2d_blit_calls, cur_aih = g_stat_fast_ai_helper_hits;
    uint64_t cur_bktb = g_stat_bkt_builds, cur_bkts = g_stat_bkt_skips, cur_qhit = g_stat_bkt_qhits;
    uint64_t cur_stfb = g_stat_staff_builds, cur_stfs = g_stat_staff_skips, cur_eval = g_stat_fast_eval_hits;

    uint64_t df = cur_find - prev_find, dlf = cur_lf - prev_lf, dbld = cur_bld - prev_bld;
    uint64_t dr = cur_rtti - prev_rtti, drh = cur_rh - prev_rtti_hit;
    uint64_t dn = cur_new  - prev_new,  dfr = cur_fr - prev_free;
    uint64_t dwok = cur_wok - prev_wfs_ok, dwfl = cur_wfl - prev_wfs_fail;
    uint64_t dmfo = cur_mfo - prev_mfo, datr = cur_attr - prev_attr, dwatr = cur_wattr - prev_wattr;
    uint64_t dppos = cur_ppos - prev_ppos, dxel = cur_xel - prev_xel;
    uint64_t dct = cur_ct - prev_ct, dpcl = cur_pclub - prev_pclub;
    uint64_t dsf = cur_sf - prev_sf, dfor = cur_forgn - prev_forgn;
    uint64_t dail1 = cur_ail1 - prev_ail1, dail2 = cur_ail2 - prev_ail2;
    uint64_t dpfor = cur_pfor - prev_pfor, dcwant = cur_cwant - prev_cwant;
    uint64_t dcper = cur_cper - prev_cper, dl2cs = cur_l2cs - prev_l2cs;
    uint64_t diidx = cur_iidx - prev_iidx, dsym  = cur_sym  - prev_sym;
    uint64_t dcmto = cur_cmto - prev_cmto, dcmtrb = cur_cmtrb - prev_cmtrb, dcmtr = cur_cmtr - prev_cmtr;
    uint64_t db2d  = cur_b2d  - prev_blit2d, daih = cur_aih - prev_aihlp;
    uint64_t dbktb = cur_bktb - prev_bktb,   dbkts = cur_bkts - prev_bkts, dqhit = cur_qhit - prev_qhit;
    uint64_t dstfb = cur_stfb - prev_stfb,   dstfs = cur_stfs - prev_stfs, deval = cur_eval - prev_eval;
    prev_find = cur_find; prev_lf = cur_lf; prev_bld = cur_bld;
    prev_rtti = cur_rtti; prev_rtti_hit = cur_rh;
    prev_new  = cur_new;  prev_free = cur_fr;
    prev_wfs_ok = cur_wok; prev_wfs_fail = cur_wfl;
    prev_mfo = cur_mfo; prev_attr = cur_attr; prev_wattr = cur_wattr;
    prev_ppos = cur_ppos; prev_xel = cur_xel; prev_ct = cur_ct; prev_pclub = cur_pclub;
    prev_sf = cur_sf; prev_forgn = cur_forgn; prev_ail1 = cur_ail1; prev_ail2 = cur_ail2;
    prev_pfor = cur_pfor; prev_cwant = cur_cwant;
    prev_cper = cur_cper; prev_l2cs = cur_l2cs; prev_iidx = cur_iidx; prev_sym = cur_sym;
    prev_cmto = cur_cmto; prev_cmtrb = cur_cmtrb; prev_cmtr = cur_cmtr; prev_blit2d = cur_b2d; prev_aihlp = cur_aih;
    prev_bktb = cur_bktb; prev_bkts = cur_bkts; prev_qhit = cur_qhit;
    prev_stfb = cur_stfb; prev_stfs = cur_stfs; prev_eval = cur_eval;

    PerfEipBucket top[5] = {};
    int n_top = perf_extract_top_eip(g_perf_eip_buckets, PERF_EIP_SLOTS, top, 5, true);
    uint32_t tot_s = g_perf_eip_total;
    g_perf_eip_total = 0;

    char top_str[192] = "none";
    if (tot_s > 0 && n_top > 0) {
        int pos = 0;
        for (int k = 0; k < n_top; ++k) {
            pos += snprintf(top_str + pos, sizeof(top_str) - static_cast<size_t>(pos),
                            "%s0x%08X(%.0f%%)", k ? ", " : "", top[k].addr,
                            100.0 * static_cast<double>(top[k].hits) / static_cast<double>(tot_s));
        }
    }

    char wfs_top[256] = "none";
    perf_wfs_format_top4(wfs_top, sizeof(wfs_top), true);

    char line[1920];
    snprintf(line, sizeof(line),
             "7D day=%u yr=%u cpu=%.2fs wall=%.1fs mem=%.0fMB alloc=%s new/free=%llu/%llu | "
             "find=%llu(lf=%.0f%% bld=%llu) rtti=%llu(hit=%.1f%%) wfs=%llu/%llu[%s] mmap=%u/%u(vopen=%llu fm_win=%u) cmt(vopen=%llu rb=%llu rw=%llu mb=%.1f) fast(attr=%llu wattr=%llu ppos=%llu xelig=%llu ct=%llu pclub=%llu sf=%llu forgn=%llu pfor=%llu cwant=%llu cper=%llu l2c=%llu iidx=%llu sym=%llu ai1=%llu ai2=%llu bktBld=%llu bktSkp=%llu qhit=%llu stfBld=%llu stfSkp=%llu eval=%llu b2d=%llu aih=%llu) | "
             "save=%ums(%.1fMB->%.1fMB) load=%ums(%.1fMB) | top5_eip[%u]: %s",
             date & 0xFFFFu, date >> 16, cpu_s, wall_s, mem_mb,
             g_mem_mimalloc ? "mimalloc" : "windows",
             static_cast<unsigned long long>(dn), static_cast<unsigned long long>(dfr),
             static_cast<unsigned long long>(df), df ? (100.0 * dlf / df) : 0.0,
             static_cast<unsigned long long>(dbld),
             static_cast<unsigned long long>(dr), dr ? (100.0 * drh / dr) : 0.0,
             static_cast<unsigned long long>(dwok), static_cast<unsigned long long>(dwfl), wfs_top,
             g_stat_mmap_maps, g_stat_mmap_hits, static_cast<unsigned long long>(dmfo), g_stat_save_stream_attaches,
             static_cast<unsigned long long>(dcmto), static_cast<unsigned long long>(dcmtrb), static_cast<unsigned long long>(dcmtr), g_cmt_total_bytes / 1048576.0,
             static_cast<unsigned long long>(datr), static_cast<unsigned long long>(dwatr),
             static_cast<unsigned long long>(dppos), static_cast<unsigned long long>(dxel),
             static_cast<unsigned long long>(dct), static_cast<unsigned long long>(dpcl),
             static_cast<unsigned long long>(dsf), static_cast<unsigned long long>(dfor),
             static_cast<unsigned long long>(dpfor), static_cast<unsigned long long>(dcwant),
             static_cast<unsigned long long>(dcper), static_cast<unsigned long long>(dl2cs),
             static_cast<unsigned long long>(diidx), static_cast<unsigned long long>(dsym),
             static_cast<unsigned long long>(dail1), static_cast<unsigned long long>(dail2),
             static_cast<unsigned long long>(dbktb), static_cast<unsigned long long>(dbkts),
             static_cast<unsigned long long>(dqhit),
             static_cast<unsigned long long>(dstfb), static_cast<unsigned long long>(dstfs),
             static_cast<unsigned long long>(deval),
             static_cast<unsigned long long>(db2d), static_cast<unsigned long long>(daih),
             static_cast<unsigned>(g_last_save_ms), g_last_save_raw_bytes / 1048576.0, g_last_save_comp_bytes / 1048576.0,
             static_cast<unsigned>(g_last_load_ms), g_last_load_raw_bytes / 1048576.0,
             tot_s, top_str);
    perf_write_profile_line(line);
}

// ---- Startup Phase Timer Hooks ---------------------------------------------
using DbLoadSrvCliFn  = uint32_t (__thiscall*)(void*, void*, uint32_t, uint32_t, void*, void*);
using DbLoadLangTocFn = uint32_t (__thiscall*)(void*, void*);
using DbLoadLangOneFn = void*    (__thiscall*)(void*, void*, void*);
using DbLoadPlHistFn  = uint32_t (__thiscall*)(void*, void*, void*);
using DbPruneClubsFn  = uint32_t (__thiscall*)(void*, void*);
using DbPopSquadsFn   = uint32_t (__thiscall*)(void*, void*, uint32_t);
using DbInitEntsFn    = uint32_t (__thiscall*)(void*, void*, void*);
using GameNewGameFn   = uint32_t (__thiscall*)(void*, uint32_t);

static DbLoadSrvCliFn  g_orig_db_load_srv_cli  = nullptr;
static DbLoadLangTocFn g_orig_db_load_lang_toc = nullptr;
static DbLoadLangOneFn g_orig_db_load_lang_one = nullptr;
static DbLoadPlHistFn  g_orig_db_load_pl_hist  = nullptr;
static DbPruneClubsFn  g_orig_db_prune_clubs   = nullptr;
static DbPopSquadsFn   g_orig_db_pop_squads    = nullptr;
static DbInitEntsFn    g_orig_db_init_ents     = nullptr;
static GameNewGameFn   g_orig_game_new_game    = nullptr;

static uint32_t __fastcall hook_prof_load_srv_cli(void* db, void*, void* a1, uint32_t a2, uint32_t a3, void* a4, void* a5) {
    if (g_startup_flushed) perf_reset_startup_stats();
    uint64_t t0 = perf_phase_enter(PHASE_SRV_CLI_DB);
    uint32_t r = g_orig_db_load_srv_cli ? g_orig_db_load_srv_cli(db, a1, a2, a3, a4, a5) : 0;
    perf_phase_leave(PHASE_SRV_CLI_DB, t0);
    // a3 == 0 is the real load pass (a3 == 1 is the progress-count dry-run)
    if (a3 == 0u && (r & 0xFFu) != 0u) {
        if (a2 == 0u) comp_reset_uefa55_retention_counters();
        nl_apply_early_branding_if_active(a2 ? "load_client_db" : "load_server_db");
    }
    return r;
}
static uint32_t __fastcall hook_prof_load_lang_toc(void* db, void*, void* a1) {
    uint64_t t0 = perf_phase_enter(PHASE_LANG_TOC);
    uint32_t r = g_orig_db_load_lang_toc ? g_orig_db_load_lang_toc(db, a1) : 0;
    perf_phase_leave(PHASE_LANG_TOC, t0);
    return r;
}
static void* __fastcall hook_prof_load_lang_one(void* db, void*, void* a1, void* a2) {
    uint64_t t0 = perf_phase_enter(PHASE_LANG_LOAD);
    void* r = g_orig_db_load_lang_one ? g_orig_db_load_lang_one(db, a1, a2) : nullptr;
    perf_phase_leave(PHASE_LANG_LOAD, t0);
    // Re-apply UEFA Nations League branding immediately after lang_db.dat overwrites COMP(131306) strings!
    nl_apply_early_branding_if_active("load_lang_one");
    return r;
}
static uint32_t __fastcall hook_prof_load_pl_hist(void* db, void*, void* a1, void* a2) {
    uint64_t t0 = perf_phase_enter(PHASE_PL_HIST_IDX);
    uint32_t r = g_orig_db_load_pl_hist ? g_orig_db_load_pl_hist(db, a1, a2) : 0;
    perf_phase_leave(PHASE_PL_HIST_IDX, t0);
    return r;
}
static uint32_t __fastcall hook_prof_prune_clubs(void* db, void*, void* a1) {
    uint64_t t0 = perf_phase_enter(PHASE_PRUNE_CLUBS);
    uint32_t r = g_orig_db_prune_clubs ? g_orig_db_prune_clubs(db, a1) : 0;
    perf_phase_leave(PHASE_PRUNE_CLUBS, t0);
    return r;
}
static uint32_t __fastcall hook_prof_pop_squads(void* db, void*, void* a1, uint32_t a2) {
    uint64_t t0 = perf_phase_enter(PHASE_POP_SQUADS);
    uint32_t r = g_orig_db_pop_squads ? g_orig_db_pop_squads(db, a1, a2) : 0;
    perf_phase_leave(PHASE_POP_SQUADS, t0);
    return r;
}
static uint32_t __fastcall hook_prof_init_ents(void* db, void*, void* a1, void* a2) {
    uint64_t t0 = perf_phase_enter(PHASE_INIT_ENTITIES);
    uint32_t r = g_orig_db_init_ents ? g_orig_db_init_ents(db, a1, a2) : 0;
    perf_phase_leave(PHASE_INIT_ENTITIES, t0);
    return r;
}
static uint32_t __fastcall hook_prof_create_new_game(void* game, void*, uint32_t a1) {
    comp_reset_uefa55_retention_counters();
    huge_db_perf_invalidate_all("new_game");
    cmt_ramdisk_clear_all(false);
    perf_ai_bucket_index_invalidate(true);
    if (g_startup_flushed) perf_reset_startup_stats();
    uint64_t t0 = perf_phase_enter(PHASE_NEW_GAME_TOT);
    uint32_t r = g_orig_game_new_game ? g_orig_game_new_game(game, a1) : 0;
    perf_phase_leave(PHASE_NEW_GAME_TOT, t0);
    // Only flush on a real completed New Game (avoid flushing on 24ms menu/probe calls that wipe srv_cli!)
    if ((r & 0xFFu) != 0u &&
        (g_startup_phases[PHASE_PEOPLE_DB].calls > 0 || perf_qpc_ms(g_startup_phases[PHASE_NEW_GAME_TOT].ticks) >= 1000.0)) {
        perf_flush_startup_profile("NEW_GAME");
    }
    return r;
}

static void install_perf_speedup_v32() {
    ram_ensure_cs();
    perf_init_attr_scale_lut();
    perf_read_ini_flags();
    perf_reset_startup_stats();
    g_boot_t0_qpc = perf_qpc_now();
    int rtti_ok = 0, new_ok = 0, free_ok = 0, ram_ok = 0, fast_rd_ok = 0, prof_ok = 0;
    int attr_ok = 0, posget_ok = 0, ppos_ok = 0, xelig_ok = 0, ct_ok = 0, pclub_ok = 0, intern_ok = 0, fs_guard_ok = 0;
    int sfolder_ok = 0, foreign_ok = 0, aiscan_ok = 0;
    int find_ok = 0, setdt_ok = 0, strops_ok = 0, pfor_ok = 0, cwant_ok = 0;
    int intidx_ok = 0, symmap_ok = 0, cper_ok = 0;
    int cmt_ram_ok = 0, blit2d_ok = 0, aihelp_ok = 0, bkt_ok = 0, eval_ok = 0, staff_ok = 0;

    if (g_speedup_rtti_cache) {
        static const uint8_t b_rtti[7] = { 0x6A, 0x34, 0x68, 0x90, 0xCD, 0x18, 0x01 };
        g_orig_rtdynamic_cast = reinterpret_cast<RtDynCastFn>(
            install_hook(0x00D7ED5Du, b_rtti, sizeof(b_rtti), reinterpret_cast<void*>(&hook_fast_rtdynamic_cast), true));
        rtti_ok = (g_orig_rtdynamic_cast != nullptr);
    }
    if (g_speedup_direct_alloc && g_mem_mimalloc) {
        static const uint8_t b_new[5]  = { 0x56, 0x8B, 0x74, 0x24, 0x08 };
        static const uint8_t b_free[7] = { 0x6A, 0x0C, 0x68, 0x18, 0xCD, 0x18, 0x01 };
        g_orig_op_new = reinterpret_cast<OpNewFn>(
            install_hook(0x00C4E070u, b_new, sizeof(b_new), reinterpret_cast<void*>(&hook_fast_op_new), true));
        g_orig_crt_free = reinterpret_cast<CrtFreeFn>(
            install_hook(0x00D7E088u, b_free, sizeof(b_free), reinterpret_cast<void*>(&hook_fast_crt_free), true));
        new_ok  = (g_orig_op_new != nullptr);
        free_ok = (g_orig_crt_free != nullptr);
    }
    // Ensure _wfsopen (0x00D8142D) & FILE_STREAM::open (0x00C5FFA0) are hooked whenever
    // DB RAM-cache, v46 FILE_STREAM resilience, or v55 .cmt RAM-disk is enabled.
    if (g_speedup_db_ram_cache || g_speedup_filestream_guard || g_speedup_fast_cmt_ramdisk) {
        if (!g_orig_crt_wfsopen) {
            static const uint8_t b_wfs[6] = { 0x6A, 0x40, 0xFF, 0x74, 0x24, 0x0C };
            g_orig_crt_wfsopen = reinterpret_cast<CrtWfsopenFn>(
                install_hook(VA_CRT_WFSOPEN, b_wfs, sizeof(b_wfs), reinterpret_cast<void*>(&hook_crt_wfsopen), true));
        }
        static const uint8_t b_open[7] = { 0x83, 0xEC, 0x08, 0x53, 0x56, 0x8B, 0xF1 };
        g_orig_fs_open = reinterpret_cast<FsOpenFn>(
            install_hook(0x00C5FFA0u, b_open, sizeof(b_open), reinterpret_cast<void*>(&hook_fs_open), true));
    }
    if (g_speedup_filestream_guard || g_speedup_fast_cmt_ramdisk) {
        static const uint8_t b_raw_io[5] = { 0x56, 0x8B, 0x74, 0x24, 0x08 };
        g_orig_fs_raw_fwrite = reinterpret_cast<FsRawIoFn>(
            install_hook(0x00C5F180u, b_raw_io, sizeof(b_raw_io), reinterpret_cast<void*>(&hook_fs_raw_fwrite), true));
        g_orig_fs_raw_fread  = reinterpret_cast<FsRawIoFn>(
            install_hook(0x00C5F1C0u, b_raw_io, sizeof(b_raw_io), reinterpret_cast<void*>(&hook_fs_raw_fread),  true));
        fs_guard_ok = (g_orig_crt_wfsopen && g_orig_fs_open && g_orig_fs_raw_fwrite && g_orig_fs_raw_fread) ? 1 : 0;
    }
    if (g_speedup_db_ram_cache || g_speedup_fast_cmt_ramdisk) {
        static const uint8_t b_read[5]  = { 0x53, 0x8B, 0x5C, 0x24, 0x0C };
        static const uint8_t b_close[6] = { 0x53, 0x57, 0x8B, 0xF9, 0x33, 0xDB };
        static const uint8_t b_seek[7]  = { 0x56, 0x8B, 0xF1, 0x83, 0x7E, 0xC8, 0x00 };
        static const uint8_t b_tell[7]  = { 0x56, 0x8B, 0xF1, 0x83, 0x7E, 0xC8, 0x00 };
        static const uint8_t b_rst[6]   = { 0x56, 0x8B, 0xF1, 0x8B, 0x4E, 0x18 };
        static const uint8_t b_eof[5]   = { 0x8B, 0x41, 0x10, 0x85, 0xC0 };
        static const uint8_t b_gsz[7]   = { 0x56, 0x8B, 0xF1, 0x83, 0x7E, 0x10, 0x00 };

        g_orig_fs_read      = reinterpret_cast<FsReadFn>    (install_hook(0x00C5EF00u, b_read,  sizeof(b_read),  reinterpret_cast<void*>(&hook_fs_read),      true));
        g_orig_fs_close     = reinterpret_cast<FsCloseFn>   (install_hook(0x00C5F600u, b_close, sizeof(b_close), reinterpret_cast<void*>(&hook_fs_close),     true));
        g_orig_fs_seek      = reinterpret_cast<FsSeekFn>    (install_hook(0x00C5F670u, b_seek,  sizeof(b_seek),  reinterpret_cast<void*>(&hook_fs_seek),      true));
        g_orig_fs_tell      = reinterpret_cast<FsTellFn>    (install_hook(0x00C5F6B0u, b_tell,  sizeof(b_tell),  reinterpret_cast<void*>(&hook_fs_tell),      true));
        g_orig_fs_reset_buf = reinterpret_cast<FsResetBufFn>(install_hook(0x00C5F430u, b_rst,   sizeof(b_rst),   reinterpret_cast<void*>(&hook_fs_reset_buf), true));
        g_orig_fs_is_eof    = reinterpret_cast<FsIsEofFn>   (install_hook(0x00C5EC10u, b_eof,   sizeof(b_eof),   reinterpret_cast<void*>(&hook_fs_is_eof),    true));
        g_orig_fs_get_size  = reinterpret_cast<FsGetSizeFn> (install_hook(0x00C5EC40u, b_gsz,   sizeof(b_gsz),   reinterpret_cast<void*>(&hook_fs_get_size),  true));
        ram_ok = (g_orig_fs_open && g_orig_fs_read && g_orig_fs_close && g_orig_fs_seek &&
                  g_orig_fs_tell && g_orig_fs_reset_buf && g_orig_fs_is_eof && g_orig_fs_get_size) ? 1 : 0;
        if (!ram_ok) {
            g_speedup_db_ram_cache = false;
            g_speedup_db_mmap_cache = false;
            g_speedup_fast_large_db_mmap = false;
            g_speedup_fast_cmt_ramdisk = false;
        }
        if (g_speedup_fast_cmt_ramdisk && ram_ok && fs_guard_ok) {
            cmt_ram_ok = 1 + cmt_install_mslu_coherency_hooks(); // 4/4 = core + Del/Copy/MoveFileW
        } else {
            g_speedup_fast_cmt_ramdisk = false;
        }
    }
    if (g_speedup_fast_stream && ram_ok) {
        static const uint8_t b_u8[6]  = { 0x8B, 0x54, 0x24, 0x04, 0x8B, 0x01 };
        static const uint8_t b_u16[6] = { 0x56, 0x57, 0x8B, 0x7C, 0x24, 0x0C };
        static const uint8_t b_i16[6] = { 0x56, 0x57, 0x8B, 0x7C, 0x24, 0x0C };
        static const uint8_t b_i32[6] = { 0x56, 0x57, 0x8B, 0x7C, 0x24, 0x0C };
        static const uint8_t b_ex[8]  = { 0x51, 0x8B, 0x01, 0x56, 0x8B, 0x74, 0x24, 0x10 };
        g_orig_read_u8    = reinterpret_cast<ReadU8Fn>   (install_hook(0x00C59420u, b_u8,  sizeof(b_u8),  reinterpret_cast<void*>(&hook_fast_read_u8),    true));
        g_orig_read_u16   = reinterpret_cast<ReadU16Fn>  (install_hook(0x00C59430u, b_u16, sizeof(b_u16), reinterpret_cast<void*>(&hook_fast_read_u16),   true));
        g_orig_read_i16   = reinterpret_cast<ReadI16Fn>  (install_hook(0x00C59460u, b_i16, sizeof(b_i16), reinterpret_cast<void*>(&hook_fast_read_i16),   true));
        g_orig_read_i32   = reinterpret_cast<ReadI32Fn>  (install_hook(0x00C59490u, b_i32, sizeof(b_i32), reinterpret_cast<void*>(&hook_fast_read_i32),   true));
        g_orig_read_exact = reinterpret_cast<ReadExactFn>(install_hook(0x00C596E0u, b_ex,  sizeof(b_ex),  reinterpret_cast<void*>(&hook_fast_read_exact), true));
        fast_rd_ok = (g_orig_read_u8 && g_orig_read_u16 && g_orig_read_i16 && g_orig_read_i32 && g_orig_read_exact) ? 1 : 0;
    }
    // Always hook DATABASE::load_srv_cli (0x00A12120) & DATABASE::load_lang_one (0x009E1DD0)
    // so Module 46 applies Day-1 branding immediately after lang_db load and resets UEFA-55 retention!
    {
        static const uint8_t b_sc[7] = { 0x6A, 0xFF, 0x68, 0xBA, 0x26, 0xDE, 0x00 };
        static const uint8_t b_lo[7] = { 0x6A, 0xFF, 0x68, 0x7B, 0xE8, 0xDD, 0x00 };
        g_orig_db_load_srv_cli = reinterpret_cast<DbLoadSrvCliFn>(
            install_hook(0x00A12120u, b_sc, sizeof(b_sc), reinterpret_cast<void*>(&hook_prof_load_srv_cli), true));
        g_orig_db_load_lang_one = reinterpret_cast<DbLoadLangOneFn>(
            install_hook(0x009E1DD0u, b_lo, sizeof(b_lo), reinterpret_cast<void*>(&hook_prof_load_lang_one), true));
    }
    if (g_speedup_startup_profile) {
        static const uint8_t b_lt[7]  = { 0x6A, 0xFF, 0x68, 0x98, 0xEA, 0xDD, 0x00 };
        static const uint8_t b_hi[6]  = { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF8 };
        static const uint8_t b_pr[7]  = { 0x83, 0xEC, 0x08, 0x53, 0x55, 0x56, 0x57 };
        static const uint8_t b_sq[6]  = { 0x51, 0x80, 0x7C, 0x24, 0x0C, 0x00 };
        static const uint8_t b_ie[7]  = { 0x6A, 0xFF, 0x68, 0x18, 0xEB, 0xDD, 0x00 };
        static const uint8_t b_ng[7]  = { 0x6A, 0xFF, 0x68, 0x50, 0x5B, 0xD9, 0x00 };
        g_orig_db_load_lang_toc = reinterpret_cast<DbLoadLangTocFn>(install_hook(0x009E56B0u, b_lt, sizeof(b_lt), reinterpret_cast<void*>(&hook_prof_load_lang_toc), true));
        g_orig_db_load_pl_hist  = reinterpret_cast<DbLoadPlHistFn> (install_hook(0x009E5860u, b_hi, sizeof(b_hi), reinterpret_cast<void*>(&hook_prof_load_pl_hist),  true));
        g_orig_db_prune_clubs   = reinterpret_cast<DbPruneClubsFn> (install_hook(0x009FC720u, b_pr, sizeof(b_pr), reinterpret_cast<void*>(&hook_prof_prune_clubs),   true));
        g_orig_db_pop_squads    = reinterpret_cast<DbPopSquadsFn>  (install_hook(0x00A01840u, b_sq, sizeof(b_sq), reinterpret_cast<void*>(&hook_prof_pop_squads),    true));
        g_orig_db_init_ents     = reinterpret_cast<DbInitEntsFn>   (install_hook(0x009E74F0u, b_ie, sizeof(b_ie), reinterpret_cast<void*>(&hook_prof_init_ents),     true));
        g_orig_game_new_game    = reinterpret_cast<GameNewGameFn>  (install_hook(0x00463310u, b_ng, sizeof(b_ng), reinterpret_cast<void*>(&hook_prof_create_new_game), true));
        prof_ok = (g_orig_db_load_srv_cli && g_orig_db_load_lang_toc && g_orig_db_load_lang_one &&
                   g_orig_db_load_pl_hist && g_orig_db_prune_clubs && g_orig_db_pop_squads &&
                   g_orig_db_init_ents && g_orig_game_new_game) ? 1 : 0;
    }
    if (g_speedup_fast_player_attr) {
        static const uint8_t b_attr[8] = { 0x53, 0x8B, 0x5C, 0x24, 0x08, 0x80, 0xFB, 0x19 };
        g_orig_player_get_attr = reinterpret_cast<PlayerGetAttrFn>(
            install_hook(0x00A3CB50u, b_attr, sizeof(b_attr), reinterpret_cast<void*>(&hook_fast_player_get_attr), true));
        attr_ok = (g_orig_player_get_attr != nullptr) ? 1 : 0;
    }
    if (g_speedup_fast_player_pos_get) {
        posget_ok = perf_install_player_pos_getters_v51();
    }
    if (g_speedup_fast_plays_position) {
        static const uint8_t b_ppos[6] = { 0x51, 0xF6, 0x44, 0x24, 0x08, 0x01 };
        g_orig_player_plays_pos = reinterpret_cast<PlayerPlaysPosFn>(
            install_hook(0x00A4F070u, b_ppos, sizeof(b_ppos), reinterpret_cast<void*>(&hook_fast_player_plays_pos), true));
        ppos_ok = (g_orig_player_plays_pos != nullptr) ? 1 : 0;
    }
    if (g_speedup_fast_transfer_elig) {
        static const uint8_t b_xel[6] = { 0x8B, 0x4C, 0x24, 0x04, 0x85, 0xC9 };
        xelig_ok = install_hook(0x00787E70u, b_xel, sizeof(b_xel),
                                reinterpret_cast<void*>(&hook_fast_can_sign_nation_rules), false) != nullptr ? 1 : 0;
    }
    if (g_speedup_fast_contract) {
        static const uint8_t b_ct[7] = { 0x83, 0xEC, 0x08, 0x0F, 0xBE, 0x41, 0x9C };
        g_orig_person_club_contract = reinterpret_cast<PersonClubContractFn>(
            install_hook(0x00A537E0u, b_ct, sizeof(b_ct), reinterpret_cast<void*>(&hook_fast_person_club_contract), true));
        static const uint8_t b_loan[5] = { 0x51, 0x53, 0x8A, 0x59, 0x9C };
        int loan_ok = install_hook(0x00A53870u, b_loan, sizeof(b_loan),
                                   reinterpret_cast<void*>(&hook_fast_person_loan_contract), false) != nullptr;
        ct_ok = (g_orig_person_club_contract != nullptr && loan_ok) ? 1 : 0;
    }
    if (g_speedup_fast_person_club) {
        static const uint8_t b_pclub[8] = { 0x56, 0x8B, 0xF1, 0xE8, 0x38, 0xFE, 0xFF, 0xFF };
        static const uint8_t b_pctm[8]  = { 0x56, 0x8B, 0xF1, 0xE8, 0x08, 0xFE, 0xFF, 0xFF };
        static const uint8_t b_pcft[6]  = { 0x51, 0x55, 0x8B, 0x6C, 0x24, 0x0C };
        static const uint8_t b_plct[7]  = { 0x51, 0x53, 0x55, 0x32, 0xDB, 0x8B, 0xE9 };
        static const uint8_t b_pcval[7] = { 0x53, 0x56, 0x8B, 0xF1, 0x8B, 0x46, 0x04 };
        static const uint8_t b_tbt[5]   = { 0x51, 0x53, 0x55, 0x56, 0x57 };
        static const uint8_t b_tat[7]   = { 0x8B, 0x44, 0x24, 0x04, 0x3A, 0x41, 0x6C };
        int h1 = install_hook(0x00A539A0u, b_pclub, sizeof(b_pclub), reinterpret_cast<void*>(&hook_fast_person_get_club),              false) != nullptr;
        int h2 = install_hook(0x00A539D0u, b_pctm,  sizeof(b_pctm),  reinterpret_cast<void*>(&hook_fast_person_get_club_team),         false) != nullptr;
        int h3 = install_hook(0x00A53920u, b_pcft,  sizeof(b_pcft),  reinterpret_cast<void*>(&hook_fast_person_get_contract_for_team), false) != nullptr;
        int h4 = install_hook(0x00A53A10u, b_plct,  sizeof(b_plct),  reinterpret_cast<void*>(&hook_fast_person_get_league_contract),   false) != nullptr;
        int h5 = install_hook(0x00A52F30u, b_pcval, sizeof(b_pcval), reinterpret_cast<void*>(&hook_fast_player_contract_val),          false) != nullptr;
        int h6 = install_hook(0x009DDEE0u, b_tbt,   sizeof(b_tbt),   reinterpret_cast<void*>(&hook_fast_club_get_team_by_type),        false) != nullptr;
        int h7 = install_hook(0x00410590u, b_tat,   sizeof(b_tat),   reinterpret_cast<void*>(&hook_fast_club_get_team_at),             false) != nullptr;
        pclub_ok = (h1 && h2 && h3 && h4 && h5 && h6 && h7) ? 1 : 0;
    }
    if (g_speedup_fast_intern) {
        static const uint8_t b_int[6] = { 0x51, 0x53, 0x8B, 0x5C, 0x24, 0x10 };
        g_orig_string_pool_intern = reinterpret_cast<StringPoolInternFn>(
            install_hook(0x00C5AEA0u, b_int, sizeof(b_int), reinterpret_cast<void*>(&hook_fast_string_pool_intern), true));
        intern_ok = (g_orig_string_pool_intern != nullptr) ? 1 : 0;
        if (g_speedup_fast_intern_index && intern_ok) {
            static const uint8_t b_fc[5]   = { 0x53, 0x56, 0x57, 0x8B, 0xF9 };
            static const uint8_t b_inta[6] = { 0x51, 0x53, 0x8B, 0x5C, 0x24, 0x10 };
            g_orig_string_pool_free_chunks = reinterpret_cast<StringPoolFreeChunksFn>(
                install_hook(0x00C5A310u, b_fc, sizeof(b_fc), reinterpret_cast<void*>(&hook_string_pool_free_chunks), true));
            g_orig_string_pool_intern_ascii = reinterpret_cast<StringPoolInternAsciiFn>(
                install_hook(0x00CDE020u, b_inta, sizeof(b_inta), reinterpret_cast<void*>(&hook_fast_string_pool_intern_ascii), true));
            intidx_ok = (g_orig_string_pool_free_chunks ? 1 : 0) + (g_orig_string_pool_intern_ascii ? 1 : 0);
            if (!g_orig_string_pool_free_chunks) g_speedup_fast_intern_index = false;
        }
    }
    if (g_speedup_fast_sym_map) {
        static const uint8_t b_sm[6] = { 0x64, 0xA1, 0x00, 0x00, 0x00, 0x00 };
        static const uint8_t b_sd[6] = { 0x53, 0x55, 0x56, 0x57, 0x8B, 0xE9 };
        g_orig_sym_map_dtor = reinterpret_cast<SymMapDtorFn>(
            install_hook(0x00C591B0u, b_sd, sizeof(b_sd), reinterpret_cast<void*>(&hook_sym_map_dtor), true));
        if (g_orig_sym_map_dtor) {
            g_orig_sym_map_find_ins = reinterpret_cast<SymMapFindInsFn>(
                install_hook(0x00C58E00u, b_sm, sizeof(b_sm), reinterpret_cast<void*>(&hook_fast_sym_map_find_ins), true));
        }
        symmap_ok = (g_orig_sym_map_dtor && g_orig_sym_map_find_ins) ? 1 : 0;
    }
    if (g_speedup_fast_special_folder) {
        static const uint8_t b_sf[10] = { 0x8B, 0x44, 0x24, 0x08, 0x81, 0xEC, 0xEC, 0x03, 0x00, 0x00 };
        g_orig_get_special_folder = reinterpret_cast<GetSpecialFolderFn>(
            install_hook(0x00C5D030u, b_sf, sizeof(b_sf), reinterpret_cast<void*>(&hook_fast_get_special_folder), true));
        sfolder_ok = (g_orig_get_special_folder != nullptr) ? 1 : 0;
    }
    if (g_speedup_fast_foreign_check) {
        static const uint8_t b_forgn[8] = { 0x53, 0x57, 0x8B, 0x7C, 0x24, 0x0C, 0x85, 0xFF };
        foreign_ok = install_hook(0x00A48EB0u, b_forgn, sizeof(b_forgn),
                                  reinterpret_cast<void*>(&hook_fast_nation_is_foreign), false) != nullptr ? 1 : 0;
    }
    if (g_speedup_fast_ai_bucket_index || g_speedup_fast_staff_bucket_index) {
        static const uint8_t b_tmb[7] = { 0x83, 0xEC, 0x10, 0x53, 0x55, 0x56, 0x57 };
        static const uint8_t b_tmf[5] = { 0x56, 0x8B, 0xF1, 0x8B, 0xCE };
        static const uint8_t b_tmi[7] = { 0x8A, 0x44, 0x24, 0x04, 0x56, 0x8B, 0xF1 };
        g_orig_tm_build_buckets = reinterpret_cast<TmBuildBucketsFn>(
            install_hook(0x0078D070u, b_tmb, sizeof(b_tmb), reinterpret_cast<void*>(&hook_tm_build_buckets), true));
        g_orig_tm_free_buckets  = reinterpret_cast<TmFreeBucketsFn>(
            install_hook(0x0078D040u, b_tmf, sizeof(b_tmf), reinterpret_cast<void*>(&hook_tm_free_buckets),  true));
        g_orig_tm_init_new_game = reinterpret_cast<TmInitNewGameFn>(
            install_hook(0x0079BE70u, b_tmi, sizeof(b_tmi), reinterpret_cast<void*>(&hook_tm_init_new_game), true));
        bkt_ok = (g_orig_tm_build_buckets ? 1 : 0) + (g_orig_tm_free_buckets ? 1 : 0) + (g_orig_tm_init_new_game ? 1 : 0);
        if (!g_orig_tm_build_buckets || !g_orig_tm_free_buckets) {
            g_speedup_fast_ai_bucket_index    = false;
            g_speedup_fast_staff_bucket_index = false;
        }
    }
    if (g_speedup_fast_ai_transfer_scan) {
        static const uint8_t b_ai1[11] = { 0x8B, 0x44, 0x24, 0x7C, 0x8B, 0x8C, 0x24, 0x8C, 0x00, 0x00, 0x00 };
        static const uint8_t b_ai2[10] = { 0x8B, 0x54, 0x24, 0x30, 0x8B, 0x4C, 0x24, 0x40, 0x8B, 0x02 };
        int ok1 = perf_install_ai_loop_bridge_v52(0x00417BF0u, b_ai1, sizeof(b_ai1),
                                                  reinterpret_cast<void*>(g_speedup_fast_ai_bucket_index ? &perf_ai_loop1_find_next_live_v56 : &perf_ai_loop1_find_next_live),
                                                  0x00417CEFu, 0x00418ADBu, false) ? 1 : 0;
        int ok2 = perf_install_ai_loop2_bridge_v0910(0x004171E0u, b_ai2, sizeof(b_ai2),
                                                     reinterpret_cast<void*>(g_speedup_fast_ai_bucket_index ? &perf_ai_loop2_find_next_live_v56 : &perf_ai_loop2_find_next_live_v54),
                                                     0x004172CEu, 0x00417351u, 0x00417918u) ? 1 : 0;
        aiscan_ok = ok1 + ok2;
    }
    if (g_speedup_fast_staff_bucket_index) {
        staff_ok = perf_install_staff_loop3_bridge_v57() ? 1 : 0;
    }
    if (g_speedup_fast_find_files) {
        find_ok = perf_install_listdir_prefilter_v53() ? 1 : 0;
        static const uint8_t b_dt[7] = { 0x53, 0x55, 0x8B, 0x6C, 0x24, 0x14, 0x56 };
        g_orig_date_set = reinterpret_cast<DateSetFn>(
            install_hook(0x00C58620u, b_dt, sizeof(b_dt), reinterpret_cast<void*>(&hook_fast_date_set), true));
        setdt_ok = (g_orig_date_set != nullptr) ? 1 : 0;
    }
    if (g_speedup_fast_string_ops) {
        static const uint8_t b_eq[7]   = { 0x8B, 0x49, 0x08, 0x0F, 0xB7, 0x41, 0x04 };
        static const uint8_t b_hash[8] = { 0x8B, 0x54, 0x24, 0x08, 0x33, 0xC0, 0x33, 0xC9 };
        static const uint8_t b_cmp[6]  = { 0x53, 0x8B, 0x5C, 0x24, 0x10, 0x56 };
        static const uint8_t b_mov[8]  = { 0x8B, 0x4C, 0x24, 0x04, 0x8B, 0x54, 0x24, 0x08 };
        int s1 = install_hook(0x00C4FA90u, b_eq,   sizeof(b_eq),   reinterpret_cast<void*>(&hook_fast_fm_str_eq),  false) != nullptr;
        int s2 = install_hook(0x00C4E6B0u, b_hash, sizeof(b_hash), reinterpret_cast<void*>(&hook_fast_hash_utf16), false) != nullptr;
        int s3 = install_hook(0x00C4E6E0u, b_cmp,  sizeof(b_cmp),  reinterpret_cast<void*>(&hook_fast_wmemcmp),    false) != nullptr;
        int s4 = install_hook(0x004DE450u, b_mov,  sizeof(b_mov),  reinterpret_cast<void*>(&hook_fast_wmemmove),   false) != nullptr;
        strops_ok = s1 + s2 + s3 + s4;
    }
    if (g_speedup_fast_person_foreign) {
        static const uint8_t b_pfn[7] = { 0x6A, 0xFF, 0x68, 0x5D, 0x37, 0xDE, 0x00 };
        static const uint8_t b_pft[6] = { 0x51, 0x56, 0x8B, 0x74, 0x24, 0x0C };
        static const uint8_t b_pfc[6] = { 0x8B, 0x44, 0x24, 0x04, 0x85, 0xC0 };
        g_orig_person_is_foreign_nat = reinterpret_cast<PersonIsForeignNatFn>(
            install_hook(0x00A25680u, b_pfn, sizeof(b_pfn), reinterpret_cast<void*>(&hook_fast_person_is_foreign_nat), true));
        int p1 = (g_orig_person_is_foreign_nat != nullptr) ? 1 : 0;
        int p2 = (p1 && install_hook(0x00A258E0u, b_pft, sizeof(b_pft), reinterpret_cast<void*>(&hook_fast_person_is_foreign_team), false) != nullptr) ? 1 : 0;
        int p3 = (p1 && install_hook(0x00A25970u, b_pfc, sizeof(b_pfc), reinterpret_cast<void*>(&hook_fast_person_is_foreign_club), false) != nullptr) ? 1 : 0;
        pfor_ok = p1 + p2 + p3;
    }
    if (g_speedup_fast_club_wants_player) {
        static const uint8_t b_cw[6] = { 0x83, 0xEC, 0x08, 0x53, 0x55, 0x56 };
        g_orig_club_wants_player = reinterpret_cast<ClubWantsPlayerFn>(
            install_hook(0x00A2B8C0u, b_cw, sizeof(b_cw), reinterpret_cast<void*>(&hook_fast_club_wants_player), true));
        cwant_ok = (g_orig_club_wants_player != nullptr) ? 1 : 0;
    }
    if (g_speedup_fast_club_wants_person) {
        static const uint8_t b_cp[5] = { 0x83, 0xEC, 0x20, 0x53, 0x55 };
        g_orig_club_wants_person = reinterpret_cast<ClubWantsPersonFn>(
            install_hook(0x00A2B4A0u, b_cp, sizeof(b_cp), reinterpret_cast<void*>(&hook_fast_club_wants_person), true));
        cper_ok = (g_orig_club_wants_person != nullptr) ? 1 : 0;
    }
    if (g_speedup_fast_2d_blit_sse2) {
        static const uint8_t b_mmx[6] = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x08 };
        g_orig_alpha_blit_mmx = reinterpret_cast<AlphaBlitMmxFn>(
            install_hook(0x00D14E80u, b_mmx, sizeof(b_mmx), reinterpret_cast<void*>(&hook_fast_alpha_blit_mmx), true));
        blit2d_ok = (g_orig_alpha_blit_mmx != nullptr ? 1 : 0) + (perf_install_blit_tiled_bridge_v55() ? 1 : 0);
    }
    if (g_speedup_fast_ai_club_helpers) {
        static const uint8_t b_mtr[6] = { 0x80, 0x79, 0x6C, 0x00, 0x7E, 0x14 };
        static const uint8_t b_sno[9] = { 0x56, 0x8B, 0xF1, 0x8B, 0x8E, 0xDC, 0x00, 0x00, 0x00 };
        int ah1 = install_hook(0x00A2A570u, b_mtr, sizeof(b_mtr), reinterpret_cast<void*>(&hook_fast_club_main_team_rep), false) != nullptr;
        int ah2 = install_hook(0x00A2E040u, b_sno, sizeof(b_sno), reinterpret_cast<void*>(&hook_fast_club_special_nat_odd_rep), false) != nullptr;
        int ah3 = perf_install_ai_loop2_floor_bridge_v55() ? 1 : 0;
        aihelp_ok = ah1 + ah2 + ah3;
    }
    if (g_speedup_fast_ai_eval_helpers) {
        static const uint8_t b_eff[6] = { 0x56, 0x8B, 0xF1, 0x8A, 0x46, 0x6C };
        static const uint8_t b_lst[6] = { 0x83, 0xEC, 0x08, 0x56, 0x8B, 0xF1 };
        static const uint8_t b_164[6] = { 0x80, 0x7C, 0x24, 0x04, 0x00, 0x56 };
        int e1 = install_hook(0x00A2F090u, b_eff, sizeof(b_eff), reinterpret_cast<void*>(&hook_fast_club_get_effective_nation), false) != nullptr;
        g_orig_player_is_listed_v57 = reinterpret_cast<PlayerIsListedV57Fn>(
            install_hook(0x00A447F0u, b_lst, sizeof(b_lst), reinterpret_cast<void*>(&hook_fast_player_is_listed), true));
        g_orig_player_vt164_v57 = reinterpret_cast<PlayerVt164V57Fn>(
            install_hook(0x00A3D360u, b_164, sizeof(b_164), reinterpret_cast<void*>(&hook_fast_player_vt164), true));
        eval_ok = e1 + (g_orig_player_is_listed_v57 ? 1 : 0) + (g_orig_player_vt164_v57 ? 1 : 0);
    }

    log_newgame_diag("Speedup v58 installed: alloc=%s direct_new=%d direct_free=%d rtti_cache=%d lockfree_uid=%d adaptive_uid=%d zlib_lvl=%d "
                     "db_ram_cache=%d db_mmap_cache=%d large_mmap=%d mmap_fast_open=%d cmt_ramdisk=%d/4 cmt_rd=%d fast_save_read=%d fast_stream=%d fast_attr=%d fast_attr_w=%d pos_get=%d/25 plays_pos=%d xfer_elig=%d "
                     "fast_contract=%d fast_person_club=%d fast_intern=%d int_idx=%d/2 sym_map=%d fast_sfolder=%d fast_foreign=%d ai_scan=%d/2 bkt_idx=%d/3 staff_idx=%d/1 ai_help=%d/3 eval_hlp=%d/3 blit2d=%d/2 find_ex=%d setdt=%d strops=%d/4 pforeign=%d/3 cwants=%d cperson=%d fs_guard=%d startup_profile=%d eip_sampler=%d tramp=%u/%u",
                     g_mem_mimalloc ? "mimalloc" : "windows", new_ok, free_ok, rtti_ok,
                     g_speedup_lockfree_uid ? 1 : 0, g_speedup_adaptive_uid_cache ? 1 : 0, g_fast_zlib_level,
                     ram_ok, (ram_ok && g_speedup_db_mmap_cache) ? 1 : 0,
                     (ram_ok && g_speedup_db_mmap_cache && g_speedup_fast_large_db_mmap) ? 1 : 0,
                     (ram_ok && g_speedup_mmap_fast_open) ? 1 : 0, cmt_ram_ok,
                     (cmt_ram_ok > 0 && g_speedup_fast_cmt_read_ramdisk) ? 1 : 0,
                     (ram_ok && g_speedup_fast_save_read) ? 1 : 0,
                     fast_rd_ok, attr_ok, (attr_ok && g_speedup_fast_attr_weighted) ? 1 : 0,
                     posget_ok, ppos_ok, xelig_ok, ct_ok, pclub_ok,
                     intern_ok, intidx_ok, symmap_ok, sfolder_ok, foreign_ok, aiscan_ok, bkt_ok, staff_ok, aihelp_ok, eval_ok, blit2d_ok,
                     find_ok, setdt_ok, strops_ok, pfor_ok, cwant_ok, cper_ok,
                     fs_guard_ok, prof_ok, g_speedup_eip_sampler ? 1 : 0,
                     static_cast<unsigned>(g_tramp_used), static_cast<unsigned>(TRAMP_PAGE_SIZE));
}
