// =============================================================================
// headless_ref_harness.cpp — Standalone Zero-GUI Reference CMD Test Harness
// =============================================================================
// Loads fm2006_speedup.dll and invokes its live exported production tournament,
// Living World, DynamicLeagueRep, FinanceSync, CurrencyScale, and EXE-factory
// audit engine strictly on explicit CLI invocation from cmd.exe / PowerShell.
//
// Zero GUI, zero FM 2006 window, zero writes to protected DB / EXE / Music dirs.
// =============================================================================
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static constexpr uint32_t REF_COMP_UCL      = 1u << 0;
static constexpr uint32_t REF_COMP_UEL      = 1u << 1;
static constexpr uint32_t REF_COMP_UECL     = 1u << 2;
static constexpr uint32_t REF_COMP_CWC      = 1u << 3;
static constexpr uint32_t REF_COMP_CONT     = 1u << 4;
static constexpr uint32_t REF_COMP_INTL     = 1u << 5;
static constexpr uint32_t REF_COMP_DOMESTIC = 1u << 6;
static constexpr uint32_t REF_COMP_INACTIVE = 1u << 7;
static constexpr uint32_t REF_COMP_ALL      = 0xFFu;

enum RefDetailMode : int {
    REF_DETAIL_FULL       = 0,
    REF_DETAIL_SUMMARY    = 1,
    REF_DETAIL_LISTS      = 2,
    REF_DETAIL_WINNERS    = 3,
    REF_DETAIL_REP        = 4,
    REF_DETAIL_ECONOMY    = 5,
    REF_DETAIL_SCHEDULE   = 6,
    REF_DETAIL_VIOLATIONS = 7,
};

struct RefHarnessConfig {
    uint32_t    struct_size;
    int         seasons;
    uint32_t    comp_mask;
    int         detail_mode;
    int         spring_autumn;
    int         negative_only;
    int         include_negative;
    int         check_rus_both;
    uint32_t    seed;
    int         suspend_rus;
    int         quiet;
    const char* filter_text;
    const char* snapshot_tsv_path;
    const char* out_json_path;
    const char* out_txt_path;
};

using RunRefHarnessFn = int (__cdecl*)(const RefHarnessConfig*);

static bool eq_ci(const char* a, const char* b) {
    if (!a || !b) return false;
    while (*a && *b) {
        char c1 = (*a >= 'A' && *a <= 'Z') ? static_cast<char>(*a + 32) : *a;
        char c2 = (*b >= 'A' && *b <= 'Z') ? static_cast<char>(*b + 32) : *b;
        if (c1 != c2) return false;
        ++a; ++b;
    }
    return *a == '\0' && *b == '\0';
}

