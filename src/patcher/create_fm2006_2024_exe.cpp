// create_fm2006_2024_exe.cpp - Clean-room CC0 1.0 FM 2006 (6.0.2f72973) Local Binary Patcher
// Creates fm2006_2024.exe (Large-Address-Aware + 2024/25 static hooks + fm2006_speedup.dll IAT)
// directly from the player's own legitimate fm.exe without modifying or overwriting fm.exe.
//
// License: CC0 1.0 Universal (Public Domain). Zero external runtime DLL dependencies.
// Build:   python build_patcher.py

#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <shellapi.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#include "fm2006_2024_patch_table.h"

namespace {

// -----------------------------------------------------------------------------
// Standard IEEE 802.3 CRC32 (tableless-init cached 256-entry LUT)
// -----------------------------------------------------------------------------
static uint32_t g_crc_tbl[256];
static bool     g_crc_init = false;

static void init_crc32() {
    if (g_crc_init) return;
    for (uint32_t i = 0; i < 256u; ++i) {
        uint32_t c = i;
        for (int b = 0; b < 8; ++b) {
            c = (c & 1u) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
        }
        g_crc_tbl[i] = c;
    }
    g_crc_init = true;
}

static uint32_t calc_crc32(const uint8_t* data, size_t len) {
    init_crc32();
    uint32_t c = 0xFFFFFFFFu;
    for (size_t i = 0; i < len; ++i) {
        c = g_crc_tbl[(c ^ data[i]) & 0xFFu] ^ (c >> 8);
    }
    return c ^ 0xFFFFFFFFu;
}

// -----------------------------------------------------------------------------
// Pure Public-Domain SHA-256 (FIPS 180-4, zero external crypto dependencies)
// -----------------------------------------------------------------------------
struct Sha256Ctx {
    uint32_t state[8];
    uint64_t bitlen;
    uint8_t  buf[64];
    uint32_t buflen;
};

static inline uint32_t rotr32(uint32_t x, uint32_t n) { return (x >> n) | (x << (32u - n)); }

static void sha256_transform(Sha256Ctx* ctx, const uint8_t block[64]) {
    static const uint32_t k[64] = {
        0x428a2f98u,0x71374491u,0xb5c0fbcfu,0xe9b5dba5u,0x3956c25bu,0x59f111f1u,0x923f82a4u,0xab1c5ed5u,
        0xd807aa98u,0x12835b01u,0x243185beu,0x550c7dc3u,0x72be5d74u,0x80deb1feu,0x9bdc06a7u,0xc19bf174u,
        0xe49b69c1u,0xefbe4786u,0x0fc19dc6u,0x240ca1ccu,0x2de92c6fu,0x4a7484aau,0x5cb0a9dcu,0x76f988dau,
        0x983e5152u,0xa831c66du,0xb00327c8u,0xbf597fc7u,0xc6e00bf3u,0xd5a79147u,0x06ca6351u,0x14292967u,
        0x27b70a85u,0x2e1b2138u,0x4d2c6dfcu,0x53380d13u,0x650a7354u,0x766a0abbu,0x81c2c92eu,0x92722c85u,
        0xa2bfe8a1u,0xa81a664bu,0xc24b8b70u,0xc76c51a3u,0xd192e819u,0xd6990624u,0xf40e3585u,0x106aa070u,
        0x19a4c116u,0x1e376c08u,0x2748774cu,0x34b0bcb5u,0x391c0cb3u,0x4ed8aa4au,0x5b9cca4fu,0x682e6ff3u,
        0x748f82eeu,0x78a5636fu,0x84c87814u,0x8cc70208u,0x90befffau,0xa4506cebu,0xbef9a3f7u,0xc67178f2u
    };
    uint32_t w[64];
    for (int i = 0; i < 16; ++i) {
        w[i] = (static_cast<uint32_t>(block[i * 4 + 0]) << 24) |
               (static_cast<uint32_t>(block[i * 4 + 1]) << 16) |
               (static_cast<uint32_t>(block[i * 4 + 2]) << 8)  |
               (static_cast<uint32_t>(block[i * 4 + 3]));
    }
    for (int i = 16; i < 64; ++i) {
        uint32_t s0 = rotr32(w[i - 15], 7) ^ rotr32(w[i - 15], 18) ^ (w[i - 15] >> 3);
        uint32_t s1 = rotr32(w[i - 2], 17) ^ rotr32(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    uint32_t a = ctx->state[0], b = ctx->state[1], c = ctx->state[2], d = ctx->state[3];
    uint32_t e = ctx->state[4], f = ctx->state[5], g = ctx->state[6], h = ctx->state[7];
    for (int i = 0; i < 64; ++i) {
        uint32_t S1    = rotr32(e, 6) ^ rotr32(e, 11) ^ rotr32(e, 25);
        uint32_t ch    = (e & f) ^ ((~e) & g);
        uint32_t temp1 = h + S1 + ch + k[i] + w[i];
        uint32_t S0    = rotr32(a, 2) ^ rotr32(a, 13) ^ rotr32(a, 22);
        uint32_t maj   = (a & b) ^ (a & c) ^ (b & c);
        uint32_t temp2 = S0 + maj;
        h = g; g = f; f = e; e = d + temp1;
        d = c; c = b; b = a; a = temp1 + temp2;
    }
    ctx->state[0] += a; ctx->state[1] += b; ctx->state[2] += c; ctx->state[3] += d;
    ctx->state[4] += e; ctx->state[5] += f; ctx->state[6] += g; ctx->state[7] += h;
}

static void sha256_hex(const uint8_t* data, size_t len, char out_hex[65]) {
    Sha256Ctx ctx{};
    ctx.state[0] = 0x6a09e667u; ctx.state[1] = 0xbb67ae85u;
    ctx.state[2] = 0x3c6ef372u; ctx.state[3] = 0xa54ff53au;
    ctx.state[4] = 0x510e527fu; ctx.state[5] = 0x9b05688cu;
    ctx.state[6] = 0x1f83d9abu; ctx.state[7] = 0x5be0cd19u;

    size_t pos = 0;
    while (len - pos >= 64u) {
        sha256_transform(&ctx, data + pos);
        ctx.bitlen += 512u;
        pos += 64u;
    }
    ctx.buflen = static_cast<uint32_t>(len - pos);
    if (ctx.buflen > 0u) memcpy(ctx.buf, data + pos, ctx.buflen);
    ctx.bitlen += static_cast<uint64_t>(ctx.buflen) * 8u;

    uint32_t i = ctx.buflen;
    ctx.buf[i++] = 0x80u;
    if (i > 56u) {
        while (i < 64u) ctx.buf[i++] = 0u;
        sha256_transform(&ctx, ctx.buf);
        i = 0u;
    }
    while (i < 56u) ctx.buf[i++] = 0u;
    for (int j = 0; j < 8; ++j) {
        ctx.buf[63 - j] = static_cast<uint8_t>((ctx.bitlen >> (j * 8)) & 0xFFu);
    }
    sha256_transform(&ctx, ctx.buf);

    static const char kHex[] = "0123456789ABCDEF";
    for (int s = 0; s < 8; ++s) {
        uint32_t v = ctx.state[s];
        for (int b = 0; b < 8; ++b) {
            out_hex[s * 8 + b] = kHex[(v >> ((7 - b) * 4)) & 0xFu];
        }
    }
    out_hex[64] = '\0';
}

// -----------------------------------------------------------------------------
// Win32 file helpers (Unicode paths, atomic write)
// -----------------------------------------------------------------------------
static uint8_t* read_entire_file(const wchar_t* path, uint32_t* out_size, DWORD* out_err) {
    if (out_size) *out_size = 0;
    if (out_err)  *out_err  = 0;
    HANDLE h = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                           nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        if (out_err) *out_err = GetLastError();
        return nullptr;
    }
    LARGE_INTEGER li{};
    if (!GetFileSizeEx(h, &li) || li.QuadPart <= 0 || li.QuadPart > 64LL * 1024LL * 1024LL) {
        if (out_err) *out_err = ERROR_INVALID_DATA;
        CloseHandle(h);
        return nullptr;
    }
    uint32_t sz = static_cast<uint32_t>(li.QuadPart);
    uint8_t* buf = reinterpret_cast<uint8_t*>(VirtualAlloc(nullptr, sz, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    if (!buf) {
        if (out_err) *out_err = ERROR_OUTOFMEMORY;
        CloseHandle(h);
        return nullptr;
    }
    uint32_t done = 0;
    while (done < sz) {
        DWORD got = 0;
        if (!ReadFile(h, buf + done, sz - done, &got, nullptr) || got == 0) {
            if (out_err) *out_err = GetLastError();
            VirtualFree(buf, 0, MEM_RELEASE);
            CloseHandle(h);
            return nullptr;
        }
        done += got;
    }
    CloseHandle(h);
    if (out_size) *out_size = sz;
    return buf;
}

static bool write_file_atomic(const wchar_t* dst_path, const uint8_t* buf, uint32_t sz, DWORD* out_err) {
    if (out_err) *out_err = 0;
    wchar_t tmp_path[MAX_PATH * 2] = {};
    _snwprintf(tmp_path, MAX_PATH * 2 - 1, L"%ls.tmp", dst_path);

    HANDLE h = CreateFileW(tmp_path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        if (out_err) *out_err = GetLastError();
        return false;
    }
    uint32_t done = 0;
    while (done < sz) {
        DWORD put = 0;
        if (!WriteFile(h, buf + done, sz - done, &put, nullptr) || put == 0) {
            if (out_err) *out_err = GetLastError();
            CloseHandle(h);
            DeleteFileW(tmp_path);
            return false;
        }
        done += put;
    }
    FlushFileBuffers(h);
    CloseHandle(h);

    if (!MoveFileExW(tmp_path, dst_path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        if (out_err) *out_err = GetLastError();
        DeleteFileW(tmp_path);
        return false;
    }
    return true;
}

static void get_exe_dir(wchar_t out_dir[MAX_PATH]) {
    out_dir[0] = L'\0';
    DWORD n = GetModuleFileNameW(nullptr, out_dir, MAX_PATH - 1);
    out_dir[n] = L'\0';
    wchar_t* slash = wcsrchr(out_dir, L'\\');
    if (slash) *(slash + 1) = L'\0';
    else out_dir[0] = L'\0';
}

static bool file_exists_w(const wchar_t* path) {
    DWORD a = GetFileAttributesW(path);
    return (a != INVALID_FILE_ATTRIBUTES) && ((a & FILE_ATTRIBUTE_DIRECTORY) == 0);
}

static void show_msg(bool silent, UINT flags, const wchar_t* title, const wchar_t* body) {
    if (!silent) {
        MessageBoxW(nullptr, body, title, flags);
    }
}

static bool ask_launch(bool silent, const wchar_t* title, const wchar_t* body, const wchar_t* exe_path, const wchar_t* work_dir) {
    if (silent) return false;
    int res = MessageBoxW(nullptr, body, title, MB_ICONINFORMATION | MB_YESNO | MB_DEFBUTTON1);
    if (res == IDYES) {
        ShellExecuteW(nullptr, L"open", exe_path, nullptr, work_dir, SW_SHOWNORMAL);
        return true;
    }
    return false;
}

} // namespace

int wmain(int argc, wchar_t** argv) {
    bool silent     = false;
    bool verify_only = false;
    bool force      = false;
    const wchar_t* custom_in  = nullptr;
    const wchar_t* custom_out = nullptr;

    for (int i = 1; i < argc; ++i) {
        if (_wcsicmp(argv[i], L"--silent") == 0 || _wcsicmp(argv[i], L"--no-gui") == 0 || _wcsicmp(argv[i], L"-s") == 0) {
            silent = true;
        } else if (_wcsicmp(argv[i], L"--check") == 0 || _wcsicmp(argv[i], L"--verify") == 0) {
            verify_only = true;
            silent = true;
        } else if (_wcsicmp(argv[i], L"--force") == 0 || _wcsicmp(argv[i], L"-f") == 0) {
            force = true;
        } else if (argv[i][0] != L'-') {
            if (!custom_in) custom_in = argv[i];
            else if (!custom_out) custom_out = argv[i];
        }
    }

    wchar_t base_dir[MAX_PATH] = {};
    get_exe_dir(base_dir);

    wchar_t in_path[MAX_PATH * 2]  = {};
    wchar_t out_path[MAX_PATH * 2] = {};
    wchar_t dll_path[MAX_PATH * 2] = {};

    if (custom_in) {
        wcsncpy(in_path, custom_in, MAX_PATH * 2 - 1);
    } else {
        _snwprintf(in_path, MAX_PATH * 2 - 1, L"%lsfm.exe", base_dir);
    }
    if (custom_out) {
        wcsncpy(out_path, custom_out, MAX_PATH * 2 - 1);
    } else {
        _snwprintf(out_path, MAX_PATH * 2 - 1, L"%lsfm2006_2024.exe", base_dir);
    }
    _snwprintf(dll_path, MAX_PATH * 2 - 1, L"%lsfm2006_speedup.dll", base_dir);

    printf("=================================================================\n");
    printf(" FM 2006 (2024/25) - Clean-Room CC0 Executable Patcher\n");
    printf(" Creates fm2006_2024.exe from your own fm.exe (6.0.2f72973)\n");
    printf(" Original fm.exe is NEVER modified.\n");
    printf("=================================================================\n");

    // 1. Check if fm2006_2024.exe already exists and is already bit-exact
    if (!force && file_exists_w(out_path)) {
        uint32_t ex_sz = 0;
        DWORD ex_err = 0;
        uint8_t* ex_buf = read_entire_file(out_path, &ex_sz, &ex_err);
        if (ex_buf) {
            char ex_sha[65] = {};
            if (ex_sz == kExpectedFmExeSize) {
                sha256_hex(ex_buf, ex_sz, ex_sha);
            }
            VirtualFree(ex_buf, 0, MEM_RELEASE);
            if (ex_sz == kExpectedFmExeSize && strcmp(ex_sha, kExpectedOutSha256) == 0) {
                printf("[OK] fm2006_2024.exe already exists and matches verified SHA-256:\n     %s\n", ex_sha);
                const bool has_dll = custom_in ? true : file_exists_w(dll_path);
                if (!has_dll) {
                    printf("[WARN] fm2006_speedup.dll not found next to fm2006_2024.exe. Extract Part 1 first!\n");
                }
                if (!verify_only) {
                    wchar_t msg[1024] = {};
                    _snwprintf(msg, 1023,
                        L"fm2006_2024.exe is already installed and verified (SHA-256 OK)!\n"
                        L"fm2006_2024.exe уже создан и проверен (SHA-256 OK)!\n\n"
                        L"%ls"
                        L"Launch fm2006_2024.exe now? / Запустить fm2006_2024.exe сейчас?",
                        has_dll ? L"" : L"[!] Warning: fm2006_speedup.dll was not found in this folder.\n    Extract Part 1 into your FM 2006 folder first.\n\n");
                    ask_launch(silent, L"FM 2006 (2024/25) Patcher", msg, out_path, base_dir);
                }
                return 0;
            }
        }
    }

    if (verify_only) {
        printf("[INFO] fm2006_2024.exe is missing or not matching verified SHA-256.\n");
        return 1;
    }

    // 2. Read player's own fm.exe
    uint32_t in_sz = 0;
    DWORD in_err = 0;
    uint8_t* buf = read_entire_file(in_path, &in_sz, &in_err);
    if (!buf) {
        printf("[ERROR] Could not open fm.exe (Win32 error %lu).\n", static_cast<unsigned long>(in_err));
        printf("        Place create_fm2006_2024_exe.exe in your FM 2006 (6.0.2f72973) folder next to fm.exe.\n");
        show_msg(silent, MB_ICONERROR | MB_OK, L"FM 2006 (2024/25) Patcher - Error",
            L"Could not find fm.exe in this folder!\n"
            L"Не удалось найти fm.exe в этой папке!\n\n"
            L"Extract Part 1 + Part 2 + Part 3 into your FM 2006 (6.0.2f72973) game folder (next to fm.exe), then run create_fm2006_2024_exe.exe again.\n\n"
            L"Распакуйте Part 1 + Part 2 + Part 3 в папку с установленной FM 2006 (6.0.2f72973) рядом с fm.exe и запустите create_fm2006_2024_exe.exe снова.");
        return 2;
    }

    if (in_sz != kExpectedFmExeSize) {
        printf("[ERROR] Unexpected fm.exe size: %u bytes (expected %u bytes for FM 2006 6.0.2f72973).\n",
               in_sz, kExpectedFmExeSize);
        VirtualFree(buf, 0, MEM_RELEASE);
        wchar_t msg[1024] = {};
        _snwprintf(msg, 1023,
            L"Unsupported fm.exe size: %u bytes.\nExpected Football Manager 2006 patch 6.0.2f72973 (%u bytes).\n\n"
            L"Неподходящий размер fm.exe (%u Б). Требуется FM 2006 версии 6.0.2f72973 (%u Б).\n"
            L"Your original fm.exe was NOT modified.",
            in_sz, kExpectedFmExeSize, in_sz, kExpectedFmExeSize);
        show_msg(silent, MB_ICONERROR | MB_OK, L"FM 2006 (2024/25) Patcher - Version Mismatch", msg);
        return 3;
    }

    char in_sha[65] = {};
    sha256_hex(buf, in_sz, in_sha);
    const bool is_exact_ref = (strcmp(in_sha, kExpectedOrigSha256) == 0);
    printf("[INFO] Input fm.exe: %u bytes | SHA-256: %s (%s)\n",
           in_sz, in_sha, is_exact_ref ? "exact reference 6.0.2f72973" : "checking 6.0.2f72973 site CRCs");

    // 3. Verify and apply all clean-room in-memory self-copy directives (relocated PE imports / vtables / stubs)
    uint8_t* orig_snap = reinterpret_cast<uint8_t*>(VirtualAlloc(nullptr, in_sz, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    if (!orig_snap) {
        VirtualFree(buf, 0, MEM_RELEASE);
        return 4;
    }
    memcpy(orig_snap, buf, in_sz);

    for (uint32_t i = 0; i < kCopyOpCount; ++i) {
        const Fm2006CopyOp& op = kCopyOps[i];
        if (static_cast<uint64_t>(op.src_off) + op.len > in_sz ||
            static_cast<uint64_t>(op.dst_off) + op.len > in_sz) {
            VirtualFree(orig_snap, 0, MEM_RELEASE);
            VirtualFree(buf, 0, MEM_RELEASE);
            return 5;
        }
        const uint32_t scrc = calc_crc32(orig_snap + op.src_off, op.len);
        const uint32_t dcrc = calc_crc32(buf + op.dst_off, op.len);
        if (scrc != op.src_crc32 || dcrc != op.dst_orig_crc32) {
            printf("[ERROR] Binary layout mismatch at copy op #%u (src=0x%08X dst=0x%08X len=%u).\n",
                   i, op.src_off, op.dst_off, static_cast<unsigned>(op.len));
            VirtualFree(orig_snap, 0, MEM_RELEASE);
            VirtualFree(buf, 0, MEM_RELEASE);
            show_msg(silent, MB_ICONERROR | MB_OK, L"FM 2006 (2024/25) Patcher - Unsupported Binary",
                L"fm.exe does not match FM 2006 6.0.2f72973 layout (or is already patched/packed).\n"
                L"fm.exe не соответствует структуре FM 2006 6.0.2f72973.\n\n"
                L"Original fm.exe was NOT modified.");
            return 4;
        }
        memcpy(buf + op.dst_off, orig_snap + op.src_off, op.len);
    }
    VirtualFree(orig_snap, 0, MEM_RELEASE);

    // 4. Verify CRC32 of ALL patch sites before applying a single byte
    for (uint32_t i = 0; i < kPatchChunkCount; ++i) {
        const Fm2006PatchChunk& c = kPatchChunks[i];
        if (static_cast<uint64_t>(c.offset) + c.len > in_sz ||
            static_cast<uint64_t>(c.data_off) + c.len > kPatchPayloadBytes) {
            printf("[ERROR] Internal patch table bounds error at #%u.\n", i);
            VirtualFree(buf, 0, MEM_RELEASE);
            return 5;
        }
        uint32_t got_crc = calc_crc32(buf + c.offset, c.len);
        if (got_crc != c.orig_crc32) {
            printf("[ERROR] Site mismatch at patch #%u (offset 0x%08X, len=%u): got CRC 0x%08X, expected 0x%08X.\n",
                   i, c.offset, static_cast<unsigned>(c.len), got_crc, c.orig_crc32);
            printf("        Make sure fm.exe is an unmodified FM 2006 6.0.2f72973 executable.\n");
            VirtualFree(buf, 0, MEM_RELEASE);
            wchar_t msg[1024] = {};
            _snwprintf(msg, 1023,
                L"fm.exe failed binary verification at patch #%u (file offset 0x%08X).\n"
                L"Make sure fm.exe is a clean Football Manager 2006 6.0.2f72973 executable.\n\n"
                L"fm.exe не прошёл проверку (несовпадение на патче #%u). Убедитесь, что это чистый FM 2006 6.0.2f72973.\n"
                L"Original fm.exe was NOT modified.",
                i, c.offset, i);
            show_msg(silent, MB_ICONERROR | MB_OK, L"FM 2006 (2024/25) Patcher - Verification Failed", msg);
            return 6;
        }
    }

    // 5. Apply all CC0 patch chunks
    for (uint32_t i = 0; i < kPatchChunkCount; ++i) {
        const Fm2006PatchChunk& c = kPatchChunks[i];
        memcpy(buf + c.offset, kPatchPayload + c.data_off, c.len);
    }

    // 6. Verify output SHA-256
    char out_sha[65] = {};
    sha256_hex(buf, in_sz, out_sha);
    const bool exact_out_match = (strcmp(out_sha, kExpectedOutSha256) == 0);
    if (is_exact_ref && !exact_out_match) {
        printf("[ERROR] Internal SHA-256 self-check failed: got %s, expected %s!\n", out_sha, kExpectedOutSha256);
        VirtualFree(buf, 0, MEM_RELEASE);
        return 7;
    }

    // 7. Write fm2006_2024.exe atomically (original fm.exe is NEVER modified)
    DWORD wr_err = 0;
    bool wr_ok = write_file_atomic(out_path, buf, in_sz, &wr_err);
    VirtualFree(buf, 0, MEM_RELEASE);
    if (!wr_ok) {
        printf("[ERROR] Failed to write fm2006_2024.exe (Win32 error %lu).\n", static_cast<unsigned long>(wr_err));
        printf("        Close FM 2006 if running, or check write permissions on the game folder.\n");
        wchar_t msg[1024] = {};
        _snwprintf(msg, 1023,
            L"Could not write fm2006_2024.exe (Win32 error %lu).\n"
            L"Close Football Manager 2006 if it is running, or run as Administrator if the game is in Program Files.\n\n"
            L"Не удалось записать fm2006_2024.exe (ошибка %lu). Закройте игру или запустите от имени администратора.",
            static_cast<unsigned long>(wr_err), static_cast<unsigned long>(wr_err));
        show_msg(silent, MB_ICONERROR | MB_OK, L"FM 2006 (2024/25) Patcher - Write Error", msg);
        return 8;
    }

    printf("[OK] Created fm2006_2024.exe (%u bytes, %u patch sites verified)\n", in_sz, kPatchChunkCount);
    printf("[OK] Output SHA-256: %s (%s)\n", out_sha, exact_out_match ? "EXACT VERIFIED MATCH" : "6.0.2f72973 variant patched cleanly");
    const bool has_dll = custom_in ? true : file_exists_w(dll_path);
    if (!has_dll) {
        printf("[WARN] fm2006_speedup.dll was not found in this folder. Make sure you extracted Part 1!\n");
    }
    printf("[OK] Original fm.exe was NOT modified. Always start the mod via fm2006_2024.exe!\n");

    wchar_t ok_msg[1280] = {};
    _snwprintf(ok_msg, 1279,
        L"fm2006_2024.exe created and verified successfully!\n"
        L"fm2006_2024.exe успешно создан и проверен!\n\n"
        L"Patch sites verified: %u / %u\n"
        L"Large Address Aware (4 GB RAM): Enabled\n"
        L"fm2006_speedup.dll loader: Enabled\n"
        L"Original fm.exe: Untouched (not modified)\n\n"
        L"%ls"
        L"Always launch the mod using fm2006_2024.exe.\n"
        L"Launch fm2006_2024.exe now? / Запустить fm2006_2024.exe сейчас?",
        kPatchChunkCount, kPatchChunkCount,
        has_dll ? L"" : L"[!] Warning: fm2006_speedup.dll was not found in this folder.\n    Extract Part 1 before launching!\n\n");
    ask_launch(silent, L"FM 2006 (2024/25) Patcher - Ready", ok_msg, out_path, base_dir);
    return 0;
}
