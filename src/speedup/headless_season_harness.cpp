// =============================================================================
// headless_season_harness.exe — Standalone Zero-GUI CMD Season & Rules Verifier
// Pure C/C++ Win32 executable (zero libstdc++ / zero external runtime DLLs!).
// =============================================================================
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>

static constexpr uint32_t HARNESS_COMP_UCL      = 1u << 0;
static constexpr uint32_t HARNESS_COMP_UEL      = 1u << 1;
static constexpr uint32_t HARNESS_COMP_UECL     = 1u << 2;
static constexpr uint32_t HARNESS_COMP_DOMESTIC = 1u << 3;
static constexpr uint32_t HARNESS_COMP_INTL     = 1u << 4;
static constexpr uint32_t HARNESS_COMP_ALL      = 0x1Fu;

struct HeadlessHarnessConfig {
    uint32_t    struct_size;
    int         seasons;
    uint32_t    comp_mask;
    int         negative_only;
    int         include_negative;
    uint32_t    seed;
    int         suspend_rus;
    int         quiet;
    const char* db_tsv_path;
    const char* out_json_path;
    const char* out_txt_path;
};

using RunHarnessFn = int (__cdecl*)(const HeadlessHarnessConfig*);

static void print_help() {
    printf(
        "FM 2006 (2024/25) v0.3.0-beta.1 — Standalone Headless CMD Season Test Harness (No GUI)\n"
        "\n"
        "USAGE:\n"
        "  headless_season_harness.exe [OPTIONS]\n"
        "\n"
        "OPTIONS:\n"
        "  --seasons <N>           Number of seasons to simulate (1..20, default: 1)\n"
        "  --comp <list>           Comma-separated competitions: all, ucl, uel, uecl, domestic, intl (default: all)\n"
        "  --include-negative      Also execute the 6 deliberately-failing negative verification cases\n"
        "  --negative-only         Execute ONLY the 6 negative verification cases (exits 0 if all 6 caught as FAIL)\n"
        "  --out <dir_or_json>     Output directory (writes HARNESS_REPORT.json + HARNESS_SUMMARY.txt) or .json path\n"
        "  --seed <uint>           Deterministic RNG seed (default: 20242025)\n"
        "  --suspend-rus <0|1>     UEFA Russian clubs suspension toggle (default: from fm2006_speedup.ini or 1)\n"
        "  --db <path.tsv>         Club snapshot TSV path (default: harness_db_clubs.tsv next to exe)\n"
        "  --dll <path.dll>        Explicit fm2006_speedup.dll path (default: next to exe)\n"
        "  --quiet                 Minimal single-line stdout verdict (full detail still written to --out)\n"
        "  --help, -h              Show this help and copy-pasteable cmd examples\n"
        "\n"
        "READY-TO-RUN CMD EXAMPLES:\n"
        "  1. Single-season full UEFA + Domestic + Euro-24 check with reports:\n"
        "     headless_season_harness.exe --seasons 1 --comp all --include-negative --out harness_out_1s\n"
        "\n"
        "  2. 2-season continuity check (UCL/UEL/UECL League Phase + UEL Thu MD1-MD8 + WC-48 2026):\n"
        "     headless_season_harness.exe --seasons 2 --comp all --include-negative --out harness_out_2s\n"
        "\n"
        "  3. Fast 5-season multi-year UEFA Thursday & Title-Holder stress test:\n"
        "     headless_season_harness.exe --seasons 5 --comp ucl,uel,uecl --seed 20242025 --out harness_out_5s --quiet\n"
        "\n"
        "  4. Deliberately-failing negative verification suite ONLY:\n"
        "     headless_season_harness.exe --negative-only --out harness_neg_check\n"
    );
}

