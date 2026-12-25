// =============================================================================
// Module 39: Startup Base Binary SHA-256 Integrity Checker (v0.4.0-beta)
// =============================================================================
// Verifies the host fm2006_2024.exe / fm.exe PE binary against the exact
// supported Football Manager 2006 v6.0.2f72973 fingerprints at DLL startup.
// Immediately catches unsupported builds (e.g. v6.0.3, cracked/packed exes,
// incompatible language-patched exes) with a clear human-readable dialog
// instead of mysterious mid-game crashes or false bug reports!
//   * Pure built-in SHA-256 (0 external deps, 100% unit-testable).
//   * Accepts both the official v6.0.2f72973 mod binary (fm2006_2024.exe) and
//     clean retail v6.0.2f72973 fm.exe (verified via PE header + 6.0.2 code
//     anchors + SHA-256 whitelist + optional user override in [Security]).
//   * Controlled by [Security] verify_exe=1 (kill-switch: FM2006_NO_VERIFY_EXE=1).
// =============================================================================
#pragma once

#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>

struct ExeSecurityConfig {
    bool enabled;
    bool show_warning_dialog;
    bool allow_602_code_anchor_fallback;
    char extra_allowed_sha256[68];
};

static ExeSecurityConfig g_sec_cfg = { true, true, true, "" };
static bool g_sec_verified_ok = false;
static char g_sec_computed_sha256[65] = {};

// Known verified SHA-256 digests of supported FM 2006 v6.0.2f72973 executables:
//   [0] fm2006_2024.exe (official FM 2006 2024/25 Modern Edition 6.0.2f72973 binary)
static const char* const kKnownGoodExeSha256[] = {
    "B0D1597EC0D77726EBDFC3F6621C8FA16578955490F73EF65682BC2C5D67E5A9",
};

// =============================================================================
// 1. Self-Contained FIPS 180-4 SHA-256 (Pure, Zero Dependencies, Unit-Tested)
// =============================================================================
struct Sha256Ctx {
    uint32_t state[8];
    uint64_t bitlen;
    uint8_t  data[64];
    size_t   datalen;
};

static inline uint32_t sha256_rotr(uint32_t x, uint32_t n) {
    return (x >> n) | (x << (32u - n));
}

static void sha256_transform(Sha256Ctx* ctx, const uint8_t block[64]) {
    static const uint32_t k[64] = {
        0x428a2f98u,0x71374491u,0xb5c0fbcfu,0xe9b5dba5u,0x3956c25bu,0x59f111f1u,0x923f82a4u,0xab1c5ed5u,
        0xd807aa98u,0x12835b01u,0x243185beu,0x550c7dc3u,0x72be5d74u,0x80deb1feu,0x9bdc06a7u,0xc19bf174u,
        0xe49b69c1u,0xefbe4786u,0x0fc19dc6u,0x240ca1ccu,0x2de92c6fu,0x4a7484aau,0x5cb0a9dcu,0x76f988dau,
        0x983e5152u,0xa831c66du,0xb00327c8u,0xbf597fc7u,0xc6e00bf3u,0xd5a79147u,0x06ca6351u,0x14292967u,
        0x27b70a85u,0x2e1b2138u,0x4d2c6dfcu,0x53380d13u,0x650a7354u,0x766a0abbu,0x81c2c92eu,0x92722c85u,
        0xa2bfe8a1u,0xa81a664bu,0xc24b8b70u,0xc76c51a3u,0xd192e819u,0xd6990624u,0xf40e3585u,0x106aa070u,
        0x19a4c116u,0x1e376c08u,0x2748774cu,0x34b0bcb5u,0x391c0cb3u,0x4ed8aa4au,0x5b9cca4fu,0x682e6ff3u,
        0x748f82eeu,0x78a5636fu,0x84c87814u,0x8cc70208u,0x90befffaU,0xa4506cebu,0xbef9a3f7u,0xc67178f2u
    };
    uint32_t m[64];
    for (int i = 0; i < 16; ++i) {
        m[i] = (static_cast<uint32_t>(block[i*4])     << 24) |
               (static_cast<uint32_t>(block[i*4 + 1]) << 16) |
               (static_cast<uint32_t>(block[i*4 + 2]) << 8)  |
               (static_cast<uint32_t>(block[i*4 + 3]));
    }
    for (int i = 16; i < 64; ++i) {
        uint32_t s0 = sha256_rotr(m[i-15], 7) ^ sha256_rotr(m[i-15], 18) ^ (m[i-15] >> 3);
        uint32_t s1 = sha256_rotr(m[i-2], 17) ^ sha256_rotr(m[i-2], 19)  ^ (m[i-2] >> 10);
        m[i] = m[i-16] + s0 + m[i-7] + s1;
    }
    uint32_t a = ctx->state[0], b = ctx->state[1], c = ctx->state[2], d = ctx->state[3];
    uint32_t e = ctx->state[4], f = ctx->state[5], g = ctx->state[6], h = ctx->state[7];
    for (int i = 0; i < 64; ++i) {
        uint32_t S1 = sha256_rotr(e, 6) ^ sha256_rotr(e, 11) ^ sha256_rotr(e, 25);
        uint32_t ch = (e & f) ^ ((~e) & g);
        uint32_t t1 = h + S1 + ch + k[i] + m[i];
        uint32_t S0 = sha256_rotr(a, 2) ^ sha256_rotr(a, 13) ^ sha256_rotr(a, 22);
        uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
        uint32_t t2 = S0 + maj;
        h = g; g = f; f = e; e = d + t1;
        d = c; c = b; b = a; a = t1 + t2;
    }
    ctx->state[0] += a; ctx->state[1] += b; ctx->state[2] += c; ctx->state[3] += d;
    ctx->state[4] += e; ctx->state[5] += f; ctx->state[6] += g; ctx->state[7] += h;
}