static void print_help() {
    printf(
        "FM 2006 (2024/25) v0.3.0-beta.1 — Reference Detailed Headless CMD Test Harness (Zero UI)\n"
        "Runs live DLL tournament/rep/economy/LivingWorld engines + real EXE/DB snapshot audit.\n\n"
        "USAGE:\n"
        "  headless_ref_harness.exe [options]\n\n"
        "OPTIONS:\n"
        "  --seasons <N>               Number of full seasons to simulate (1..20, default: 2)\n"
        "  --comp <list>               Comma-separated slice: all, ucl, uel, uecl, cwc, cont,\n"
        "                              intl, domestic, inactive (default: all)\n"
        "  --detail <mode>             Output detail level: full, summary, lists, winners,\n"
        "                              rep, economy, schedule, violations (default: full)\n"
        "  --spring-autumn             Include dedicated Spring-Autumn June 15 (yr-1) audit block\n"
        "  --negative                  Run seasons + all 7 deliberately-failing negative detectors\n"
        "  --negative-only             Run ONLY the 7 negative fault detectors (< 20 ms)\n"
        "  --check-rus-both            Also verify SuspendRussianClubsUEFA=1 (54) vs =0 (55)\n"
        "  --suspend-rus <0|1>         Suspend Russian clubs in UEFA draws (default: 1)\n"
        "  --filter <substr>           Optional nation/league substring filter for domestic/rep output\n"
        "  --out <dir_or_json>         Output directory (writes REF_HARNESS_REPORT.json &\n"
        "                              REF_FULL_AUDIT.txt) or explicit .json path\n"
        "  --seed <uint>               Deterministic PRNG seed (default: 20242025)\n"
        "  --compare-baseline <path>   Compare generated REF_HARNESS_REPORT.json against a saved baseline\n"
        "  --snapshot <tsv>            Snapshot path (default: ref_harness_snapshot.tsv next to exe)\n"
        "  --dll <path>                DLL path (default: fm2006_speedup.dll next to exe)\n"
        "  --quiet                     Suppress verbose console printing\n"
        "  --help, -h                  Show this help and exit\n\n"
        "EXAMPLES (cmd.exe):\n"
        "  1) Full 2-season reference audit (all comps + CWC + Spring-Autumn + RUS dual + 7 negatives):\n"
        "     headless_ref_harness.exe --seasons 2 --comp all --detail full --spring-autumn --check-rus-both --negative --out ref_audit_2s\n\n"
        "  2) Fast 7-case negative fault detector check only:\n"
        "     headless_ref_harness.exe --negative-only --out ref_neg_check\n\n"
        "  3) 5-season Eurocups + CWC + Reputation & Economy trajectory:\n"
        "     headless_ref_harness.exe --seasons 5 --comp ucl,uel,uecl,cwc --detail economy --out ref_econ_5s\n\n"
        "  4) Schedule & Spring-Autumn June 15 trigger check (3 seasons):\n"
        "     headless_ref_harness.exe --seasons 3 --comp ucl,uel,uecl,domestic,inactive --detail schedule --spring-autumn --out ref_sched_3s\n\n"
        "  5) Compare a new run against a saved baseline:\n"
        "     headless_ref_harness.exe --seasons 2 --comp all --seed 20242025 --out ref_recheck --compare-baseline ref_audit_2s\\REF_HARNESS_REPORT.json\n"
    );
}

