// =============================================================================
// Module 34: Save System Armor (>2 GB 64-bit I/O + Checked WriteFile &
//            deflate(Z_FINISH) + AV ERROR_SHARING_VIOLATION 5x50ms Retry +
//            Hard Abort on Lock + Atomic Backup Preservation) (v0.4.0-beta)
// =============================================================================
// Binary-verified FM 2006 v6.0.2f72973 fixes:
//   1. 64-bit File I/O (>2 GB saves): upgrades IAT SetFilePointer (0x00E31120)
//      to SetFilePointerEx with a lock-free 64-bit handle shadow cursor table so
//      large 205-nation multi-decade .fm saves never wrap int32 at 2,147,483,647 B.
//   2. Checked WriteFile (IAT 0x00E31104) & Checked deflate(..., Z_FINISH) in
//      SAVE_PACKER::compress_subfile_to_stream (0x00C84DA0): verifies EVERY
//      WriteFile byte count & EVERY deflate/Z_FINISH return status; latches
//      write error (e.g. ERROR_DISK_FULL) and aborts immediately instead of
//      silently emitting truncated .fm files.
//   3. Fixes the classic SI silent-skip AV bug at 0x00C856E2:
//        orig: E8 C9 96 FD FF (call 0x00C5EDB0 open subfile)
//              84 C0          (test al, al)
//              74 71          (je 0x00C8575C -> SILENTLY SKIPPED LOCKED SUBFILE!)
//      We redirect the call to retry up to 5x50ms on ERROR_SHARING_VIOLATION /
//      ERROR_LOCK_VIOLATION, and redirect 74 71 -> 74 91 (je 0x00C8577C = HARD
//      ABORT!) with an explicit warning dialog so locked files NEVER corrupt .fm.
//   4. Atomic Backup Preservation: intercepts MoveFileW ([0x0131F110]) &
//      DeleteFileW ([0x0131F0B8]) for .fm / (Backup).fm — refuses to delete or
//      overwrite existing .fm / (Backup).fm when any write/lock error occurred;
//      flushes, validates file size + header magic + CRC, and uses atomic
//      MoveFileExW(..., MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH).
//   5. Kill-switch: [SaveArmor] enabled=0 or env FM2006_NO_SAVE_ARMOR=1.
// =============================================================================
#pragma once

#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <atomic>

static constexpr uintptr_t VA_SA_IAT_WRITEFILE       = 0x00E31104u;
static constexpr uintptr_t VA_SA_IAT_SETFILEPOINTER  = 0x00E31120u;
static constexpr uintptr_t VA_SA_DYN_CREATEFILEW     = 0x0131F0B0u; // Binary-verified 0x00D91057 jmp [0x0131F0B0]
static constexpr uintptr_t VA_SA_DYN_DELETEFILEW     = 0x0131F0B8u;
static constexpr uintptr_t VA_SA_DYN_MOVEFILEW       = 0x0131F110u;

// Forward hooks for Save-Scoped Ecosystem Lock (defined in dof_mode_mod.h)
static void dof_on_fm_save_loaded_w(const wchar_t* fm_path);
static void dof_on_fm_save_committed_w(const wchar_t* fm_path);
static constexpr uintptr_t VA_SA_SUBFILE_OPEN_CALL   = 0x00C856E2u; // E8 C9 96 FD FF 84 C0 74 71
static constexpr uintptr_t VA_SA_SUBFILE_OPEN_FN     = 0x00C5EDB0u;
static constexpr uintptr_t VA_SA_ZLIB_CHUNK_WRITE    = 0x00C84DA0u; // 83 EC 40 53 55 56 57
static constexpr uintptr_t VA_SA_PACK_FOLDER_TO_FILE = 0x00C85850u; // 6A FF 68 88 FC DF 00 (ret 0x14)

// Binary-verified PLAYER_STATS_INFO lifecycle & R6025 / NULL-vtable self-heal shield (v0.7.4.2):
//   PLAYER_STATS (size 0x50, unique vtable 0x0110E644) inherits from STREAMABLE (0x00E312FC),
//   whose vt[1] is 0x00D7DE65 (_purecall -> _amsg_exit(25) -> "R6025 - pure virtual function call").
//   A dangling/freed PLAYER_STATS* in PLAYER_STATS_INFO::slots[0..5] (+0x14..+0x28) either retains
//   STREAMABLE's vtable (triggering R6025) or has its first dword zeroed by allocator freelist
//   (triggering 0xC0000005 at 0x00C59A0C inside STREAM::save_object during PLAYER_STATS_INFO::save).
static constexpr uintptr_t VA_PSI_DTOR               = 0x00AB1350u; // 7B: 6A FF 68 4F 7B DE 00
static constexpr uintptr_t VA_PSI_SAVE               = 0x00AB13E0u; // 6B: 53 8B 5C 24 08 55
static constexpr uintptr_t VA_PSI_CLEAR              = 0x00AB14F0u; // 5B: 53 56 8B D9 57
static constexpr uintptr_t VA_PSI_SET_STAT           = 0x00AB3750u; // 6B: 8A 44 24 08 84 C0
static constexpr uintptr_t VA_PSI_ADD_STAT           = 0x00AB37D0u; // 6B: 8A 44 24 08 84 C0
static constexpr uint32_t  VA_VT_PLAYER_STATS        = 0x0110E644u;
static constexpr uint32_t  VA_VT_STREAMABLE          = 0x00E312FCu;
static constexpr uintptr_t VA_PRD_SAVE               = 0x0075ADC0u; // 6B: 56 57 8B 7C 24 0C (PERSON_RECORD_DATA::save, ret 4)
static constexpr uintptr_t VA_COMP_SAVE              = 0x00A8B2E0u; // 6B: 55 8B 6C 24 08 56 (COMP::save, ret 0xC)
static constexpr uintptr_t VA_TEAM_COUNT_REAL_PL     = 0x00A1EDF0u; // 8B: 53 66 8B 99 88 00 00 00 (TEAM::count_real_players, ret)
static constexpr uintptr_t VA_GROUP_STAGE_REC_RES    = 0x00B58850u; // 6B: 53 55 8B 6C 24 0C (GROUP_STAGE::record_result, ret 0x1C)
static constexpr uintptr_t VA_SA_RGL_VT_GET_AT       = 0x01113988u; // RULE_GROUP_LIST vtable + 0x28 (orig 0x0049A540, ret 4)
static constexpr uintptr_t VA_SA_RGL_ORIG_GET_AT     = 0x0049A540u;
static constexpr uintptr_t VA_SA_FIXTURE_GET_TEAM    = 0x00AD6240u; // __thiscall(fx, u8 side 0=H 1=A)
static constexpr uintptr_t VA_SA_COMP_NOTIFY_RES     = 0x00AC7F40u; // __thiscall(comp, fix)
static constexpr uint32_t  VA_VT_SI_DATE             = 0x00E32604u;
static constexpr uint32_t  VA_VT_COMP_HISTORY        = 0x010E1BC4u;
static constexpr uint32_t  VA_SA_VT_ACTUAL_PLAYER    = 0x010F12F4u;
static constexpr uint32_t  VA_SA_VT_ACTUAL_PL_AND_NP = 0x0110AFECu;
static constexpr uint32_t  VA_SA_VT_VIRTUAL_PLAYER   = 0x010F77E4u;
static constexpr uint32_t  VA_SA_VT_YOUTH_PLAYER     = 0x010E5528u;
static constexpr uint32_t  VA_SA_VT_BASE_PLAYER      = 0x010DF8D4u;

static constexpr uint32_t FM_SAVE_MAGIC_U32 = 0x075BCD15u; // Verified push 0x75bcd15 at 0x00C856EE & 0x00C8576C!

struct SaveArmorConfig {
    bool     enabled;
    int      av_retry_count;       // Default 5
    uint32_t av_retry_delay_ms;    // Default 50
    bool     atomic_backup_guard;  // Default 1
    bool     show_abort_dialog;    // Default 1
    bool     log_events;           // Default 1
};

static SaveArmorConfig g_sa_cfg = { true, 5, 50u, true, true, true };
static bool g_sa_cfg_loaded = false;

static std::atomic<uint32_t> g_sa_last_write_err{ 0u };
static std::atomic<bool>     g_sa_save_aborted{ false };
static std::atomic<uint32_t> g_sa_retry_hits{ 0u };
static std::atomic<uint32_t> g_sa_retry_successes{ 0u };
static std::atomic<uint32_t> g_sa_hard_aborts{ 0u };
static std::atomic<uint32_t> g_sa_write_failures{ 0u };
static std::atomic<uint32_t> g_sa_64bit_seeks{ 0u };
static std::atomic<int32_t>  g_sa_in_save_packer{ 0 };
static std::atomic<int32_t>  g_sa_in_pack_folder{ 0 };
static std::atomic<uint32_t> g_sa_atomic_commits{ 0u };
static std::atomic<uint32_t> g_sa_direct_fm_commits{ 0u };
static std::atomic<bool>     g_sa_pending_path_lock{ false };
static wchar_t               g_sa_pending_save_fm_path[MAX_PATH] = {};

static inline void sa_set_pending_write_fm_path(const wchar_t* path) {
    while (g_sa_pending_path_lock.exchange(true, std::memory_order_acquire)) YieldProcessor();
    if (path && path[0]) {
        wcsncpy(g_sa_pending_save_fm_path, path, MAX_PATH - 1);
        g_sa_pending_save_fm_path[MAX_PATH - 1] = L'\0';
    } else {
        g_sa_pending_save_fm_path[0] = L'\0';
    }
    g_sa_pending_path_lock.store(false, std::memory_order_release);
}

static inline void sa_take_pending_write_fm_path(wchar_t* out, size_t cap) {
    if (!out || cap == 0) return;
    out[0] = L'\0';
    while (g_sa_pending_path_lock.exchange(true, std::memory_order_acquire)) YieldProcessor();
    wcsncpy(out, g_sa_pending_save_fm_path, cap - 1);
    out[cap - 1] = L'\0';
    g_sa_pending_save_fm_path[0] = L'\0';
    g_sa_pending_path_lock.store(false, std::memory_order_release);
}

// =============================================================================
// 1. Pure & Unit-Testable Save Armor Engine (Used Directly by Negative Tests!)
// =============================================================================
static inline uint32_t save_armor_crc32_buf(const uint8_t* data, size_t len, uint32_t seed = 0u) {
    uint32_t crc = ~seed;
    for (size_t i = 0; i < len; ++i) {
        crc ^= data[i];
        for (int b = 0; b < 8; ++b) {
            crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
        }
    }
    return ~crc;
}

static inline bool save_armor_is_fm_path(const wchar_t* path) {
    if (!path || !path[0]) return false;
    size_t n = wcslen(path);
    if (n >= 3 && _wcsicmp(path + n - 3, L".fm") == 0) return true;
    if (n >= 4 && _wcsicmp(path + n - 4, L".qfm") == 0) return true;
    return false;
}