static void sha256_init(Sha256Ctx* ctx) {
    ctx->datalen = 0;
    ctx->bitlen  = 0;
    ctx->state[0] = 0x6a09e667u; ctx->state[1] = 0xbb67ae85u;
    ctx->state[2] = 0x3c6ef372u; ctx->state[3] = 0xa54ff53au;
    ctx->state[4] = 0x510e527fu; ctx->state[5] = 0x9b05688cu;
    ctx->state[6] = 0x1f83d9abu; ctx->state[7] = 0x5be0cd19u;
}

static void sha256_update(Sha256Ctx* ctx, const uint8_t* data, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        ctx->data[ctx->datalen++] = data[i];
        if (ctx->datalen == 64) {
            sha256_transform(ctx, ctx->data);
            ctx->bitlen += 512;
            ctx->datalen = 0;
        }
    }
}

static void sha256_final_hex(Sha256Ctx* ctx, char out_hex[65]) {
    size_t i = ctx->datalen;
    ctx->bitlen += static_cast<uint64_t>(ctx->datalen) * 8u;
    ctx->data[i++] = 0x80u;
    if (i > 56) {
        while (i < 64) ctx->data[i++] = 0u;
        sha256_transform(ctx, ctx->data);
        i = 0;
    }
    while (i < 56) ctx->data[i++] = 0u;
    for (int b = 7; b >= 0; --b) {
        ctx->data[56 + (7 - b)] = static_cast<uint8_t>((ctx->bitlen >> (b * 8)) & 0xFFu);
    }
    sha256_transform(ctx, ctx->data);
    static const char kHex[] = "0123456789ABCDEF";
    for (int w = 0; w < 8; ++w) {
        for (int b = 3; b >= 0; --b) {
            uint8_t v = static_cast<uint8_t>((ctx->state[w] >> (b * 8)) & 0xFFu);
            out_hex[(w * 4 + (3 - b)) * 2]     = kHex[v >> 4];
            out_hex[(w * 4 + (3 - b)) * 2 + 1] = kHex[v & 0x0Fu];
        }
    }
    out_hex[64] = '\0';
}

static inline bool sha256_file_w(const wchar_t* path, char out_hex[65]) {
    if (!path || !path[0] || !out_hex) return false;
    HANDLE h = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                           nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    Sha256Ctx ctx;
    sha256_init(&ctx);
    uint8_t buf[65536];
    DWORD got = 0;
    while (ReadFile(h, buf, sizeof(buf), &got, nullptr) && got > 0) {
        sha256_update(&ctx, buf, got);
    }
    CloseHandle(h);
    sha256_final_hex(&ctx, out_hex);
    return true;
}

static inline bool exe_sha256_is_known_good(const char* hex64, const char* extra_allowed = nullptr) {
    if (!hex64 || strlen(hex64) != 64) return false;
    for (size_t i = 0; i < sizeof(kKnownGoodExeSha256) / sizeof(kKnownGoodExeSha256[0]); ++i) {
        if (_stricmp(hex64, kKnownGoodExeSha256[i]) == 0) return true;
    }
    if (extra_allowed && strlen(extra_allowed) == 64 && _stricmp(hex64, extra_allowed) == 0) {
        return true;
    }
    return false;
}

static bool exe_check_602_code_anchors() {
    // 4 independent v6.0.2f72973 code fingerprints (distinguishes 6.0.2f72973 from 6.0.0 / 6.0.1 / 6.0.3!)
    static const uint8_t a1[6] = { 0x64, 0xA1, 0x00, 0x00, 0x00, 0x00 }; // 0x00C81230
    static const uint8_t a2[7] = { 0x83, 0xEC, 0x40, 0x53, 0x55, 0x56, 0x57 }; // 0x00C84DA0
    static const uint8_t a3[7] = { 0x55, 0x8B, 0x6C, 0x24, 0x08, 0x56, 0x57 }; // 0x006DDB80
    static const uint8_t a4[7] = { 0x6A, 0xFF, 0x68, 0xA0, 0x89, 0xDC, 0x00 }; // 0x007BCB00
    return verify_bytes(0x00C81230u, a1, sizeof(a1)) &&
           verify_bytes(0x00C84DA0u, a2, sizeof(a2)) &&
           verify_bytes(0x006DDB80u, a3, sizeof(a3)) &&
           verify_bytes(0x007BCB00u, a4, sizeof(a4));
}