static uint32_t parse_comp_mask(const char* arg, char* out_filter, size_t filter_sz) {
    uint32_t mask = 0u;
    char buf[256];
    strncpy(buf, arg, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = '\0';
    char* p = buf;
    while (p && *p) {
        char* comma = strchr(p, ',');
        if (comma) *comma = '\0';
        if (eq_ci(p, "all"))            mask |= REF_COMP_ALL;
        else if (eq_ci(p, "ucl"))       mask |= REF_COMP_UCL;
        else if (eq_ci(p, "uel"))       mask |= REF_COMP_UEL;
        else if (eq_ci(p, "uecl"))      mask |= REF_COMP_UECL;
        else if (eq_ci(p, "euro"))      mask |= (REF_COMP_UCL | REF_COMP_UEL | REF_COMP_UECL);
        else if (eq_ci(p, "cwc"))       mask |= REF_COMP_CWC;
        else if (eq_ci(p, "cont"))      mask |= REF_COMP_CONT;
        else if (eq_ci(p, "intl"))      mask |= REF_COMP_INTL;
        else if (eq_ci(p, "domestic"))  mask |= REF_COMP_DOMESTIC;
        else if (eq_ci(p, "inactive"))  mask |= REF_COMP_INACTIVE;
        else if (eq_ci(p, "living"))    mask |= REF_COMP_INACTIVE;
        else {
            // Treat unknown token as a specific league/nation filter + enable domestic!
            mask |= (REF_COMP_DOMESTIC | REF_COMP_INACTIVE);
            if (out_filter && filter_sz > 0 && out_filter[0] == '\0') {
                strncpy(out_filter, p, filter_sz - 1);
                out_filter[filter_sz - 1] = '\0';
            }
        }
        p = comma ? (comma + 1) : nullptr;
    }
    return mask ? mask : REF_COMP_ALL;
}

static int parse_detail_mode(const char* arg) {
    if (eq_ci(arg, "full"))       return REF_DETAIL_FULL;
    if (eq_ci(arg, "summary"))    return REF_DETAIL_SUMMARY;
    if (eq_ci(arg, "lists"))      return REF_DETAIL_LISTS;
    if (eq_ci(arg, "winners"))    return REF_DETAIL_WINNERS;
    if (eq_ci(arg, "rep"))        return REF_DETAIL_REP;
    if (eq_ci(arg, "economy"))    return REF_DETAIL_ECONOMY;
    if (eq_ci(arg, "schedule"))   return REF_DETAIL_SCHEDULE;
    if (eq_ci(arg, "violations")) return REF_DETAIL_VIOLATIONS;
    return REF_DETAIL_FULL;
}

static bool ends_with_ci(const char* s, const char* suf) {
    size_t ls = strlen(s), lf = strlen(suf);
    if (ls < lf) return false;
    return eq_ci(s + ls - lf, suf);
}

static void compare_json_baseline(const char* cur_path, const char* base_path, bool quiet) {
    FILE* f1 = fopen(cur_path, "rb");
    FILE* f2 = fopen(base_path, "rb");
    if (!f1 || !f2) {
        if (!quiet) printf("[BASELINE_COMPARE] SKIP/ERROR: cannot open '%s' or '%s'\n", cur_path, base_path);
        if (f1) fclose(f1);
        if (f2) fclose(f2);
        return;
    }
    fseek(f1, 0, SEEK_END); long s1 = ftell(f1); fseek(f1, 0, SEEK_SET);
    fseek(f2, 0, SEEK_END); long s2 = ftell(f2); fseek(f2, 0, SEEK_SET);
    char* b1 = static_cast<char*>(HeapAlloc(GetProcessHeap(), 0, static_cast<SIZE_T>(s1 + 1)));
    char* b2 = static_cast<char*>(HeapAlloc(GetProcessHeap(), 0, static_cast<SIZE_T>(s2 + 1)));
    if (b1 && b2) {
        fread(b1, 1, static_cast<size_t>(s1), f1); b1[s1] = '\0';
        fread(b2, 1, static_cast<size_t>(s2), f2); b2[s2] = '\0';
        if (s1 == s2 && memcmp(b1, b2, static_cast<size_t>(s1)) == 0) {
            printf("[BASELINE_COMPARE] IDENTICAL (byte-for-byte match, %ld B vs %s)\n", s1, base_path);
        } else {
            // Line-by-line delta count & first 8 differing lines
            int diffs = 0;
            const char* p1 = b1; const char* p2 = b2;
            int ln = 1;
            printf("[BASELINE_COMPARE] DIFF DETECTED (cur=%ld B vs base=%ld B):\n", s1, s2);
            while (*p1 || *p2) {
                const char* e1 = strchr(p1, '\n'); size_t l1 = e1 ? static_cast<size_t>(e1 - p1) : strlen(p1);
                const char* e2 = strchr(p2, '\n'); size_t l2 = e2 ? static_cast<size_t>(e2 - p2) : strlen(p2);
                if (l1 != l2 || memcmp(p1, p2, l1) != 0) {
                    ++diffs;
                    if (diffs <= 8) {
                        printf("  L%d CUR : %.*s\n  L%d BASE: %.*s\n", ln, static_cast<int>(l1), p1, ln, static_cast<int>(l2), p2);
                    }
                }
                p1 = e1 ? (e1 + 1) : (p1 + l1);
                p2 = e2 ? (e2 + 1) : (p2 + l2);
                ++ln;
            }
            printf("[BASELINE_COMPARE] Total differing lines: %d\n", diffs);
        }
    }
    if (b1) HeapFree(GetProcessHeap(), 0, b1);
    if (b2) HeapFree(GetProcessHeap(), 0, b2);
    fclose(f1);
    fclose(f2);
}

int main(int argc, char** argv) {
    char exe_dir[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, exe_dir, MAX_PATH);
    char* sl = strrchr(exe_dir, '\\');
    if (sl) *sl = '\0'; else strcpy(exe_dir, ".");

    char dll_path[MAX_PATH], snap_path[MAX_PATH];
    char out_arg[MAX_PATH] = {}, out_json[MAX_PATH] = {}, out_txt[MAX_PATH] = {};
    char base_path[MAX_PATH] = {}, filter_buf[128] = {};
    snprintf(dll_path,  sizeof(dll_path),  "%s\\fm2006_speedup.dll", exe_dir);
    snprintf(snap_path, sizeof(snap_path), "%s\\ref_harness_snapshot.tsv", exe_dir);

    RefHarnessConfig cfg{};
    cfg.struct_size = sizeof(RefHarnessConfig);
    cfg.seasons     = 2;
    cfg.comp_mask   = REF_COMP_ALL;
    cfg.detail_mode = REF_DETAIL_FULL;
    cfg.seed        = 20242025u;
    cfg.suspend_rus = 1;

    for (int i = 1; i < argc; ++i) {
        const char* a = argv[i];
        if (eq_ci(a, "--help") || eq_ci(a, "-h") || eq_ci(a, "/?")) {
            print_help();
            return 0;
        } else if (eq_ci(a, "--seasons") && i + 1 < argc) {
            cfg.seasons = atoi(argv[++i]);
        } else if (eq_ci(a, "--comp") && i + 1 < argc) {
            cfg.comp_mask = parse_comp_mask(argv[++i], filter_buf, sizeof(filter_buf));
        } else if (eq_ci(a, "--detail") && i + 1 < argc) {
            cfg.detail_mode = parse_detail_mode(argv[++i]);
        } else if (eq_ci(a, "--spring-autumn")) {
            cfg.spring_autumn = 1;
        } else if (eq_ci(a, "--negative") || eq_ci(a, "--include-negative")) {
            cfg.include_negative = 1;
        } else if (eq_ci(a, "--negative-only")) {
            cfg.negative_only = 1;
        } else if (eq_ci(a, "--check-rus-both")) {
            cfg.check_rus_both = 1;
        } else if (eq_ci(a, "--suspend-rus") && i + 1 < argc) {
            cfg.suspend_rus = atoi(argv[++i]) != 0 ? 1 : 0;
        } else if (eq_ci(a, "--filter") && i + 1 < argc) {
            strncpy(filter_buf, argv[++i], sizeof(filter_buf) - 1);
        } else if (eq_ci(a, "--seed") && i + 1 < argc) {
            cfg.seed = static_cast<uint32_t>(strtoul(argv[++i], nullptr, 10));
        } else if (eq_ci(a, "--out") && i + 1 < argc) {
            strncpy(out_arg, argv[++i], sizeof(out_arg) - 1);
        } else if (eq_ci(a, "--compare-baseline") && i + 1 < argc) {
            strncpy(base_path, argv[++i], sizeof(base_path) - 1);
        } else if ((eq_ci(a, "--snapshot") || eq_ci(a, "--db")) && i + 1 < argc) {
            strncpy(snap_path, argv[++i], sizeof(snap_path) - 1);
        } else if (eq_ci(a, "--dll") && i + 1 < argc) {
            strncpy(dll_path, argv[++i], sizeof(dll_path) - 1);
        } else if (eq_ci(a, "--quiet")) {
            cfg.quiet = 1;
        } else {
            fprintf(stderr, "Unknown option: %s (use --help)\n", a);
            return 2;
        }
    }

    if (out_arg[0]) {
        if (ends_with_ci(out_arg, ".json")) {
            strncpy(out_json, out_arg, sizeof(out_json) - 1);
            strncpy(out_txt, out_arg, sizeof(out_txt) - 1);
            char* dot = strrchr(out_txt, '.');
            if (dot) strcpy(dot, "_AUDIT.txt"); else strcat(out_txt, ".txt");
        } else {
            CreateDirectoryA(out_arg, nullptr);
            snprintf(out_json, sizeof(out_json), "%s\\REF_HARNESS_REPORT.json", out_arg);
            snprintf(out_txt,  sizeof(out_txt),  "%s\\REF_FULL_AUDIT.txt", out_arg);
        }
    } else {
        snprintf(out_json, sizeof(out_json), "%s\\REF_HARNESS_REPORT.json", exe_dir);
        snprintf(out_txt,  sizeof(out_txt),  "%s\\REF_FULL_AUDIT.txt", exe_dir);
    }

    cfg.filter_text       = filter_buf;
    cfg.snapshot_tsv_path = snap_path;
    cfg.out_json_path     = out_json;
    cfg.out_txt_path      = out_txt;

    HMODULE hDll = LoadLibraryA(dll_path);
    if (!hDll) {
        fprintf(stderr, "ERROR: LoadLibraryA('%s') failed (err=%lu)\n", dll_path, GetLastError());
        return 10;
    }
    auto fn = reinterpret_cast<RunRefHarnessFn>(GetProcAddress(hDll, "fm2006_run_ref_harness"));
    if (!fn) {
        fprintf(stderr, "ERROR: export 'fm2006_run_ref_harness' not found in '%s'\n", dll_path);
        FreeLibrary(hDll);
        return 11;
    }

    int rc = fn(&cfg);
    FreeLibrary(hDll);

    if (base_path[0]) {
        compare_json_baseline(out_json, base_path, cfg.quiet != 0);
    }
    return rc;
}