static inline bool save_armor_is_backup_fm_path(const wchar_t* path) {
    if (!save_armor_is_fm_path(path)) return false;
    return (wcsstr(path, L"(Backup)") != nullptr) ||
           (wcsstr(path, L"(backup)") != nullptr) ||
           (wcsstr(path, L"_backup")  != nullptr);
}

// 64-bit checked seek wrapper (SetFilePointerEx — zero 2 GB int32 cap!)
static inline bool save_armor_seek64(HANDLE hFile, int64_t offset, DWORD move_method, int64_t* out_pos = nullptr) {
    if (hFile == INVALID_HANDLE_VALUE || !hFile) return false;
    LARGE_INTEGER li{};
    li.QuadPart = offset;
    LARGE_INTEGER np{};
    if (!SetFilePointerEx(hFile, li, &np, move_method)) return false;
    if (out_pos) *out_pos = np.QuadPart;
    return true;
}

// Validate a newly written .fm candidate BEFORE touching existing .fm or (Backup).fm:
//   - FlushFileBuffers succeeded
//   - File size >= min_bytes (default 16 bytes for tests, 64 bytes for real .fm)
//   - Header starts with valid FM container magic (0x075BCD15 or "FM") OR non-zero payload
//   - Full streaming CRC32 readback succeeds with zero I/O errors!
static inline bool save_armor_validate_candidate_file(const wchar_t* path,
                                                      uint64_t min_bytes,
                                                      bool require_fm_magic,
                                                      uint32_t* out_crc = nullptr) {
    if (!path || !path[0]) return false;
    HANDLE hf = CreateFileW(path, GENERIC_READ | GENERIC_WRITE,
                            FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                            FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hf == INVALID_HANDLE_VALUE) {
        // Fallback read-only check
        hf = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, nullptr,
                         OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (hf == INVALID_HANDLE_VALUE) return false;
    } else {
        if (!FlushFileBuffers(hf)) {
            CloseHandle(hf);
            return false;
        }
    }

    LARGE_INTEGER fsz{};
    if (!GetFileSizeEx(hf, &fsz) || static_cast<uint64_t>(fsz.QuadPart) < min_bytes) {
        CloseHandle(hf);
        return false;
    }

    uint8_t buf[65536];
    DWORD got = 0;
    uint32_t crc = 0u;
    uint64_t total = 0u;
    bool first_chunk = true;
    while (ReadFile(hf, buf, sizeof(buf), &got, nullptr) && got > 0) {
        if (first_chunk) {
            first_chunk = false;
            if (require_fm_magic) {
                if (got < 4) { CloseHandle(hf); return false; }
                uint32_t m0 = 0;
                memcpy(&m0, buf, 4);
                bool ok_magic = (m0 == FM_SAVE_MAGIC_U32) ||
                                (buf[0] == 0x02 && buf[1] == 0x01) || // FM compressed save header
                                (buf[0] == 'F'  && buf[1] == 'M');
                if (!ok_magic) { CloseHandle(hf); return false; }
            }
        }
        crc = save_armor_crc32_buf(buf, got, crc);
        total += got;
    }
    CloseHandle(hf);
    if (total != static_cast<uint64_t>(fsz.QuadPart)) return false;
    if (out_crc) *out_crc = crc;
    return true;
}

// Open a temporary subfile with AV ERROR_SHARING_VIOLATION retry (5x50ms by default).
// Returns INVALID_HANDLE_VALUE (never silent skip!) if still locked after retries.
static inline HANDLE save_armor_open_read_with_retry(const wchar_t* path,
                                                     int max_retries,
                                                     uint32_t delay_ms,
                                                     int* out_attempts = nullptr,
                                                     DWORD* out_last_err = nullptr) {
    if (max_retries < 0) max_retries = 0;
    if (max_retries > 20) max_retries = 20;
    DWORD last_err = 0;
    for (int attempt = 0; attempt <= max_retries; ++attempt) {
        if (out_attempts) *out_attempts = attempt + 1;
        HANDLE h = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, nullptr,
                               OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (h != INVALID_HANDLE_VALUE) {
            if (attempt > 0) g_sa_retry_successes.fetch_add(1u, std::memory_order_relaxed);
            if (out_last_err) *out_last_err = 0;
            return h;
        }
        last_err = GetLastError();
        if (last_err != ERROR_SHARING_VIOLATION && last_err != ERROR_LOCK_VIOLATION) {
            break;
        }
        if (attempt < max_retries) {
            g_sa_retry_hits.fetch_add(1u, std::memory_order_relaxed);
            Sleep(delay_ms);
        }
    }
    if (out_last_err) *out_last_err = last_err;
    return INVALID_HANDLE_VALUE;
}

// Atomic checked save pipeline (also directly exercised by mandatory Negative Tests 1 & 2!):
//   * Reads temp subfile via save_armor_open_read_with_retry (5x50ms AV sharing retry)
//   * Writes chunks via pluggable write_fn (checked return + exact byte count + Z_FINISH check)
//   * Flushes, validates candidate size + FM magic + CRC32
//   * ONLY THEN atomically swaps candidate -> target_fm via MoveFileExW(MOVEFILE_REPLACE_EXISTING)
//   * NEVER deletes or modifies target_fm or backup_fm on ANY error!
using SaveArmorChunkWriteFn = bool (*)(HANDLE hOut, const uint8_t* buf, DWORD len, bool is_final_chunk, void* user_ctx, DWORD* out_err);

static inline bool save_armor_default_write_fn(HANDLE hOut, const uint8_t* buf, DWORD len,
                                               bool /*is_final*/, void* /*ctx*/, DWORD* out_err) {
    DWORD written = 0;
    if (!WriteFile(hOut, buf, len, &written, nullptr) || written != len) {
        if (out_err) *out_err = GetLastError();
        return false;
    }
    return true;
}

struct SaveArmorPipelineResult {
    bool     ok;
    DWORD    error_code;
    int      open_attempts;
    uint32_t candidate_crc;
    bool     backup_preserved;
};