static bool verify_host_exe_integrity_on_startup() {
    char env_buf[16];
    if (GetEnvironmentVariableA("FM2006_NO_VERIFY_EXE", env_buf, sizeof(env_buf)) > 0 && env_buf[0] == '1') {
        g_sec_verified_ok = true;
        return true;
    }

    char ini_path[MAX_PATH] = {};
    HMODULE hm = nullptr;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                           GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCSTR>(&verify_host_exe_integrity_on_startup), &hm) && hm) {
        DWORD n = GetModuleFileNameA(hm, ini_path, MAX_PATH);
        if (n > 0 && n < MAX_PATH - 24) {
            char* slash = strrchr(ini_path, '\\');
            if (slash) {
                strcpy(slash + 1, "fm2006_speedup.ini");
                g_sec_cfg.enabled = GetPrivateProfileIntA("Security", "verify_exe", 1, ini_path) != 0;
                g_sec_cfg.show_warning_dialog = GetPrivateProfileIntA("Security", "show_warning_dialog", 1, ini_path) != 0;
                g_sec_cfg.allow_602_code_anchor_fallback =
                    GetPrivateProfileIntA("Security", "allow_602_anchor_fallback", 1, ini_path) != 0;
                GetPrivateProfileStringA("Security", "allowed_exe_sha256", "",
                                         g_sec_cfg.extra_allowed_sha256,
                                         sizeof(g_sec_cfg.extra_allowed_sha256), ini_path);
            }
        }
    }

    if (!g_sec_cfg.enabled) {
        g_sec_verified_ok = true;
        return true;
    }

    wchar_t exe_path[MAX_PATH] = {};
    if (GetModuleFileNameW(nullptr, exe_path, MAX_PATH) == 0) {
        g_sec_verified_ok = true;
        return true;
    }

    // Skip dialog for standalone test / harness executables
    const wchar_t* base = wcsrchr(exe_path, L'\\');
    base = base ? (base + 1) : exe_path;
    if (_wcsnicmp(base, L"run_x86_tests", 13) == 0 ||
        _wcsnicmp(base, L"headless_", 9) == 0) {
        g_sec_verified_ok = true;
        return true;
    }

    bool hash_ok = sha256_file_w(exe_path, g_sec_computed_sha256) &&
                   exe_sha256_is_known_good(g_sec_computed_sha256, g_sec_cfg.extra_allowed_sha256);
    bool anchors_ok = exe_check_602_code_anchors();

    if (hash_ok) {
        g_sec_verified_ok = true;
        log_newgame_diag("EXE_INTEGRITY: PASS (exact SHA-256 match %.16s..., 6.0.2f72973 verified)",
                         g_sec_computed_sha256);
        return true;
    }

    if (anchors_ok && g_sec_cfg.allow_602_code_anchor_fallback) {
        g_sec_verified_ok = true;
        log_newgame_diag("EXE_INTEGRITY: WARN-PASS (unlisted SHA-256 %.16s..., but all 4 v6.0.2f72973 code anchors match)",
                         g_sec_computed_sha256);
        return true;
    }

    g_sec_verified_ok = false;
    log_newgame_diag("EXE_INTEGRITY: MISMATCH! Unsupported executable '%ls' (SHA-256=%s, anchors=%d). Clean 6.0.2f72973 required!",
                     base, g_sec_computed_sha256, anchors_ok ? 1 : 0);

    if (g_sec_cfg.show_warning_dialog) {
        wchar_t msg[768];
        _snwprintf(msg, 767,
            L"Unsupported Football Manager 2006 executable detected!\n"
            L"Обнаружена неподдерживаемая версия (%ls — нужен чистый 6.0.2f72973).\n\n"
            L"Detected SHA-256:\n%hs\n\n"
            L"FM 2006 (2024/25) v0.4.0-beta requires clean FM 2006 v6.0.2f72973 (fm2006_2024.exe).\n"
            L"Versions 6.0.3, 6.0.1, or binary language-patched executables are NOT compatible.\n"
            L"(Set [Security] verify_exe=0 in fm2006_speedup.ini to suppress this check.)",
            base, g_sec_computed_sha256[0] ? g_sec_computed_sha256 : "(unreadable)");
        MessageBoxW(nullptr, msg, L"FM 2006 v0.4.0-beta — Version Check",
                    MB_OK | MB_ICONWARNING | MB_TOPMOST);
    }
    return false;
}