static uint32_t parse_comp_mask(const char* s) {
    if (!s || !s[0] || _stricmp(s, "all") == 0) return HARNESS_COMP_ALL;
    uint32_t m = 0u;
    char buf[256];
    strncpy(buf, s, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = '\0';
    char* p = buf;
    while (p && *p) {
        char* c = strchr(p, ',');
        if (c) *c = '\0';
        if (_stricmp(p, "all") == 0) m |= HARNESS_COMP_ALL;
        else if (_stricmp(p, "ucl") == 0) m |= HARNESS_COMP_UCL;
        else if (_stricmp(p, "uel") == 0) m |= HARNESS_COMP_UEL;
        else if (_stricmp(p, "uecl") == 0) m |= HARNESS_COMP_UECL;
        else if (_stricmp(p, "domestic") == 0) m |= HARNESS_COMP_DOMESTIC;
        else if (_stricmp(p, "intl") == 0) m |= HARNESS_COMP_INTL;
        if (!c) break;
        p = c + 1;
    }
    return m ? m : HARNESS_COMP_ALL;
}

static void ensure_dir_recursive(const char* dir) {
    if (!dir || !dir[0]) return;
    char cur[MAX_PATH] = {};
    size_t len = strlen(dir);
    if (len >= MAX_PATH) len = MAX_PATH - 1;
    for (size_t i = 0; i < len; ++i) {
        cur[i] = dir[i];
        cur[i + 1] = '\0';
        if ((cur[i] == '\\' || cur[i] == '/') && i > 2) {
            CreateDirectoryA(cur, nullptr);
        }
    }
    CreateDirectoryA(cur, nullptr);
}

int main(int argc, char** argv) {
    char exe_dir[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, exe_dir, MAX_PATH);
    char* sl = strrchr(exe_dir, '\\');
    if (!sl) sl = strrchr(exe_dir, '/');
    if (sl) *sl = '\0';
    else strcpy(exe_dir, ".");

    char dll_path[MAX_PATH] = {};
    char ini_path[MAX_PATH] = {};
    char db_tsv[MAX_PATH]   = {};
    char out_arg[MAX_PATH]  = {};
    char out_json[MAX_PATH] = {};
    char out_txt[MAX_PATH]  = {};

    snprintf(dll_path, sizeof(dll_path), "%s\\fm2006_speedup.dll", exe_dir);
    snprintf(ini_path, sizeof(ini_path), "%s\\fm2006_speedup.ini", exe_dir);
    snprintf(db_tsv,   sizeof(db_tsv),   "%s\\harness_db_clubs.tsv", exe_dir);

    HeadlessHarnessConfig cfg{};
    cfg.struct_size      = sizeof(HeadlessHarnessConfig);
    cfg.seasons          = 1;
    cfg.comp_mask        = HARNESS_COMP_ALL;
    cfg.negative_only    = 0;
    cfg.include_negative = 0;
    cfg.seed             = 20242025u;
    cfg.suspend_rus      = static_cast<int>(GetPrivateProfileIntA("ModernFormats", "SuspendRussianClubsUEFA", 1, ini_path) != 0u);
    cfg.quiet            = 0;

    for (int i = 1; i < argc; ++i) {
        const char* a = argv[i];
        if (strcmp(a, "--help") == 0 || strcmp(a, "-h") == 0 || strcmp(a, "/?") == 0) {
            print_help();
            return 0;
        } else if (strcmp(a, "--seasons") == 0 && i + 1 < argc) {
            cfg.seasons = atoi(argv[++i]);
        } else if (strcmp(a, "--comp") == 0 && i + 1 < argc) {
            cfg.comp_mask = parse_comp_mask(argv[++i]);
        } else if (strcmp(a, "--negative-only") == 0) {
            cfg.negative_only = 1;
        } else if (strcmp(a, "--include-negative") == 0) {
            cfg.include_negative = 1;
        } else if (strcmp(a, "--out") == 0 && i + 1 < argc) {
            strncpy(out_arg, argv[++i], sizeof(out_arg) - 1);
        } else if (strcmp(a, "--seed") == 0 && i + 1 < argc) {
            cfg.seed = static_cast<uint32_t>(strtoul(argv[++i], nullptr, 10));
        } else if (strcmp(a, "--suspend-rus") == 0 && i + 1 < argc) {
            cfg.suspend_rus = (atoi(argv[++i]) != 0) ? 1 : 0;
        } else if (strcmp(a, "--db") == 0 && i + 1 < argc) {
            strncpy(db_tsv, argv[++i], sizeof(db_tsv) - 1);
        } else if (strcmp(a, "--dll") == 0 && i + 1 < argc) {
            strncpy(dll_path, argv[++i], sizeof(dll_path) - 1);
        } else if (strcmp(a, "--quiet") == 0) {
            cfg.quiet = 1;
        } else {
            fprintf(stderr, "Unknown option: %s (run with --help for usage)\n", a);
            return 2;
        }
    }

    if (out_arg[0]) {
        size_t n = strlen(out_arg);
        bool is_json = (n >= 5 && _stricmp(out_arg + n - 5, ".json") == 0);
        if (is_json) {
            strncpy(out_json, out_arg, sizeof(out_json) - 1);
            char base[MAX_PATH] = {};
            memcpy(base, out_arg, (n - 5 < MAX_PATH - 1) ? (n - 5) : (MAX_PATH - 1));
            snprintf(out_txt, sizeof(out_txt), "%s_SUMMARY.txt", base);
            char dirbuf[MAX_PATH] = {};
            strncpy(dirbuf, out_json, sizeof(dirbuf) - 1);
            char* psl = strrchr(dirbuf, '\\');
            if (!psl) psl = strrchr(dirbuf, '/');
            if (psl) { *psl = '\0'; ensure_dir_recursive(dirbuf); }
        } else {
            ensure_dir_recursive(out_arg);
            snprintf(out_json, sizeof(out_json), "%s\\HARNESS_REPORT.json", out_arg);
            snprintf(out_txt,  sizeof(out_txt),  "%s\\HARNESS_SUMMARY.txt", out_arg);
        }
    }
    cfg.db_tsv_path   = db_tsv;
    cfg.out_json_path = out_json;
    cfg.out_txt_path  = out_txt;

    HMODULE dll = LoadLibraryA(dll_path);
    if (!dll) {
        fprintf(stderr, "FATAL: Failed to load %s (err=%lu)\n", dll_path, GetLastError());
        return 3;
    }
    auto fn = reinterpret_cast<RunHarnessFn>(GetProcAddress(dll, "fm2006_run_headless_harness"));
    if (!fn) {
        fprintf(stderr, "FATAL: Export fm2006_run_headless_harness not found in %s\n", dll_path);
        FreeLibrary(dll);
        return 4;
    }
    int rc = fn(&cfg);
    FreeLibrary(dll);
    return rc;
}