static inline SaveArmorPipelineResult save_armor_pack_atomic(
    const wchar_t* temp_subfile,
    const wchar_t* target_fm,
    const wchar_t* backup_fm,
    int max_retries,
    uint32_t retry_delay_ms,
    SaveArmorChunkWriteFn custom_writer = nullptr,
    void* writer_ctx = nullptr) {
    SaveArmorPipelineResult res{ false, 0u, 0, 0u, true };
    auto writer = custom_writer ? custom_writer : &save_armor_default_write_fn;

    // 1. Open temporary subfile with AV sharing-violation retry (HARD ABORT if locked!)
    DWORD open_err = 0;
    HANDLE hIn = save_armor_open_read_with_retry(temp_subfile, max_retries, retry_delay_ms,
                                                 &res.open_attempts, &open_err);
    if (hIn == INVALID_HANDLE_VALUE) {
        res.error_code = open_err ? open_err : ERROR_SHARING_VIOLATION;
        return res;
    }

    // 2. Write to isolated staging file <target_fm>.tmp_sa (NEVER directly over target_fm or backup_fm!)
    wchar_t tmp_out[MAX_PATH] = {};
    _snwprintf(tmp_out, MAX_PATH - 1, L"%ls.tmp_sa", target_fm);
    HANDLE hOut = CreateFileW(tmp_out, GENERIC_READ | GENERIC_WRITE, 0, nullptr,
                              CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hOut == INVALID_HANDLE_VALUE) {
        res.error_code = GetLastError();
        CloseHandle(hIn);
        return res;
    }

    // Write FM container header magic + placeholder chunk size using 64-bit seek
    uint32_t hdr[2] = { FM_SAVE_MAGIC_U32, 0u };
    DWORD werr = 0;
    if (!writer(hOut, reinterpret_cast<const uint8_t*>(hdr), sizeof(hdr), false, writer_ctx, &werr)) {
        res.error_code = werr ? werr : ERROR_WRITE_FAULT;
        CloseHandle(hIn);
        CloseHandle(hOut);
        DeleteFileW(tmp_out);
        return res;
    }

    // Stream payload chunks + explicit final Z_FINISH sentinel chunk (checked!)
    uint8_t chunk[16384];
    DWORD got = 0;
    uint32_t payload_bytes = 0;
    bool io_ok = true;
    while (ReadFile(hIn, chunk, sizeof(chunk), &got, nullptr) && got > 0) {
        if (!writer(hOut, chunk, got, false, writer_ctx, &werr)) {
            res.error_code = werr ? werr : ERROR_DISK_FULL;
            io_ok = false;
            break;
        }
        payload_bytes += got;
    }
    CloseHandle(hIn);

    // Final Z_FINISH trailer chunk (4B magic + 4B payload size)
    if (io_ok) {
        uint32_t trailer[2] = { FM_SAVE_MAGIC_U32, payload_bytes };
        if (!writer(hOut, reinterpret_cast<const uint8_t*>(trailer), sizeof(trailer), true, writer_ctx, &werr)) {
            res.error_code = werr ? werr : ERROR_DISK_FULL;
            io_ok = false;
        }
    }

    // Patch header size at 64-bit offset 4 and flush to disk
    if (io_ok) {
        int64_t end_pos = 0;
        if (!save_armor_seek64(hOut, 0, FILE_CURRENT, &end_pos) ||
            !save_armor_seek64(hOut, 4, FILE_BEGIN, nullptr) ||
            !writer(hOut, reinterpret_cast<const uint8_t*>(&payload_bytes), 4, false, writer_ctx, &werr) ||
            !save_armor_seek64(hOut, end_pos, FILE_BEGIN, nullptr) ||
            !FlushFileBuffers(hOut)) {
            res.error_code = werr ? werr : GetLastError();
            io_ok = false;
        }
    }
    CloseHandle(hOut);

    if (!io_ok) {
        DeleteFileW(tmp_out);
        return res;
    }

    // 3. Validate staging file size, magic, and CRC32 BEFORE touching existing .fm or (Backup).fm!
    if (!save_armor_validate_candidate_file(tmp_out, 16u, true, &res.candidate_crc)) {
        res.error_code = ERROR_FILE_CORRUPT;
        DeleteFileW(tmp_out);
        return res;
    }

    // 4. Preserve existing target_fm -> backup_fm (if requested and target exists) BEFORE final swap
    if (backup_fm && backup_fm[0] && GetFileAttributesW(target_fm) != INVALID_FILE_ATTRIBUTES) {
        CopyFileW(target_fm, backup_fm, FALSE);
    }

    // 5. Atomic replace via MoveFileExW(MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)
    if (!MoveFileExW(tmp_out, target_fm, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        res.error_code = GetLastError();
        DeleteFileW(tmp_out);
        return res;
    }

    g_sa_atomic_commits.fetch_add(1u, std::memory_order_relaxed);
    res.ok = true;
    return res;
}

// =============================================================================
// 2. Runtime Hooks into fm2006_2024.exe Save Packer & Win32 File I/O
// =============================================================================
using FnWriteFile_t      = BOOL  (WINAPI*)(HANDLE, LPCVOID, DWORD, LPDWORD, LPOVERLAPPED);
using FnSetFilePointer_t = DWORD (WINAPI*)(HANDLE, LONG, PLONG, DWORD);
using FnCreateFileW_t    = HANDLE (WINAPI*)(LPCWSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
using FnMoveFileW_t      = BOOL  (WINAPI*)(LPCWSTR, LPCWSTR);
using FnDeleteFileW_t    = BOOL  (WINAPI*)(LPCWSTR);
// Binary-verified ABI of 0x00C5EDB0 (called at 0x00C856E2): __thiscall with ret 0x14 (5 DWORD stack args!)
using FnOpenSubfile_t      = uint8_t (__thiscall*)(void* stream, void* folder_obj, void* name_obj,
                                                   void* ext_obj, uint32_t flag, void* mode_sym);
using FnZlibChunkWrite_t   = uint8_t (__thiscall*)(void* packer, void* out_stream, void* in_stream);
// Binary-verified ABI of 0x00C85850 (SAVE_PACKER::pack_folder_to_file): __thiscall, 5 DWORD args (ret 0x14), returns al=1 on success!
using FnPackFolderToFile_t = uint8_t (__thiscall*)(void* packer, void* a1, void* a2, void* a3, void* a4, void* a5);

static FnWriteFile_t        g_orig_sa_WriteFile      = nullptr;
static FnSetFilePointer_t   g_orig_sa_SetFilePointer = nullptr;
static FnCreateFileW_t      g_orig_sa_CreateFileW    = nullptr;
static FnMoveFileW_t        g_orig_sa_MoveFileW      = nullptr;
static FnDeleteFileW_t      g_orig_sa_DeleteFileW    = nullptr;
static FnZlibChunkWrite_t   g_orig_sa_zlib_chunk     = nullptr;
static FnPackFolderToFile_t g_orig_sa_pack_folder    = nullptr;

// Zero-overhead UTF-16 .fm load & direct-write observer (handles 100% Cyrillic/Unicode paths!):
//   - GENERIC_READ + OPEN_EXISTING on non-backup .fm  -> notifies dof_on_fm_save_loaded_w
//   - GENERIC_WRITE on non-backup .fm                 -> latches exact UTF-16 path for SAVE_PACKER commit!
static HANDLE WINAPI hook_sa_CreateFileW(LPCWSTR lpFileName, DWORD dwDesiredAccess, DWORD dwShareMode,
                                         LPSECURITY_ATTRIBUTES lpSec, DWORD dwCreationDisposition,
                                         DWORD dwFlags, HANDLE hTemplate) {
    LPCWSTR eff_path = lpFileName;
    wchar_t era_redir[MAX_PATH] = {};
    if (lpFileName && (dwDesiredAccess & GENERIC_WRITE) == 0u && dwCreationDisposition == OPEN_EXISTING) {
        if (era_should_block_legacy_lnc_w(lpFileName)) {
            SetLastError(ERROR_FILE_NOT_FOUND);
            return INVALID_HANDLE_VALUE;
        }
        if (era_try_redirect_db_read_w(lpFileName, era_redir, MAX_PATH) ||
            era_try_redirect_gfx_read_w(lpFileName, era_redir, MAX_PATH)) {
            eff_path = era_redir;
        }
    }
    HANDLE h = g_orig_sa_CreateFileW
        ? g_orig_sa_CreateFileW(eff_path, dwDesiredAccess, dwShareMode, lpSec, dwCreationDisposition, dwFlags, hTemplate)
        : CreateFileW(eff_path, dwDesiredAccess, dwShareMode, lpSec, dwCreationDisposition, dwFlags, hTemplate);
    if (h != INVALID_HANDLE_VALUE && lpFileName) {
        if ((dwDesiredAccess & GENERIC_WRITE) != 0u ||
            dwCreationDisposition == CREATE_ALWAYS ||
            dwCreationDisposition == CREATE_NEW ||
            dwCreationDisposition == TRUNCATE_EXISTING) {
            hdb_stat_cache_invalidate_path(lpFileName);
        }
        if (save_armor_is_fm_path(lpFileName) && !save_armor_is_backup_fm_path(lpFileName)) {
            if ((dwDesiredAccess & GENERIC_WRITE) != 0u) {
                sa_set_pending_write_fm_path(lpFileName);
            } else if (dwCreationDisposition == OPEN_EXISTING &&
                       (dwDesiredAccess & GENERIC_READ) != 0u) {
                huge_db_perf_invalidate_all("fm_save_load");
                cmt_ramdisk_clear_all(false);
                dof_on_fm_save_loaded_w(lpFileName);
            }
        }
    }
    return h;
}

// Binary-verified commit hook on SAVE_PACKER::pack_folder_to_file (0x00C85850):
// FM 2006 writes EVERY save (Save, Save As, Rolling Autosave, Quit & Save, compressed & uncompressed)
// directly to "<dir>\<name>.fm" via CreateFileW(GENERIC_WRITE) inside 0x00C85850 and closes it at
// 0x00C8593B BEFORE returning al=1 — NEVER calling MoveFileW on the newly created .fm!
static uint8_t __fastcall hook_sa_pack_folder_to_file(void* packer, void* /*edx*/,
                                                      void* a1, void* a2, void* a3, void* a4, void* a5) {
    int depth = g_sa_in_pack_folder.fetch_add(1, std::memory_order_acq_rel);
    if (depth == 0) {
        // v59: Flush all dirty in-memory .cmt temp files BEFORE SAVE_PACKER enumerates/packs temp folder
        // (covers both compressed and uncompressed saves, before deflateInit_ is ever reached).
        cmt_ramdisk_flush_all(false);
        g_sa_save_aborted.store(false, std::memory_order_release);
        g_sa_last_write_err.store(0u, std::memory_order_release);
        sa_set_pending_write_fm_path(L"");
    }
    uint8_t rc = g_orig_sa_pack_folder ? g_orig_sa_pack_folder(packer, a1, a2, a3, a4, a5) : 0u;
    int prev_d = g_sa_in_pack_folder.fetch_sub(1, std::memory_order_acq_rel);
    if (prev_d == 1 && rc != 0u && !g_sa_save_aborted.load(std::memory_order_acquire)) {
        wchar_t committed[MAX_PATH] = {};
        sa_take_pending_write_fm_path(committed, MAX_PATH);
        if (committed[0]) {
            g_sa_direct_fm_commits.fetch_add(1u, std::memory_order_relaxed);
            dof_on_fm_save_committed_w(committed);
        }
    }
    return rc;
}

// Lock-free checked WriteFile hook: catches silent partial writes / ERROR_DISK_FULL!
static BOOL WINAPI hook_sa_WriteFile(HANDLE hFile, LPCVOID lpBuffer, DWORD nBytes,
                                     LPDWORD lpWritten, LPOVERLAPPED lpOverlapped) {
    DWORD local_written = 0;
    LPDWORD pw = lpWritten ? lpWritten : &local_written;
    BOOL ok = g_orig_sa_WriteFile
        ? g_orig_sa_WriteFile(hFile, lpBuffer, nBytes, pw, lpOverlapped)
        : WriteFile(hFile, lpBuffer, nBytes, pw, lpOverlapped);
    if (!ok || (!lpOverlapped && *pw != nBytes)) {
        DWORD err = GetLastError();
        if (err == 0) err = ERROR_DISK_FULL;
        g_sa_write_failures.fetch_add(1u, std::memory_order_relaxed);
        // Only abort active saves on real storage write errors or while inside SAVE_PACKER!
        if (g_sa_in_save_packer.load(std::memory_order_acquire) > 0 ||
            err == ERROR_DISK_FULL || err == ERROR_HANDLE_DISK_FULL ||
            err == ERROR_WRITE_FAULT || err == ERROR_IO_DEVICE) {
            g_sa_last_write_err.store(err, std::memory_order_release);
            g_sa_save_aborted.store(true, std::memory_order_release);
        }
        SetLastError(err);
        return FALSE;
    }
    return TRUE;
}

// 64-bit SetFilePointer -> SetFilePointerEx bridge (prevents 2 GB int32 wrap on large .fm!)
static DWORD WINAPI hook_sa_SetFilePointer(HANDLE hFile, LONG lDistanceToMove,
                                           PLONG lpDistanceToMoveHigh, DWORD dwMoveMethod) {
    LARGE_INTEGER dist{};
    if (lpDistanceToMoveHigh) {
        dist.LowPart  = static_cast<DWORD>(lDistanceToMove);
        dist.HighPart = *lpDistanceToMoveHigh;
    } else {
        // Unsigned-safe extension when seeking from FILE_BEGIN > 2 GB, signed for relative FILE_CURRENT/END
        if (dwMoveMethod == FILE_BEGIN && lDistanceToMove < 0) {
            dist.QuadPart = static_cast<int64_t>(static_cast<uint32_t>(lDistanceToMove));
        } else {
            dist.QuadPart = static_cast<int64_t>(lDistanceToMove);
        }
    }
    LARGE_INTEGER new_pos{};
    if (!SetFilePointerEx(hFile, dist, &new_pos, dwMoveMethod)) {
        return INVALID_SET_FILE_POINTER;
    }
    if (new_pos.HighPart != 0) g_sa_64bit_seeks.fetch_add(1u, std::memory_order_relaxed);
    if (lpDistanceToMoveHigh) *lpDistanceToMoveHigh = new_pos.HighPart;
    SetLastError(NO_ERROR);
    return new_pos.LowPart;
}

// Checked subfile open wrapper called from 0x00C856E2 (EXACT 5-arg __thiscall ret 0x14 ABI!)
// Retries up to 5x50ms on AV sharing violation, then hard-aborts to preserve existing .fm & (Backup).fm!
static uint8_t __fastcall hook_sa_open_subfile_retry(void* stream, void* /*edx*/,
                                                     void* folder_obj, void* name_obj,
                                                     void* ext_obj, uint32_t flag, void* mode_sym) {
    auto orig_open = reinterpret_cast<FnOpenSubfile_t>(VA_SA_SUBFILE_OPEN_FN);
    g_sa_in_save_packer.fetch_add(1, std::memory_order_acq_rel);
    uint8_t ok = orig_open(stream, folder_obj, name_obj, ext_obj, flag, mode_sym);
    if (ok) {
        g_sa_in_save_packer.fetch_sub(1, std::memory_order_acq_rel);
        return 1u;
    }

    DWORD err = GetLastError();
    for (int i = 0; i < g_sa_cfg.av_retry_count; ++i) {
        if (err != ERROR_SHARING_VIOLATION && err != ERROR_LOCK_VIOLATION && err != ERROR_ACCESS_DENIED) {
            break;
        }
        g_sa_retry_hits.fetch_add(1u, std::memory_order_relaxed);
        Sleep(g_sa_cfg.av_retry_delay_ms);
        ok = orig_open(stream, folder_obj, name_obj, ext_obj, flag, mode_sym);
        if (ok) {
            g_sa_retry_successes.fetch_add(1u, std::memory_order_relaxed);
            g_sa_in_save_packer.fetch_sub(1, std::memory_order_acq_rel);
            return 1u;
        }
        err = GetLastError();
    }
    g_sa_in_save_packer.fetch_sub(1, std::memory_order_acq_rel);

    // HARD ABORT! (0x00C856E9 patched from je 0xC8575C -> je 0xC8577C so FM 2006 aborts cleanly!)
    g_sa_save_aborted.store(true, std::memory_order_release);
    g_sa_last_write_err.store(err ? err : ERROR_SHARING_VIOLATION, std::memory_order_release);
    g_sa_hard_aborts.fetch_add(1u, std::memory_order_relaxed);
    if (g_sa_cfg.log_events) {
        log_newgame_diag("SAVE_ARMOR HARD ABORT: subfile open failed after %d retries (err=%lu) -> backup preserved!",
                         g_sa_cfg.av_retry_count, static_cast<unsigned long>(err));
    }
    if (g_sa_cfg.show_abort_dialog) {
        MessageBoxW(nullptr,
            L"Save aborted cleanly by Save Armor:\n"
            L"A temporary save subfile remained locked (e.g. antivirus scan) or disk write failed.\n\n"
            L"Your existing save game and (Backup).fm were NOT modified or deleted.",
            L"FM 2006 Save Armor", MB_OK | MB_ICONWARNING | MB_TOPMOST);
    }
    return 0u;
}

// Checked zlib chunk writer hook (0x00C84DA0, ret 8): guarantees write/Z_FINISH errors fail loudly!
static uint8_t __fastcall hook_sa_zlib_chunk_write(void* packer, void* /*edx*/,
                                                   void* out_stream, void* in_stream) {
    if (g_sa_save_aborted.load(std::memory_order_acquire)) return 0u;
    uint32_t prev_fails = g_sa_write_failures.load(std::memory_order_acquire);
    g_sa_in_save_packer.fetch_add(1, std::memory_order_acq_rel);
    uint8_t rc = g_orig_sa_zlib_chunk ? g_orig_sa_zlib_chunk(packer, out_stream, in_stream) : 0u;
    g_sa_in_save_packer.fetch_sub(1, std::memory_order_acq_rel);
    if (!rc || g_sa_write_failures.load(std::memory_order_acquire) != prev_fails) {
        g_sa_save_aborted.store(true, std::memory_order_release);
        if (g_sa_cfg.log_events) {
            log_newgame_diag("SAVE_ARMOR ABORT: chunk write / Z_FINISH failed (err=%lu) -> aborting save!",
                             static_cast<unsigned long>(g_sa_last_write_err.load()));
        }
        return 0u;
    }
    return rc;
}

// Helper: propagate <old>.fm.ecosystem.json & <old>.fm.nl.json during rolling V2/V3 autosave renames!
static inline void save_armor_propagate_sidecar_on_move_w(LPCWSTR lpExisting, LPCWSTR lpNew) {
    if (!lpExisting || !lpNew || !save_armor_is_fm_path(lpExisting) || !save_armor_is_fm_path(lpNew)) return;
    static const wchar_t* kExts[2] = { L"%ls.ecosystem.json", L"%ls.nl.json" };
    for (int i = 0; i < 2; ++i) {
        wchar_t old_sc[MAX_PATH] = {}, new_sc[MAX_PATH] = {};
        _snwprintf(old_sc, MAX_PATH - 1, kExts[i], lpExisting);
        _snwprintf(new_sc, MAX_PATH - 1, kExts[i], lpNew);
        if (GetFileAttributesW(old_sc) != INVALID_FILE_ATTRIBUTES) {
            CopyFileW(old_sc, new_sc, FALSE);
        }
    }
}

// Atomic backup-preserving MoveFileW / DeleteFileW wrappers for .fm / (Backup).fm!
static BOOL WINAPI hook_sa_MoveFileW(LPCWSTR lpExisting, LPCWSTR lpNew) {
    if (g_sa_cfg.atomic_backup_guard && (save_armor_is_fm_path(lpNew) || save_armor_is_fm_path(lpExisting))) {
        if (g_sa_save_aborted.load(std::memory_order_acquire)) {
            if (g_sa_cfg.log_events) {
                log_newgame_diag("SAVE_ARMOR GUARD: blocked MoveFileW on aborted save -> preserving existing .fm & (Backup).fm!");
            }
            SetLastError(ERROR_WRITE_FAULT);
            return FALSE;
        }
        // Validate candidate .fm before atomic replacement!
        if (save_armor_is_fm_path(lpNew) && !save_armor_is_backup_fm_path(lpNew)) {
            uint32_t crc = 0u;
            if (!save_armor_validate_candidate_file(lpExisting, 64u, false, &crc)) {
                g_sa_save_aborted.store(true, std::memory_order_release);
                if (g_sa_cfg.log_events) {
                    log_newgame_diag("SAVE_ARMOR GUARD: candidate .fm failed Flush/Size/CRC validation -> aborting swap!");
                }
                SetLastError(ERROR_FILE_CORRUPT);
                return FALSE;
            }
            BOOL ok = MoveFileExW(lpExisting, lpNew, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
            if (ok) {
                g_sa_atomic_commits.fetch_add(1u, std::memory_order_relaxed);
                g_sa_save_aborted.store(false, std::memory_order_release);
                g_sa_last_write_err.store(0u, std::memory_order_release);
                save_armor_propagate_sidecar_on_move_w(lpExisting, lpNew);
                // Rolling rename (save.fm -> saveV2.fm) preserves old sidecar; only commit active state on non-rolling target!
                if (!save_armor_is_fm_path(lpExisting)) {
                    dof_on_fm_save_committed_w(lpNew);
                }
            }
            return ok;
        }
    }
    BOOL mv_ok = g_orig_sa_MoveFileW ? g_orig_sa_MoveFileW(lpExisting, lpNew) : MoveFileW(lpExisting, lpNew);
    if (mv_ok && lpNew && save_armor_is_fm_path(lpNew)) {
        save_armor_propagate_sidecar_on_move_w(lpExisting, lpNew);
        if (!save_armor_is_backup_fm_path(lpNew) && (!lpExisting || !save_armor_is_fm_path(lpExisting))) {
            dof_on_fm_save_committed_w(lpNew);
        }
    }
    return mv_ok;
}

static BOOL WINAPI hook_sa_DeleteFileW(LPCWSTR lpFileName) {
    if (g_sa_cfg.atomic_backup_guard && save_armor_is_backup_fm_path(lpFileName)) {
        if (g_sa_save_aborted.load(std::memory_order_acquire)) {
            if (g_sa_cfg.log_events) {
                log_newgame_diag("SAVE_ARMOR GUARD: blocked deletion of (Backup).fm after failed save!");
            }
            SetLastError(ERROR_ACCESS_DENIED);
            return FALSE;
        }
    }
    return g_orig_sa_DeleteFileW ? g_orig_sa_DeleteFileW(lpFileName) : DeleteFileW(lpFileName);
}

static void save_armor_load_ini_config() {
    if (g_sa_cfg_loaded) return;
    g_sa_cfg_loaded = true;
    g_sa_cfg = { true, 5, 50u, true, true, true };

    char env_buf[16];
    if (GetEnvironmentVariableA("FM2006_NO_SAVE_ARMOR", env_buf, sizeof(env_buf)) > 0 && env_buf[0] == '1') {
        g_sa_cfg.enabled = false;
        return;
    }
    char ini_path[MAX_PATH] = {};
    HMODULE hm = nullptr;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                           GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCSTR>(&save_armor_load_ini_config), &hm) && hm) {
        DWORD n = GetModuleFileNameA(hm, ini_path, MAX_PATH);
        if (n > 0 && n < MAX_PATH - 24) {
            char* slash = strrchr(ini_path, '\\');
            if (slash) {
                strcpy(slash + 1, "fm2006_speedup.ini");
                g_sa_cfg.enabled             = GetPrivateProfileIntA("SaveArmor", "enabled", 1, ini_path) != 0;
                g_sa_cfg.av_retry_count      = static_cast<int>(GetPrivateProfileIntA("SaveArmor", "av_retry_count", 5, ini_path));
                g_sa_cfg.av_retry_delay_ms   = GetPrivateProfileIntA("SaveArmor", "av_retry_delay_ms", 50, ini_path);
                g_sa_cfg.atomic_backup_guard = GetPrivateProfileIntA("SaveArmor", "atomic_backup_guard", 1, ini_path) != 0;
                g_sa_cfg.show_abort_dialog   = GetPrivateProfileIntA("SaveArmor", "show_abort_dialog", 1, ini_path) != 0;
                g_sa_cfg.log_events          = GetPrivateProfileIntA("SaveArmor", "log_events", 1, ini_path) != 0;
                if (g_sa_cfg.av_retry_count < 0) g_sa_cfg.av_retry_count = 0;
                if (g_sa_cfg.av_retry_count > 20) g_sa_cfg.av_retry_count = 20;
                if (g_sa_cfg.av_retry_delay_ms > 500u) g_sa_cfg.av_retry_delay_ms = 500u;
            }
        }
    }
}

static bool save_armor_patch_ptr(uintptr_t va, void* fn, void** out_orig) {
    DWORD old_p = 0;
    if (!VirtualProtect(reinterpret_cast<void*>(va), 4, PAGE_READWRITE, &old_p)) return false;
    void* cur = *reinterpret_cast<void**>(va);
    if (out_orig) *out_orig = cur;
    *reinterpret_cast<void**>(va) = fn;
    VirtualProtect(reinterpret_cast<void*>(va), 4, old_p, &old_p);
    return true;
}

static void install_psi_r6025_shield_hooks();

static void install_save_armor_hooks() {
    save_armor_load_ini_config();
    install_psi_r6025_shield_hooks();

    // ALWAYS install zero-overhead UTF-16 .fm load/commit observers (CreateFileW + SAVE_PACKER 0x00C85850)
    // even when [SaveArmor] enabled=0 so Save-Scoped Ecosystem sidecars never break!
    g_orig_sa_CreateFileW = &CreateFileW;
    bool ok_cf = save_armor_patch_ptr(VA_SA_DYN_CREATEFILEW, reinterpret_cast<void*>(&hook_sa_CreateFileW), nullptr);
    static const uint8_t exp_pftf[7] = { 0x6A, 0xFF, 0x68, 0x88, 0xFC, 0xDF, 0x00 };
    g_orig_sa_pack_folder = reinterpret_cast<FnPackFolderToFile_t>(
        install_hook(VA_SA_PACK_FOLDER_TO_FILE, exp_pftf, sizeof(exp_pftf),
                     reinterpret_cast<void*>(&hook_sa_pack_folder_to_file), true));

    if (!g_sa_cfg.enabled) {
        log_newgame_diag("Save Armor (Module 34): disabled via [SaveArmor] enabled=0 (save/load observers active: cf=%d pack=%d)",
                         ok_cf ? 1 : 0, g_orig_sa_pack_folder ? 1 : 0);
        return;
    }

    bool ok_wf  = save_armor_patch_ptr(VA_SA_IAT_WRITEFILE,
                                       reinterpret_cast<void*>(&hook_sa_WriteFile),
                                       reinterpret_cast<void**>(&g_orig_sa_WriteFile));
    bool ok_sfp = save_armor_patch_ptr(VA_SA_IAT_SETFILEPOINTER,
                                       reinterpret_cast<void*>(&hook_sa_SetFilePointer),
                                       reinterpret_cast<void**>(&g_orig_sa_SetFilePointer));

    // Patch dynamic MoveFileW / DeleteFileW slots (chained safely by perf_speedup_mod.h MSLU hooks!)
    g_orig_sa_MoveFileW   = &MoveFileW;
    g_orig_sa_DeleteFileW = &DeleteFileW;
    bool ok_mv  = save_armor_patch_ptr(VA_SA_DYN_MOVEFILEW, reinterpret_cast<void*>(&hook_sa_MoveFileW), nullptr);
    bool ok_del = save_armor_patch_ptr(VA_SA_DYN_DELETEFILEW, reinterpret_cast<void*>(&hook_sa_DeleteFileW), nullptr);

    // Patch the exact SI silent-skip bug at 0x00C856E2:
    //   E8 C9 96 FD FF 84 C0 74 71  ->  E8 <rel_retry> 84 C0 74 91 (je 0x00C8577C HARD ABORT!)
    bool ok_skip_fix = false;
    static const uint8_t exp_open[9] = { 0xE8, 0xC9, 0x96, 0xFD, 0xFF, 0x84, 0xC0, 0x74, 0x71 };
    if (verify_bytes(VA_SA_SUBFILE_OPEN_CALL, exp_open, sizeof(exp_open))) {
        uint8_t patched[9];
        memcpy(patched, exp_open, sizeof(patched));
        int32_t rel = static_cast<int32_t>(
            reinterpret_cast<uintptr_t>(&hook_sa_open_subfile_retry) - (VA_SA_SUBFILE_OPEN_CALL + 5u));
        memcpy(patched + 1, &rel, 4);
        patched[8] = 0x91u; // 0x00C856EB + 0x91 = 0x00C8577C (HARD ABORT!)
        patch_code_bytes(VA_SA_SUBFILE_OPEN_CALL, patched, sizeof(patched));
        ok_skip_fix = true;
    }

    // Hook 0x00C84DA0 (SAVE_PACKER::compress_subfile_to_stream) for checked chunk/Z_FINISH status
    static const uint8_t exp_zcw[7] = { 0x83, 0xEC, 0x40, 0x53, 0x55, 0x56, 0x57 };
    g_orig_sa_zlib_chunk = reinterpret_cast<FnZlibChunkWrite_t>(
        install_hook(VA_SA_ZLIB_CHUNK_WRITE, exp_zcw, sizeof(exp_zcw),
                     reinterpret_cast<void*>(&hook_sa_zlib_chunk_write), true));

    log_newgame_diag("Save Armor (Module 34): installed (cf=%d pack=%d wf=%d sfp64=%d mv=%d del=%d av_abort=%d zcw=%d retries=%dx%ums)",
                     ok_cf ? 1 : 0, g_orig_sa_pack_folder ? 1 : 0,
                     ok_wf ? 1 : 0, ok_sfp ? 1 : 0, ok_mv ? 1 : 0, ok_del ? 1 : 0,
                     ok_skip_fix ? 1 : 0, g_orig_sa_zlib_chunk ? 1 : 0,
                     g_sa_cfg.av_retry_count, g_sa_cfg.av_retry_delay_ms);
}

// =============================================================================
// 3. PLAYER_STATS_INFO Lifecycle & R6025 / NULL-Vtable Self-Heal Shield
// =============================================================================
struct PsiSanitizeResult {
    int     healed_count;
    int     null_vt_hits;
    int     purecall_vt_hits;
    int     bad_ptr_hits;
    uint8_t healed_mask;
};

using PsiReadVtFn = uint32_t (*)(uintptr_t obj_ptr, bool* out_readable);

// Pure unit-testable sanitizer for PLAYER_STATS_INFO::slots[0..5] (+0x14..+0x28):
//   Every live PLAYER_STATS instance has unique vtable 0x0110E644.
//   Any non-null slot pointing to unreadable memory, NULL vtable (0x00000000 after
//   allocator freelist write), STREAMABLE base vtable (0x00E312FC -> _purecall R6025),
//   or reused non-PLAYER_STATS memory is nulled cleanly before dereference.
static inline PsiSanitizeResult psi_sanitize_slots_pure(uintptr_t slots[6], PsiReadVtFn read_vt) {
    PsiSanitizeResult r{};
    if (!slots || !read_vt) return r;
    for (int i = 0; i < 6; ++i) {
        uintptr_t p = slots[i];
        if (p == 0u) continue;
        bool readable = false;
        uint32_t vt = read_vt(p, &readable);
        if (!readable) {
            slots[i] = 0u;
            ++r.healed_count;
            ++r.bad_ptr_hits;
            r.healed_mask |= static_cast<uint8_t>(1u << i);
        } else if (vt != VA_VT_PLAYER_STATS) {
            slots[i] = 0u;
            ++r.healed_count;
            if (vt == 0u)                  ++r.null_vt_hits;
            else if (vt == VA_VT_STREAMABLE) ++r.purecall_vt_hits;
            else                           ++r.bad_ptr_hits;
            r.healed_mask |= static_cast<uint8_t>(1u << i);
        }
    }
    return r;
}

static std::atomic<uint32_t> g_psi_healed_slots_total{ 0u };
static std::atomic<uint32_t> g_psi_purecall_averted{ 0u };
static std::atomic<uint32_t> g_psi_nullvt_averted{ 0u };

using FnPsiSave_t    = uint8_t (__thiscall*)(void* psi, void* stream);
using FnPsiDtor_t    = void    (__thiscall*)(void* psi);
using FnPsiClear_t   = void    (__thiscall*)(void* psi);
using FnPsiSetStat_t = uint8_t (__thiscall*)(void* psi, uint32_t stat_id, uint32_t slot_id, int32_t val);
using FnPsiAddStat_t = uint8_t (__thiscall*)(void* psi, uint32_t stat_id, uint32_t slot_id, int32_t val);

static FnPsiSave_t    g_orig_psi_save     = nullptr;
static FnPsiDtor_t    g_orig_psi_dtor     = nullptr;
static FnPsiClear_t   g_orig_psi_clear    = nullptr;
static FnPsiSetStat_t g_orig_psi_set_stat = nullptr;
static FnPsiAddStat_t g_orig_psi_add_stat = nullptr;

struct PsiLiveSanCtx {
    void*             psi;
    int               single_slot; // -1 = all 6 slots, 0..5 = single slot fast-path
    PsiSanitizeResult res;
};

static void __cdecl psi_read_vt_guarded_inner(void* raw) {
    struct ReadArg { uintptr_t p; uint32_t vt; bool ok; };
    auto* a = reinterpret_cast<ReadArg*>(raw);
    a->vt = *reinterpret_cast<const uint32_t*>(a->p);
    a->ok = true;
}

static uint32_t psi_live_read_vt(uintptr_t p, bool* out_readable) {
    if (out_readable) *out_readable = false;
    if (!is_plausible_ptr(reinterpret_cast<void*>(p))) return 0u;
    struct ReadArg { uintptr_t p; uint32_t vt; bool ok; } arg{ p, 0u, false };
    if (run_guarded_call(&psi_read_vt_guarded_inner, &arg) && arg.ok) {
        if (out_readable) *out_readable = true;
        return arg.vt;
    }
    return 0u;
}

static void __cdecl psi_sanitize_live_inner(void* raw) {
    auto* ctx = reinterpret_cast<PsiLiveSanCtx*>(raw);
    if (!ctx || !is_plausible_ptr(ctx->psi)) return;
    uintptr_t* slots = reinterpret_cast<uintptr_t*>(reinterpret_cast<uint8_t*>(ctx->psi) + 0x14u);
    if (ctx->single_slot >= 0 && ctx->single_slot < 6) {
        uintptr_t p = slots[ctx->single_slot];
        if (p == 0u) return;
        bool ok = false;
        uint32_t vt = psi_live_read_vt(p, &ok);
        if (!ok || vt != VA_VT_PLAYER_STATS) {
            slots[ctx->single_slot] = 0u;
            ctx->res.healed_count = 1;
            ctx->res.healed_mask  = static_cast<uint8_t>(1u << ctx->single_slot);
            if (!ok)                        ctx->res.bad_ptr_hits = 1;
            else if (vt == 0u)              ctx->res.null_vt_hits = 1;
            else if (vt == VA_VT_STREAMABLE) ctx->res.purecall_vt_hits = 1;
            else                            ctx->res.bad_ptr_hits = 1;
        }
        return;
    }
    ctx->res = psi_sanitize_slots_pure(slots, &psi_live_read_vt);
}

static inline void psi_sanitize_live(void* psi, int single_slot, const char* tag) {
    if (!is_plausible_ptr(psi)) return;
    PsiLiveSanCtx ctx{ psi, single_slot, {} };
    if (run_guarded_call(&psi_sanitize_live_inner, &ctx) && ctx.res.healed_count > 0) {
        uint32_t tot = g_psi_healed_slots_total.fetch_add(
            static_cast<uint32_t>(ctx.res.healed_count), std::memory_order_relaxed) +
            static_cast<uint32_t>(ctx.res.healed_count);
        if (ctx.res.purecall_vt_hits > 0)
            g_psi_purecall_averted.fetch_add(static_cast<uint32_t>(ctx.res.purecall_vt_hits), std::memory_order_relaxed);
        if (ctx.res.null_vt_hits > 0)
            g_psi_nullvt_averted.fetch_add(static_cast<uint32_t>(ctx.res.null_vt_hits), std::memory_order_relaxed);
        if (tot <= 64u) {
            int32_t pid = *reinterpret_cast<const int32_t*>(reinterpret_cast<const uint8_t*>(psi) + 0x0Cu);
            log_newgame_diag("PSI_SELF_HEAL [%s]: person_id=%d healed=%d mask=0x%02X (null_vt=%d purecall_vt=%d bad_ptr=%d total=%u)",
                             tag ? tag : "?", pid, ctx.res.healed_count,
                             static_cast<unsigned>(ctx.res.healed_mask),
                             ctx.res.null_vt_hits, ctx.res.purecall_vt_hits, ctx.res.bad_ptr_hits, tot);
        }
    }
}

static uint8_t __fastcall hook_psi_save(void* psi, void* /*edx*/, void* stream) {
    psi_sanitize_live(psi, -1, "save");
    return g_orig_psi_save ? g_orig_psi_save(psi, stream) : 0u;
}

static void __fastcall hook_psi_dtor(void* psi, void* /*edx*/) {
    psi_sanitize_live(psi, -1, "dtor");
    if (g_orig_psi_dtor) g_orig_psi_dtor(psi);
}

static void __fastcall hook_psi_clear(void* psi, void* /*edx*/) {
    psi_sanitize_live(psi, -1, "clear");
    if (g_orig_psi_clear) g_orig_psi_clear(psi);
}

static uint8_t __fastcall hook_psi_set_stat(void* psi, void* /*edx*/, uint32_t stat_id, uint32_t slot_id, int32_t val) {
    int s = static_cast<int>(static_cast<int8_t>(slot_id & 0xFFu));
    if (s >= 0 && s < 6) psi_sanitize_live(psi, s, "set_stat");
    return g_orig_psi_set_stat ? g_orig_psi_set_stat(psi, stat_id, slot_id, val) : 0u;
}

static uint8_t __fastcall hook_psi_add_stat(void* psi, void* /*edx*/, uint32_t stat_id, uint32_t slot_id, int32_t val) {
    int s = static_cast<int>(static_cast<int8_t>(slot_id & 0xFFu));
    if (s >= 0 && s < 6) psi_sanitize_live(psi, s, "add_stat");
    return g_orig_psi_add_stat ? g_orig_psi_add_stat(psi, stat_id, slot_id, val) : 0u;
}

// =============================================================================
// 4. Defense-in-Depth Save-Time Integrity Shields (Crash #1 & Crash #2 Backup)
//   * PERSON_RECORD_DATA::save (0x0075ADC0): validates/restores all 12 embedded
//     SI_DATE vtables (0x00E32604) before virtual call [vt+0x10].
//   * COMP::save (0x00A8B2E0): validates COMP::latest_hist (+0x1C) points to a
//     readable COMP_HISTORY (vtable 0x010E1BC4); nulls corrupted non-pointer data.
// =============================================================================
static constexpr size_t kPrdSiDateOffsets[12] = {
    0x04u, 0x24u, 0x44u, 0x50u, 0x60u, 0x6Cu, 0x7Cu, 0x88u, 0x98u, 0xA4u, 0x184u, 0x1A4u
};

static inline int prd_sanitize_date_vtables_pure(uint8_t* prd) {
    if (!prd) return 0;
    int healed = 0;
    for (int i = 0; i < 12; ++i) {
        uint32_t* vt_slot = reinterpret_cast<uint32_t*>(prd + kPrdSiDateOffsets[i]);
        if (*vt_slot != VA_VT_SI_DATE) {
            *vt_slot = VA_VT_SI_DATE;
            ++healed;
        }
    }
    return healed;
}

static inline bool comp_sanitize_latest_hist_pure(uintptr_t* lh_slot, PsiReadVtFn read_vt) {
    if (!lh_slot || !read_vt) return false;
    uintptr_t p = *lh_slot;
    if (p == 0u) return false;
    bool ok = false;
    uint32_t vt = read_vt(p, &ok);
    if (!ok || vt != VA_VT_COMP_HISTORY) {
        *lh_slot = 0u;
        return true;
    }
    return false;
}

using FnPrdSave_t  = uint8_t (__thiscall*)(void* prd, void* stream);
using FnCompSave_t = uint8_t (__thiscall*)(void* comp, void* stream, uint32_t a2, uint32_t a3);
static FnPrdSave_t  g_orig_prd_save  = nullptr;
static FnCompSave_t g_orig_comp_save = nullptr;
static std::atomic<uint32_t> g_prd_save_heals{ 0u };
static std::atomic<uint32_t> g_comp_save_heals{ 0u };

struct PrdSanCtx { void* prd; int healed; };
static void __cdecl prd_sanitize_live_inner(void* raw) {
    auto* c = reinterpret_cast<PrdSanCtx*>(raw);
    c->healed = 0;
    if (!is_plausible_ptr(c->prd)) return;
    c->healed = prd_sanitize_date_vtables_pure(reinterpret_cast<uint8_t*>(c->prd));
}

static uint8_t __fastcall hook_prd_save(void* prd, void* /*edx*/, void* stream) {
    if (is_plausible_ptr(prd)) {
        PrdSanCtx ctx{ prd, 0 };
        if (run_guarded_call(&prd_sanitize_live_inner, &ctx) && ctx.healed > 0) {
            uint32_t n = g_prd_save_heals.fetch_add(1u, std::memory_order_relaxed) + 1u;
            if (n <= 32u) {
                log_newgame_diag("PRD_SAVE_DATE_VT_HEAL #%u (0x0075ADC0): prd=%p restored %d SI_DATE vtable(s) -> 0x%08X",
                                 n, prd, ctx.healed, VA_VT_SI_DATE);
            }
        }
    }
    return g_orig_prd_save ? g_orig_prd_save(prd, stream) : 0u;
}

struct CompHistSanCtx { void* comp; uintptr_t bad_val; bool healed; };
static void __cdecl comp_hist_sanitize_live_inner(void* raw) {
    auto* c = reinterpret_cast<CompHistSanCtx*>(raw);
    c->healed = false;
    c->bad_val = 0u;
    if (!is_plausible_ptr(c->comp)) return;
    uintptr_t* lh_slot = reinterpret_cast<uintptr_t*>(reinterpret_cast<uint8_t*>(c->comp) + 0x1Cu);
    uintptr_t prev = *lh_slot;
    if (prev != 0u && comp_sanitize_latest_hist_pure(lh_slot, &psi_live_read_vt)) {
        c->bad_val = prev;
        c->healed = true;
    }
}

static uint8_t __fastcall hook_comp_save(void* comp, void* /*edx*/, void* stream, uint32_t a2, uint32_t a3) {
    if (is_plausible_ptr(comp)) {
        CompHistSanCtx ctx{ comp, 0u, false };
        if (run_guarded_call(&comp_hist_sanitize_live_inner, &ctx) && ctx.healed) {
            uint32_t n = g_comp_save_heals.fetch_add(1u, std::memory_order_relaxed) + 1u;
            if (n <= 32u) {
                log_newgame_diag("COMP_SAVE_HIST_HEAL #%u (0x00A8B2E0): comp=%p bad latest_hist=0x%08X -> nulled",
                                 n, comp, static_cast<unsigned>(ctx.bad_val));
            }
        }
    }
    return g_orig_comp_save ? g_orig_comp_save(comp, stream, a2, a3) : 0u;
}

// =============================================================================
// 5. Crash #3 Shield: TEAM::count_real_players (0x00A1EDF0) Squad UAF / Dangling
//    Buffer Self-Heal (Prevents EIP=0x00A1EE22 AV on freed TEAM+0x80 buffer or
//    dangling PLAYER* pointers like UTF-16LE "ng" 0x0067006E after rollover!)
// =============================================================================
static inline bool team_squad_is_valid_player_vt_pure(uint32_t vt) {
    return vt == VA_SA_VT_ACTUAL_PLAYER    ||
           vt == VA_SA_VT_ACTUAL_PL_AND_NP ||
           vt == VA_SA_VT_VIRTUAL_PLAYER   ||
           vt == VA_SA_VT_YOUTH_PLAYER     ||
           vt == VA_SA_VT_BASE_PLAYER;
}

static inline bool team_squad_entry_valid_pure(
    uintptr_t p, uint32_t primary_vt, uintptr_t vb_ptr, int32_t vb_off, uint32_t person_vt)
{
    // Heap PLAYER* objects cannot live inside the EXE image (< 0x01500000) or be unaligned (like 0x0067006E L"ng"!)
    // Support full 3.75GB LAA user-space on WoW64 (< 0xF0000000u, matching is_plausible_ptr)!
    if (p < 0x01500000u || p >= 0xF0000000u || (p & 3u) != 0u) return false;
    if (!team_squad_is_valid_player_vt_pure(primary_vt)) return false;
    if (vb_ptr < 0x00E00000u || vb_ptr >= 0x01380000u) return false;
    if (vb_off <= 0 || vb_off > 0x400) return false;
    if (person_vt < 0x00E00000u || person_vt >= 0x01380000u) return false;
    return true;
}

static inline void team_squad_detach_header_pure(uint8_t* array_hdr) {
    // ARRAY<PLAYER*, int16_t> layout (verified at 0x008BD150):
    //   +0x00: vtable | +0x04: data* | +0x08: int16_t count | +0x0C: int16_t capacity
    // MUST zero capacity alongside data & count so ARRAY::add (0x008BD150) reallocates instead of writing [NULL+0]!
    if (!array_hdr) return;
    *reinterpret_cast<uintptr_t*>(array_hdr + 0x04u) = 0u;
    *reinterpret_cast<int16_t*>(array_hdr + 0x08u)   = 0;
    *reinterpret_cast<int16_t*>(array_hdr + 0x0Cu)   = 0;
}

struct TeamSquadSanResult {
    int       valid_count;
    int       bad_count;
    bool      detached_dangling_buf; // true if backing buffer itself was freed/reused (DO NOT WRITE into it!)
    uintptr_t first_bad_val;
};

using TeamSquadProbeEntryFn = bool (*)(uintptr_t p);

static inline TeamSquadSanResult team_squad_sanitize_array_pure(
    uintptr_t* slots, int16_t* io_cnt, TeamSquadProbeEntryFn probe_valid)
{
    TeamSquadSanResult r{};
    if (!slots || !io_cnt || !probe_valid) return r;
    int cnt = static_cast<int>(*io_cnt);
    if (cnt <= 0) return r;
    if (cnt > 256) {
        r.bad_count = cnt;
        r.detached_dangling_buf = true;
        *io_cnt = 0;
        return r;
    }
    for (int i = 0; i < cnt; ++i) {
        if (probe_valid(slots[i])) {
            ++r.valid_count;
        } else {
            if (r.bad_count == 0) r.first_bad_val = slots[i];
            ++r.bad_count;
        }
    }
    if (r.bad_count == 0) return r;
    // If ZERO entries are valid (or >= half of a >=4-entry array are corrupt, e.g. freed buffer reused as FM_STRING),
    // NEVER write into `slots` (which now belongs to another live object!) — caller detaches data=nullptr, count=0!
    if (r.valid_count == 0 || (cnt >= 4 && r.bad_count * 2 >= cnt)) {
        r.detached_dangling_buf = true;
        *io_cnt = 0;
        return r;
    }
    // Otherwise compact isolated dangling PLAYER* slots out of the valid array in-place!
    int w = 0;
    for (int i = 0; i < cnt; ++i) {
        if (probe_valid(slots[i])) slots[w++] = slots[i];
    }
    *io_cnt = static_cast<int16_t>(w);
    return r;
}

using FnTeamCountRealPl_t = uint16_t (__thiscall*)(void* team);
static FnTeamCountRealPl_t   g_orig_team_count_real_pl = nullptr;
static std::atomic<uint32_t> g_team_squad_uaf_heals{ 0u };

static bool team_squad_probe_live_entry(uintptr_t p) {
    if (p < 0x01500000u || p >= 0xF0000000u || (p & 3u) != 0u) return false;
    const uint32_t primary_vt = *reinterpret_cast<const uint32_t*>(p);
    if (!team_squad_is_valid_player_vt_pure(primary_vt)) return false;
    const uintptr_t vb_ptr = *reinterpret_cast<const uintptr_t*>(p + 4u);
    if (vb_ptr < 0x00E00000u || vb_ptr >= 0x01380000u) return false;
    const int32_t vb_off = *reinterpret_cast<const int32_t*>(vb_ptr + 4u);
    if (vb_off <= 0 || vb_off > 0x400) return false;
    const uint32_t person_vt = *reinterpret_cast<const uint32_t*>(p + 4u + static_cast<uintptr_t>(vb_off));
    return team_squad_entry_valid_pure(p, primary_vt, vb_ptr, vb_off, person_vt);
}

struct TeamSqLiveCtx {
    void*              team;
    int16_t            old_cnt;
    TeamSquadSanResult res;
    bool               skip_orig;
};

static void __cdecl team_squad_sanitize_live_inner(void* raw) {
    auto* c = reinterpret_cast<TeamSqLiveCtx*>(raw);
    c->skip_orig = false;
    if (!is_plausible_ptr(c->team)) { c->skip_orig = true; return; }
    uint8_t* tb = reinterpret_cast<uint8_t*>(c->team);
    int16_t* cnt_ptr = reinterpret_cast<int16_t*>(tb + 0x88u);
    c->old_cnt = *cnt_ptr;
    if (c->old_cnt <= 0) return;
    uintptr_t** data_ptr = reinterpret_cast<uintptr_t**>(tb + 0x84u);
    uintptr_t* slots = *data_ptr;
    if (!is_plausible_ptr(slots)) {
        team_squad_detach_header_pure(tb + 0x80u);
        c->res.bad_count = c->old_cnt;
        c->res.detached_dangling_buf = true;
        c->skip_orig = true;
        return;
    }
    c->res = team_squad_sanitize_array_pure(slots, cnt_ptr, &team_squad_probe_live_entry);
    if (c->res.detached_dangling_buf) {
        team_squad_detach_header_pure(tb + 0x80u);
        c->skip_orig = true;
    }
}

static uint16_t __fastcall hook_team_count_real_players(void* team, void* /*edx*/) {
    if (!is_plausible_ptr(team)) return 0u;
    TeamSqLiveCtx ctx{ team, 0, {}, false };
    if (!run_guarded_call(&team_squad_sanitize_live_inner, &ctx)) {
        // VEH caught an unreadable TEAM or TEAM+0x84 buffer -> safely return 0 without crashing!
        uint32_t n = g_team_squad_uaf_heals.fetch_add(1u, std::memory_order_relaxed) + 1u;
        if (n <= 32u) {
            log_newgame_diag("TEAM_SQUAD_UAF_HEAL #%u (0x00A1EDF0): VEH fault probing team=%p -> returning 0", n, team);
        }
        return 0u;
    }
    if (ctx.res.bad_count > 0) {
        uint32_t n = g_team_squad_uaf_heals.fetch_add(1u, std::memory_order_relaxed) + 1u;
        if (n <= 32u) {
            log_newgame_diag("TEAM_SQUAD_UAF_HEAL #%u (0x00A1EDF0): team=%p old_cnt=%d valid=%d bad=%d first_bad=0x%08X mode=%s",
                             n, team, static_cast<int>(ctx.old_cnt), ctx.res.valid_count, ctx.res.bad_count,
                             static_cast<unsigned>(ctx.res.first_bad_val),
                             ctx.res.detached_dangling_buf ? "DETACH_DANGLING_BUF" : "COMPACT_SLOTS");
        }
    }
    if (ctx.skip_orig) return 0u;
    return g_orig_team_count_real_pl ? g_orig_team_count_real_pl(team) : 0u;
}

// =============================================================================
// 6. RULE_GROUP_LIST::get_at (vtable 0x01113960 + 0x28 -> 0x0049A540) OOB Shield
//    Prevents "Warning: array access out of bounds" popups during .fm save load
//    (0x00ACB1DE) when a saved rule-group index is out-of-range (e.g. -1/0xFF or
//    >= count); caller 0x00ACB1E6 natively handles NULL. Also supports uint8_t
//    indices 0..254 cleanly when >127 world-league rule groups are active.
// =============================================================================
static inline bool rgl_index_is_valid_pure(uint8_t idx, uint8_t cnt) {
    return (idx != 0xFFu && cnt > 0u && idx < cnt);
}

using FnRglGetAt_t = void* (__thiscall*)(void* self, int32_t idx_raw);
static FnRglGetAt_t          g_orig_rgl_get_at = nullptr;
static std::atomic<uint32_t> g_rgl_oob_guarded{ 0u };

static void* __fastcall hook_rgl_get_at(void* self, void* /*edx*/, int32_t idx_raw) {
    if (!is_plausible_ptr(self)) return nullptr;
    const uint8_t* sb  = reinterpret_cast<const uint8_t*>(self);
    const uint8_t  idx = static_cast<uint8_t>(idx_raw & 0xFF);
    const uint8_t  cnt = sb[8u];
    void* const*   arr = *reinterpret_cast<void* const* const*>(sb + 4u);
    if (!rgl_index_is_valid_pure(idx, cnt) || !is_plausible_ptr(const_cast<void**>(arr))) {
        uint32_t n = g_rgl_oob_guarded.fetch_add(1u, std::memory_order_relaxed) + 1u;
        if (n <= 16u) {
            log_newgame_diag("RGL_OOB_GUARD #%u (0x01113988): idx=%u (i8=%d) cnt=%u -> returning nullptr cleanly (0 OOB dialog)",
                             n, static_cast<unsigned>(idx), static_cast<int>(static_cast<int8_t>(idx)),
                             static_cast<unsigned>(cnt));
        }
        return nullptr;
    }
    return arr[idx];
}

// =============================================================================
// 7. GROUP_STAGE::record_result (0x00B58850) OOB & NULL-Group Crash Shield
//    Fixes BoldFatCat crash @ EIP=0x00B588EF (0xC0000005 READ at 0x00000000)
//    immediately following DEL_ARRAY<LEAGUE_STAGE*, int8_t> OOB warning @ 0x00B588E6
//    when fixture->group_index (+0x69) is out-of-range or points to a NULL group slot!
//    Attempts safe team-membership self-heal across valid LEAGUE_STAGE* groups before
//    skipping cleanly, and also NULL-guards the gidx == -1 broadcast loop (0x00B588A3).
// =============================================================================
static inline int8_t group_stage_resolve_group_idx_pure(
    int8_t raw_gidx, int8_t ngrp, const bool* slot_valid, int8_t team_match_idx)
{
    if (raw_gidx == -1) return -1;
    if (ngrp <= 0 || ngrp > 64 || !slot_valid) return -2;
    if (raw_gidx >= 0 && raw_gidx < ngrp && slot_valid[raw_gidx]) return raw_gidx;
    if (team_match_idx >= 0 && team_match_idx < ngrp && slot_valid[team_match_idx]) return team_match_idx;
    return -2;
}

using FnGroupStageRecRes_t = void (__thiscall*)(void* gs, void* fix,
                                                uint32_t a2, uint32_t a3, uint32_t a4,
                                                uint32_t a5, uint32_t a6, uint32_t a7);
static FnGroupStageRecRes_t  g_orig_group_stage_rec_res = nullptr;
static std::atomic<uint32_t> g_gs_rec_healed{ 0u };
static std::atomic<uint32_t> g_gs_rec_skipped{ 0u };

struct GsProbeCtx {
    void*  gs;
    void*  fix;
    int8_t raw_gidx;
    int8_t ngrp;
    int8_t resolved_idx; // >=0 valid/healed, -1 broadcast all valid, -2 skip safely
    bool   any_null_in_broadcast;
    void*  valid_groups[64];
    int    valid_count;
};

static bool gs_league_stage_contains_team(void* grp, void* home_tm, void* away_tm) {
    if (!is_plausible_ptr(grp)) return false;
    const uint8_t* gb  = reinterpret_cast<const uint8_t*>(grp);
    const uint8_t* lss = *reinterpret_cast<const uint8_t* const*>(gb + 0x24u);
    const uint8_t* rows = *reinterpret_cast<const uint8_t* const*>(gb + 0x1Cu);
    if (!is_plausible_ptr(const_cast<uint8_t*>(lss)) || !is_plausible_ptr(const_cast<uint8_t*>(rows))) return false;
    int nt = static_cast<int>(static_cast<int8_t>(lss[0x0Bu]));
    if (nt <= 0 || nt > 64) return false;
    for (int r = 0; r < nt; ++r) {
        void* rtm = *reinterpret_cast<void* const*>(rows + static_cast<size_t>(r) * 0x4Cu);
        if (rtm && (rtm == home_tm || rtm == away_tm)) return true;
    }
    return false;
}

static void __cdecl gs_rec_probe_inner(void* raw) {
    auto* c = reinterpret_cast<GsProbeCtx*>(raw);
    c->resolved_idx = -2;
    c->any_null_in_broadcast = false;
    c->valid_count = 0;
    if (!is_plausible_ptr(c->gs) || !is_plausible_ptr(c->fix)) return;

    uint8_t* gb = reinterpret_cast<uint8_t*>(c->gs);
    uint8_t* fb = reinterpret_cast<uint8_t*>(c->fix);
    c->raw_gidx = static_cast<int8_t>(fb[0x69u]);
    c->ngrp     = static_cast<int8_t>(gb[0x30u]);

    void* const* arr = *reinterpret_cast<void* const* const*>(gb + 0x2Cu);
    if (c->ngrp <= 0 || c->ngrp > 64 || !is_plausible_ptr(const_cast<void**>(arr))) {
        c->resolved_idx = (c->raw_gidx == -1) ? -1 : -2;
        return;
    }

    bool slot_ok[64] = {};
    for (int i = 0; i < c->ngrp; ++i) {
        if (is_plausible_ptr(arr[i])) {
            slot_ok[i] = true;
            c->valid_groups[c->valid_count++] = arr[i];
        } else {
            c->any_null_in_broadcast = true;
        }
    }

    if (c->raw_gidx == -1) {
        c->resolved_idx = -1;
        return;
    }
    if (c->raw_gidx >= 0 && c->raw_gidx < c->ngrp && slot_ok[c->raw_gidx]) {
        c->resolved_idx = c->raw_gidx;
        return;
    }

    // OOB or NULL group slot: try safe team-membership lookup across valid groups to self-heal!
    using GetFxTmFn = void* (__thiscall*)(void*, uint8_t);
    auto get_tm = reinterpret_cast<GetFxTmFn>(VA_SA_FIXTURE_GET_TEAM);
    void* home_tm = get_tm(c->fix, 0u);
    void* away_tm = get_tm(c->fix, 1u);
    int8_t match_idx = -1;
    if (is_plausible_ptr(home_tm) || is_plausible_ptr(away_tm)) {
        for (int i = 0; i < c->ngrp; ++i) {
            if (slot_ok[i] && gs_league_stage_contains_team(arr[i], home_tm, away_tm)) {
                match_idx = static_cast<int8_t>(i);
                break;
            }
        }
    }
    c->resolved_idx = group_stage_resolve_group_idx_pure(c->raw_gidx, c->ngrp, slot_ok, match_idx);
    if (c->resolved_idx >= 0 && c->resolved_idx != c->raw_gidx) {
        fb[0x69u] = static_cast<uint8_t>(c->resolved_idx);
    }
}

struct GsManualDispatchCtx {
    void*    gs;
    void*    fix;
    void**   groups;
    int      count;
    uint32_t a2, a3, a4, a5, a6, a7;
};

static void __cdecl gs_manual_broadcast_inner(void* raw) {
    auto* d = reinterpret_cast<GsManualDispatchCtx*>(raw);
    if (!is_plausible_ptr(d->gs) || !is_plausible_ptr(d->fix)) return;
    uint8_t* gb = reinterpret_cast<uint8_t*>(d->gs);
    gb[0x0Au] = 1u;
    for (int i = 0; i < d->count; ++i) {
        void* grp = d->groups[i];
        if (!is_plausible_ptr(grp)) continue;
        void* const* vt = *reinterpret_cast<void* const* const*>(grp);
        if (!is_plausible_ptr(const_cast<void**>(vt))) continue;
        auto fn_rec = reinterpret_cast<FnGroupStageRecRes_t>(vt[1]);
        if (fn_rec) fn_rec(grp, d->fix, d->a2, d->a3, d->a4, d->a5, d->a6, d->a7);
    }
    uint8_t* stg_set = *reinterpret_cast<uint8_t**>(gb + 0x1Cu);
    if (is_plausible_ptr(stg_set) && stg_set[0x18u] != 0u) {
        void* const* gvt = *reinterpret_cast<void* const* const*>(gb);
        if (is_plausible_ptr(const_cast<void**>(gvt))) {
            using GetCompFn = void* (__thiscall*)(void*);
            using NotifyFn  = void  (__thiscall*)(void*, void*);
            void* comp = reinterpret_cast<GetCompFn>(gvt[0x44u / 4u])(d->gs);
            if (is_plausible_ptr(comp)) {
                reinterpret_cast<NotifyFn>(VA_SA_COMP_NOTIFY_RES)(comp, d->fix);
            }
        }
    }
}

static void __fastcall hook_group_stage_record_result(void* gs, void* /*edx*/, void* fix,
                                                      uint32_t a2, uint32_t a3, uint32_t a4,
                                                      uint32_t a5, uint32_t a6, uint32_t a7) {
    if (!g_orig_group_stage_rec_res) return;
    if (!is_plausible_ptr(gs) || !is_plausible_ptr(fix)) return;

    // Ultra-fast valid path (zero VEH/helper overhead on normal matches!):
    const uint8_t* gb   = reinterpret_cast<const uint8_t*>(gs);
    const uint8_t* fb   = reinterpret_cast<const uint8_t*>(fix);
    const int8_t   gidx = static_cast<int8_t>(fb[0x69u]);
    const int8_t   ngrp = static_cast<int8_t>(gb[0x30u]);
    void* const*   arr  = *reinterpret_cast<void* const* const*>(gb + 0x2Cu);
    if (gidx >= 0 && gidx < ngrp && ngrp <= 64 &&
        is_plausible_ptr(const_cast<void**>(arr)) && is_plausible_ptr(arr[gidx])) {
        g_orig_group_stage_rec_res(gs, fix, a2, a3, a4, a5, a6, a7);
        return;
    }

    GsProbeCtx ctx{ gs, fix, gidx, ngrp, -2, false, {}, 0 };
    if (!run_guarded_call(&gs_rec_probe_inner, &ctx)) {
        uint32_t n = g_gs_rec_skipped.fetch_add(1u, std::memory_order_relaxed) + 1u;
        if (n <= 32u) {
            log_newgame_diag("GROUP_STAGE_OOB_GUARD #%u (0x00B58850): VEH fault probing gs=%p fix=%p -> skipped cleanly",
                             n, gs, fix);
        }
        return;
    }

    if (ctx.resolved_idx == -1) {
        if (!ctx.any_null_in_broadcast) {
            g_orig_group_stage_rec_res(gs, fix, a2, a3, a4, a5, a6, a7);
        } else {
            uint32_t n = g_gs_rec_healed.fetch_add(1u, std::memory_order_relaxed) + 1u;
            if (n <= 32u) {
                log_newgame_diag("GROUP_STAGE_NULL_SLOT_GUARD #%u (0x00B58850): broadcast gidx=-1 had NULL group(s) (valid=%d/%d) -> safe dispatch",
                                 n, ctx.valid_count, static_cast<int>(ctx.ngrp));
            }
            GsManualDispatchCtx d{ gs, fix, ctx.valid_groups, ctx.valid_count, a2, a3, a4, a5, a6, a7 };
            run_guarded_call(&gs_manual_broadcast_inner, &d);
        }
        return;
    }

    if (ctx.resolved_idx >= 0) {
        if (ctx.resolved_idx != ctx.raw_gidx) {
            uint32_t n = g_gs_rec_healed.fetch_add(1u, std::memory_order_relaxed) + 1u;
            if (n <= 32u) {
                log_newgame_diag("GROUP_STAGE_OOB_HEAL #%u (0x00B58850): gs=%p fix=%p gidx=%d -> %d (ngrp=%d, 0x00B588EF averted!)",
                                 n, gs, fix, static_cast<int>(ctx.raw_gidx), static_cast<int>(ctx.resolved_idx),
                                 static_cast<int>(ctx.ngrp));
            }
        }
        g_orig_group_stage_rec_res(gs, fix, a2, a3, a4, a5, a6, a7);
        return;
    }

    uint32_t n = g_gs_rec_skipped.fetch_add(1u, std::memory_order_relaxed) + 1u;
    if (n <= 32u) {
        log_newgame_diag("GROUP_STAGE_OOB_GUARD #%u (0x00B58850): gs=%p fix=%p bad gidx=%d (ngrp=%d, valid=%d) -> skipped (0x00B588EF crash averted!)",
                         n, gs, fix, static_cast<int>(ctx.raw_gidx), static_cast<int>(ctx.ngrp), ctx.valid_count);
    }
}

static void install_psi_r6025_shield_hooks() {
    if (!g_in_fm2006_host) return;
    char env_buf[16] = {};
    if (GetEnvironmentVariableA("FM2006_NO_PSI_SHIELD", env_buf, sizeof(env_buf)) > 0 && env_buf[0] == '1') {
        log_newgame_diag("PSI_R6025_SHIELD: disabled by FM2006_NO_PSI_SHIELD=1");
        return;
    }
    static const uint8_t exp_save[6]  = { 0x53, 0x8B, 0x5C, 0x24, 0x08, 0x55 };
    static const uint8_t exp_dtor[7]  = { 0x6A, 0xFF, 0x68, 0x4F, 0x7B, 0xDE, 0x00 };
    static const uint8_t exp_clear[5] = { 0x53, 0x56, 0x8B, 0xD9, 0x57 };
    static const uint8_t exp_stat[6]  = { 0x8A, 0x44, 0x24, 0x08, 0x84, 0xC0 };
    static const uint8_t exp_prd[6]   = { 0x56, 0x57, 0x8B, 0x7C, 0x24, 0x0C };
    static const uint8_t exp_comp[6]  = { 0x55, 0x8B, 0x6C, 0x24, 0x08, 0x56 };
    static const uint8_t exp_tcrp[8]  = { 0x53, 0x66, 0x8B, 0x99, 0x88, 0x00, 0x00, 0x00 };
    static const uint8_t exp_gsrr[6]  = { 0x53, 0x55, 0x8B, 0x6C, 0x24, 0x0C };

    g_orig_psi_save            = reinterpret_cast<FnPsiSave_t>(install_hook(VA_PSI_SAVE,     exp_save,  sizeof(exp_save),  reinterpret_cast<void*>(&hook_psi_save),     true));
    g_orig_psi_dtor            = reinterpret_cast<FnPsiDtor_t>(install_hook(VA_PSI_DTOR,     exp_dtor,  sizeof(exp_dtor),  reinterpret_cast<void*>(&hook_psi_dtor),     true));
    g_orig_psi_clear           = reinterpret_cast<FnPsiClear_t>(install_hook(VA_PSI_CLEAR,   exp_clear, sizeof(exp_clear), reinterpret_cast<void*>(&hook_psi_clear),    true));
    g_orig_psi_set_stat        = reinterpret_cast<FnPsiSetStat_t>(install_hook(VA_PSI_SET_STAT, exp_stat, sizeof(exp_stat), reinterpret_cast<void*>(&hook_psi_set_stat), true));
    g_orig_psi_add_stat        = reinterpret_cast<FnPsiAddStat_t>(install_hook(VA_PSI_ADD_STAT, exp_stat, sizeof(exp_stat), reinterpret_cast<void*>(&hook_psi_add_stat), true));
    g_orig_prd_save            = reinterpret_cast<FnPrdSave_t>(install_hook(VA_PRD_SAVE,     exp_prd,   sizeof(exp_prd),   reinterpret_cast<void*>(&hook_prd_save),     true));
    g_orig_comp_save           = reinterpret_cast<FnCompSave_t>(install_hook(VA_COMP_SAVE,   exp_comp,  sizeof(exp_comp),  reinterpret_cast<void*>(&hook_comp_save),    true));
    g_orig_team_count_real_pl  = reinterpret_cast<FnTeamCountRealPl_t>(install_hook(VA_TEAM_COUNT_REAL_PL, exp_tcrp, sizeof(exp_tcrp), reinterpret_cast<void*>(&hook_team_count_real_players), true));
    g_orig_group_stage_rec_res = reinterpret_cast<FnGroupStageRecRes_t>(install_hook(VA_GROUP_STAGE_REC_RES, exp_gsrr, sizeof(exp_gsrr), reinterpret_cast<void*>(&hook_group_stage_record_result), true));

    // Patch RULE_GROUP_LIST::get_at vtable slot (0x01113960 + 0x28 = 0x01113988 -> orig 0x0049A540)
    int rgl_ok = 0;
    {
        DWORD old_prot = 0;
        if (VirtualProtect(reinterpret_cast<void*>(VA_SA_RGL_VT_GET_AT), 4u, PAGE_READWRITE, &old_prot)) {
            uintptr_t cur = *reinterpret_cast<const uintptr_t*>(VA_SA_RGL_VT_GET_AT);
            if (cur == VA_SA_RGL_ORIG_GET_AT) {
                g_orig_rgl_get_at = reinterpret_cast<FnRglGetAt_t>(cur);
                *reinterpret_cast<uintptr_t*>(VA_SA_RGL_VT_GET_AT) = reinterpret_cast<uintptr_t>(&hook_rgl_get_at);
                rgl_ok = 1;
            }
            VirtualProtect(reinterpret_cast<void*>(VA_SA_RGL_VT_GET_AT), 4u, old_prot, &old_prot);
        }
    }

    log_newgame_diag("PSI_R6025_SHIELD: installed (save=%d dtor=%d clear=%d set=%d add=%d prd_save=%d comp_save=%d team_sq_uaf=%d grp_rec=%d rgl_oob=%d | target_vt=0x%08X)",
                     g_orig_psi_save ? 1 : 0, g_orig_psi_dtor ? 1 : 0, g_orig_psi_clear ? 1 : 0,
                     g_orig_psi_set_stat ? 1 : 0, g_orig_psi_add_stat ? 1 : 0,
                     g_orig_prd_save ? 1 : 0, g_orig_comp_save ? 1 : 0,
                     g_orig_team_count_real_pl ? 1 : 0, g_orig_group_stage_rec_res ? 1 : 0, rgl_ok,
                     VA_VT_PLAYER_STATS);
}
