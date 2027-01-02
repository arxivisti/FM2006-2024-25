// Comprehensive 32-bit x86 unit test & Before->After microbenchmark runner for fm2006_speedup.dll (v50)
#include <windows.h>
#include <stdio.h>
#include <stdint.h>

using VoidTestFn = int (__cdecl*)(void);
using Hd2dTestFn = int (__cdecl*)(double*, uint32_t*);
using V43TestFn  = int (__cdecl*)(const wchar_t*, double*);
using V50TestFn  = int (__cdecl*)(const wchar_t*, double*);
using V51TestFn  = int (__cdecl*)(double*);
using V52TestFn  = int (__cdecl*)(double*);
using V53TestFn  = int (__cdecl*)(double*);
using V54TestFn  = int (__cdecl*)(double*);
using V55TestFn  = int (__cdecl*)(double*);

static int run_void_test(HMODULE dll, const char* name, int& pass_cnt, int& total_cnt) {
    ++total_cnt;
    auto fn = reinterpret_cast<VoidTestFn>(GetProcAddress(dll, name));
    if (!fn) {
        printf("  [FAIL] %-46s (export missing)\n", name);
        return 1;
    }
    int rc = fn();
    if (rc == 0) {
        ++pass_cnt;
        printf("  [PASS] %-46s rc=0\n", name);
    } else {
        printf("  [FAIL] %-46s rc=%d\n", name, rc);
    }
    return rc;
}

// =============================================================================
// Module 49 gates: real matches, played by the game's own engine in a child process (see mt_match_harness_mod.h)
// =============================================================================
// Needs the game folder (FM2006_TEST_GAME_DIR, or the folder of the tested DLL) and saves with archived matches
// (FM2006_TEST_SAVES_DIR, or the usual Documents folder). Saves are only read. Without them the gates are skipped.
struct MtJob {
    const char* tag;
    const char* args;
    int         limit_s;
    HANDLE      process;
    char*       text; // the job's result file
    DWORD       code;
};

static void mt_start(MtJob& j, const wchar_t* stage) {
    wchar_t exe[MAX_PATH], cmd[MAX_PATH + 4];
    _snwprintf(exe, MAX_PATH - 1, L"%ls\\fm2006_2024.exe", stage);
    _snwprintf(cmd, MAX_PATH + 3, L"\"%ls\"", exe);
    char env[512];
    _snprintf(env, sizeof(env) - 1, "%s;out=r_%s.txt", j.args, j.tag);
    SetEnvironmentVariableA("FM2006_MT_HARNESS", env);
    STARTUPINFOW si = {};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi = {};
    j.process = CreateProcessW(exe, cmd, nullptr, nullptr, FALSE, 0, nullptr, stage, &si, &pi) ? pi.hProcess : nullptr;
    if (pi.hThread) CloseHandle(pi.hThread);
    SetEnvironmentVariableA("FM2006_MT_HARNESS", nullptr);
}

static void mt_finish(MtJob* jobs, int n, const wchar_t* stage) {
    const ULONGLONG t0 = GetTickCount64();
    for (int i = 0; i < n; ++i) {
        MtJob& j = jobs[i];
        j.code = 0xFFFFFFFFu;
        if (j.process) {
            const ULONGLONG used = GetTickCount64() - t0, limit = static_cast<ULONGLONG>(j.limit_s) * 1000u;
            if (WaitForSingleObject(j.process, used < limit ? static_cast<DWORD>(limit - used) : 0) == WAIT_OBJECT_0) GetExitCodeProcess(j.process, &j.code);
            else { TerminateProcess(j.process, 99); WaitForSingleObject(j.process, 5000); j.code = 99; } // our own child, by handle
            CloseHandle(j.process);
        }
        wchar_t path[MAX_PATH];
        _snwprintf(path, MAX_PATH - 1, L"%ls\\r_%hs.txt", stage, j.tag);
        j.text = static_cast<char*>(calloc(1, 1 << 20));
        HANDLE f = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
        DWORD got = 0;
        if (f != INVALID_HANDLE_VALUE) { ReadFile(f, j.text, (1 << 20) - 1, &got, nullptr); CloseHandle(f); }
    }
}

static void mt_result(bool ok, const char* text, int len, int& pass, int& total) {
    ++total;
    if (ok) ++pass;
    printf("  [%s] mt: %.*s\n", ok ? "PASS" : "FAIL", len, text);
}

// Counts every PASS/FAIL line of a job; a job that did not end properly is a failure of its own.
static void mt_report(MtJob& j, int& pass, int& total) {
    for (const char* p = j.text; *p; ) {
        const char* e = strchr(p, '\n');
        const int len = e ? static_cast<int>(e - p) : static_cast<int>(strlen(p));
        if (len > 5 && (!memcmp(p, "PASS ", 5) || !memcmp(p, "FAIL ", 5))) mt_result(*p == 'P', p + 5, len - 5, pass, total);
        else if (len > 5 && !memcmp(p, "INFO ", 5) && strstr(j.args, "verbose")) printf("         %.*s\n", len - 5, p + 5);
        p += len + (e ? 1 : 0);
    }
    if (!strstr(j.text, "\nDONE failures=0") || j.code) {
        char b[160];
        const int n = _snprintf(b, sizeof(b) - 1, "job '%s' did not end cleanly (exit code 0x%lX%s)", j.tag, static_cast<unsigned long>(j.code), j.code == 99 ? ", time limit" : "");
        mt_result(false, b, n, pass, total);
    }
}

// Copies the lines that must be identical in two runs ("MATCH ..." and "TOTAL ...").
static int mt_checksums(const char* text, char* out) {
    int lines = 0;
    for (const char* p = text; *p; ) {
        const char* e = strchr(p, '\n');
        const size_t len = e ? static_cast<size_t>(e - p) + 1 : strlen(p);
        if (!memcmp(p, "MATCH ", 6) || !memcmp(p, "TOTAL ", 6)) { memcpy(out, p, len); out += len; ++lines; }
        p += len;
    }
    *out = 0;
    return lines;
}
static void mt_compare(MtJob& a, MtJob& b, const char* what, int& pass, int& total) {
    auto* x = static_cast<char*>(malloc(1 << 20));
    auto* y = static_cast<char*>(malloc(1 << 20));
    const int nx = mt_checksums(a.text, x), ny = mt_checksums(b.text, y);
    char t[200];
    const int n = _snprintf(t, sizeof(t) - 1, "%s: %d checksum lines, %s", what, nx, nx > 0 && nx == ny && !strcmp(x, y) ? "identical" : "DIFFERENT");
    mt_result(nx > 0 && nx == ny && !strcmp(x, y), t, n, pass, total);
    free(x);
    free(y);
}

static double mt_wall(const char* text) { const char* p = strstr(text, "wall="); return p ? atof(p + 5) : 0.0; }

static void mt_delete_tree(const wchar_t* dir) { // only ever called for the folder created below
    wchar_t p[MAX_PATH];
    _snwprintf(p, MAX_PATH - 1, L"%ls\\*", dir);
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(p, &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        if (!wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L"..")) continue;
        _snwprintf(p, MAX_PATH - 1, L"%ls\\%ls", dir, fd.cFileName);
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) mt_delete_tree(p); else DeleteFileW(p);
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    RemoveDirectoryW(dir);
}

static void run_mt_gates(HMODULE dll, bool bench_only, bool long_run, int& pass, int& total) {
    printf("=== Module 49: deterministic match pool, real engine ===\n");
    using StageFn = int (__cdecl*)(const wchar_t*, const wchar_t*, const wchar_t*, const wchar_t*, int);
    auto stage_fn = reinterpret_cast<StageFn>(GetProcAddress(dll, "fm2006_mth_stage"));
    wchar_t dll_file[MAX_PATH] = {}, game[MAX_PATH] = {}, saves[MAX_PATH] = {}, stage[MAX_PATH] = {}, tmp[MAX_PATH] = {};
    GetModuleFileNameW(dll, dll_file, MAX_PATH);
    if (!GetEnvironmentVariableW(L"FM2006_TEST_GAME_DIR", game, MAX_PATH)) {
        wcscpy(game, dll_file);
        if (wchar_t* slash = wcsrchr(game, L'\\')) *slash = 0;
    }
    if (!GetEnvironmentVariableW(L"FM2006_TEST_SAVES_DIR", saves, MAX_PATH)) {
        wchar_t home[MAX_PATH] = {};
        GetEnvironmentVariableW(L"USERPROFILE", home, MAX_PATH);
        _snwprintf(saves, MAX_PATH - 1, L"%ls\\Documents\\Sports Interactive\\Football Manager 2006\\games", home);
    }
    GetTempPathW(MAX_PATH, tmp);
    _snwprintf(stage, MAX_PATH - 1, L"%lsfm2006_mt_gate_%lu", tmp, static_cast<unsigned long>(GetCurrentProcessId()));
    const int matches = stage_fn ? stage_fn(game, dll_file, saves, stage, 160) : -99;
    if (matches <= 0) {
        printf("  [SKIP] mt gates: %s (code %d)\n", matches == 0 ? "no saves with archived matches" : "the game folder is not available", matches);
        mt_delete_tree(stage);
        return;
    }
    const ULONGLONG t0 = GetTickCount64();
    auto run = [&](MtJob* jobs, int n) {
        for (int i = 0; i < n; ++i) mt_start(jobs[i], stage);
        mt_finish(jobs, n, stage);
    };
    if (!bench_only) {
        // Gate 1: one reference run on one thread, 10 runs with random pauses on 4 and 8 threads, three separate processes.
        MtJob g1[] = {
            { "one",   long_run ? "job=golden;threads=1;matches=40" : "job=golden;threads=1;matches=40;quick=14", 400 },
            { "four",  long_run ? "job=golden;threads=4;matches=40;rounds=10" : "job=golden;threads=4;matches=40;quick=14;rounds=5", 400 },
            { "eight", long_run ? "job=golden;threads=8;matches=40;rounds=10" : "job=golden;threads=8;matches=40;quick=14;rounds=5", 400 },
        };
        run(g1, 3);
        for (MtJob& j : g1) mt_report(j, pass, total);
        mt_compare(g1[0], g1[1], "gate 1: 40 matches, 1 thread against 4 threads", pass, total);
        mt_compare(g1[0], g1[2], "gate 1: 40 matches, 1 thread against 8 threads", pass, total);
        // The two ini switches, read by DllMain in a fresh process.
        char ini[MAX_PATH * 3] = {};
        WideCharToMultiByte(CP_ACP, 0, stage, -1, ini, MAX_PATH * 2, nullptr, nullptr);
        strcat(ini, "\\fm2006_speedup.ini");
        WritePrivateProfileStringA("Speedup", "mt_match_sim", "1", ini);
        WritePrivateProfileStringA("Speedup", "mt_match_threads", "3", ini);
        MtJob on = { "cfg_on", "job=config;expect=3", 60 };
        run(&on, 1);
        mt_report(on, pass, total);
        WritePrivateProfileStringA("Speedup", "mt_match_sim", "0", ini);
        WritePrivateProfileStringA("Speedup", "mt_match_threads", "0", ini);
        MtJob off = { "cfg_off", "job=config;expect=0", 60 };
        run(&off, 1);
        mt_report(off, pass, total);
        free(on.text);
        free(off.text);
        // Gate 2, and proof that the tests themselves can fail.
        MtJob g2[] = { { "rules", "job=rules", 200 }, { "slots", "job=slots", 200 }, { "shared", "job=shared_rng", 120 }, { "trap", "job=trapcheck;heap=guard", 120 } };
        run(g2, 4);
        for (MtJob& j : g2) mt_report(j, pass, total);
        // Gate 3: 512 matches, guard pages around every block, the game's global data read-only during Compute. Under the
        // guard heap every small block takes 8 KB of address space, about 25 MB per match that is set up, so its slots have
        // 32 matches. "wide" plays slots of 128 (two batches each) on the normal heap, with the global data protected too.
        MtJob g3[] = { { "plain", "job=stress;heap=normal;trap=0;slots=16;matches=32;full=6", 300 },
                       { "guard", "job=stress;heap=guard;trap=1;slots=16;matches=32;full=6", 300 },
                       { "wide", "job=stress;heap=normal;trap=1", 300 }, { "leak", "job=leak;cycles=150", 120 } };
        run(g3, 4);
        for (MtJob& j : g3) mt_report(j, pass, total);
        mt_compare(g3[0], g3[1], "gate 3: normal heap against guard-page heap", pass, total);
        for (MtJob& j : g1) free(j.text);
        for (MtJob& j : g2) free(j.text);
        for (MtJob& j : g3) free(j.text);
    }
    if (bench_only || long_run) {
        double base = 0.0;
        static const char* const runs[] = { "job=golden;matches=32;jitter=0;threads=1", "job=golden;matches=32;jitter=0;threads=4",
                                            "job=golden;matches=32;jitter=0;threads=8", "job=golden;matches=32;jitter=0;threads=16" };
        for (const char* args : runs) {
            MtJob j = { "bench", args, 200 };
            run(&j, 1);
            const double ms = mt_wall(j.text);
            if (base == 0.0) base = ms;
            printf("         bench: 32 full matches, %-10s %7.0f ms  %.2fx\n", strstr(args, "threads"), ms, ms > 0 ? base / ms : 0.0);
            free(j.text);
        }
    }
    printf("         %d archived matches, %.0f s\n", matches, static_cast<double>(GetTickCount64() - t0) / 1000.0);
    mt_delete_tree(stage);
}

int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0);
    const char* dll_path = ".\\fm2006_speedup.dll";
    bool v0415_only = false, mt_only = false, mt_bench = false, mt_long = false;
    if (argc >= 3 && strcmp(argv[1], "--balance60y") == 0) {
        const char* out_json_a = argv[2];
        const char* bal_dll = (argc >= 4) ? argv[3] : dll_path;
        HMODULE bdll = LoadLibraryA(bal_dll);
        if (!bdll) { printf("FATAL: LoadLibraryA(%s) failed err=%lu\n", bal_dll, static_cast<unsigned long>(GetLastError())); return 2; }
        using Bal60Fn = int (__cdecl*)(const wchar_t*, double*);
        auto bfn = reinterpret_cast<Bal60Fn>(GetProcAddress(bdll, "fm2006_run_v055_balance_60y_audit"));
        if (!bfn) { printf("FATAL: fm2006_run_v055_balance_60y_audit export missing\n"); return 2; }
        wchar_t out_w[MAX_PATH] = {};
        MultiByteToWideChar(CP_UTF8, 0, out_json_a, -1, out_w, MAX_PATH);
        double sm[8] = {};
        int rc = bfn(out_w, sm);
        printf("BALANCE_60Y_RESULT rc=%d inv=%.0f/7 max_merch=%.2f%% sidecar=%.2fKB/%.3fms ai2075(top=%.1f,min=%.1f)\n",
               rc, sm[0], sm[1], sm[2], sm[3], sm[4], sm[5]);
        return rc;
    }
    for (int ai = 1; ai < argc; ++ai) {
        if (strcmp(argv[ai], "--v0415-only") == 0) v0415_only = true;
        else if (strcmp(argv[ai], "--mt-gates") == 0) mt_only = true;             // only the Module 49 gates
        else if (strcmp(argv[ai], "--mt-long") == 0) mt_only = mt_long = true;    // longer version with a benchmark
        else if (strcmp(argv[ai], "--mt-bench") == 0) mt_only = mt_bench = true;  // only the benchmark
        else if (argv[ai][0] != '-' && ai == 1) dll_path = argv[ai];
    }

    // Portable pl_hist_dt.dat resolution: FM2006_PL_HIST_DT env var -> synthetic %TEMP%\fm2006_test_db\pl_hist_dt.dat fallback (0 local paths!)
    wchar_t pl_hist_buf[MAX_PATH] = {};
    wchar_t pl_hist_dir[MAX_PATH] = {};
    bool created_temp_pl_hist = false;
    if (GetEnvironmentVariableW(L"FM2006_PL_HIST_DT", pl_hist_buf, MAX_PATH) == 0 ||
        GetFileAttributesW(pl_hist_buf) == INVALID_FILE_ATTRIBUTES) {
        wchar_t tdir[MAX_PATH] = {};
        GetTempPathW(MAX_PATH, tdir);
        _snwprintf(pl_hist_dir, MAX_PATH - 1, L"%lsfm2006_test_db", tdir);
        CreateDirectoryW(pl_hist_dir, nullptr);
        _snwprintf(pl_hist_buf, MAX_PATH - 1, L"%ls\\pl_hist_dt.dat", pl_hist_dir);
        HANDLE hf = CreateFileW(pl_hist_buf, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (hf != INVALID_HANDLE_VALUE) {
            static uint8_t chunk[65536];
            for (size_t i = 0; i < sizeof(chunk); ++i) chunk[i] = static_cast<uint8_t>((i * 37u + 11u) & 0xFFu);
            // Write 10 MiB (> 8 MiB large-DB mmap threshold) so v43/v50 tests pass 100% standalone!
            for (int c = 0; c < 160; ++c) {
                DWORD wr = 0; WriteFile(hf, chunk, sizeof(chunk), &wr, nullptr);
            }
            CloseHandle(hf);
            created_temp_pl_hist = true;
        }
    }
    const wchar_t* pl_hist_dt = pl_hist_buf;

    HMODULE dll = LoadLibraryA(dll_path);
    if (!dll) {
        printf("FATAL: LoadLibraryA(%s) failed err=%lu\n", dll_path, static_cast<unsigned long>(GetLastError()));
        return 1;
    }

    if (argc >= 4 && strcmp(argv[1], "--stress-swiss") == 0) {
        using StressFn = int (__cdecl*)(int, int, double*);
        auto sfn = reinterpret_cast<StressFn>(GetProcAddress(dll, "fm2006_stress_test_swiss"));
        if (!sfn) { printf("FATAL: fm2006_stress_test_swiss export missing\n"); return 2; }
        int n4 = atoi(argv[2]);
        int n6 = atoi(argv[3]);
        double st[8] = {};
        int rc = sfn(n4, n6, st);
        printf("SWISS_STRESS_RESULT rc=%d | 4x9(%d): fails=%.0f zero_viol=%.0f/%.0f avg=%.3fms worst=%.3fms | 6x6(%d): fails=%.0f zero_viol=%.0f/%.0f avg=%.3fms worst=%.3fms\n",
               rc, n4, st[0], st[4], static_cast<double>(n4), st[6], st[2],
               n6, st[1], st[5], static_cast<double>(n6), st[7], st[3]);
        return rc;
    }
    if (argc >= 3 && strcmp(argv[1], "--capture-hd2d") == 0) {
        using CapFn = int (__cdecl*)(const char*);
        auto cap = reinterpret_cast<CapFn>(GetProcAddress(dll, "fm2006_hd2d_capture_demo_bmp"));
        if (!cap) { printf("FATAL: fm2006_hd2d_capture_demo_bmp export missing\n"); return 2; }
        int rc = cap(argv[2]);
        printf("HD2D_CAPTURE rc=%d path=%s\n", rc, argv[2]);
        return rc;
    }
    if (argc >= 4 && strcmp(argv[1], "--capture-v591") == 0) {
        using PreFn = int (__cdecl*)(int, const char*);
        auto cap = reinterpret_cast<PreFn>(GetProcAddress(dll, "fm2006_hd2d_capture_v591_preset_bmp"));
        if (!cap) { printf("FATAL: fm2006_hd2d_capture_v591_preset_bmp export missing\n"); return 2; }
        int pid = atoi(argv[2]);
        int rc = cap(pid, argv[3]);
        printf("HD2D_V591_PRESET id=%d rc=%d path=%s\n", pid, rc, argv[3]);
        return rc;
    }
    if (argc >= 4 && strcmp(argv[1], "--capture-v60") == 0) {
        using PreFn = int (__cdecl*)(int, const char*);
        auto cap = reinterpret_cast<PreFn>(GetProcAddress(dll, "fm2006_hd2d_capture_v60_showcase_bmp"));
        if (!cap) { printf("FATAL: fm2006_hd2d_capture_v60_showcase_bmp export missing\n"); return 2; }
        int pid = atoi(argv[2]);
        int rc = cap(pid, argv[3]);
        printf("HD2D_V60_SHOWCASE id=%d rc=%d path=%s\n", pid, rc, argv[3]);
        return rc;
    }
    if (argc >= 4 && strcmp(argv[1], "--capture-var") == 0) {
        using PreFn = int (__cdecl*)(int, const char*);
        auto cap = reinterpret_cast<PreFn>(GetProcAddress(dll, "fm2006_render_var_preview_bmp"));
        if (!cap) { printf("FATAL: fm2006_render_var_preview_bmp export missing\n"); return 2; }
        int mode = atoi(argv[2]);
        int rc = cap(mode, argv[3]);
        printf("HD2D_VAR_PREVIEW mode=%d rc=%d path=%s\n", mode, rc, argv[3]);
        return rc;
    }

    int pass = 0, total = 0;
    if (mt_only) {
        run_mt_gates(dll, mt_bench, mt_long, pass, total);
        printf("=== RESULT: %d/%d PASS ===\n", pass, total);
        return pass == total ? 0 : 1;
    }
    if (!v0415_only) {
    printf("=== FM 2006 Speedup DLL v0.3.0 (Living World + 3DViewer) x86 Test Suite ===\n");
    const char* void_tests[] = {
        "fm2006_test_veh_guard",
        "fm2006_test_zero_team_and_ptr_map",
        "fm2006_test_rgm_load_guards",
        "fm2006_test_group_draw_and_asi_zones",
        "fm2006_test_balance_hooks",
        "fm2006_test_dynamic_league_rep",
        "fm2006_test_v30_modules",
        "fm2006_test_v31_modules",
        "fm2006_test_v32_modules",
        "fm2006_test_v33_modules",
        "fm2006_test_v34_modules",
        "fm2006_test_v35_modules",
        "fm2006_test_v36_modules",
        "fm2006_test_v37_modules",
        "fm2006_test_v38_modules",
        "fm2006_test_v42_comp_integrity",
        "fm2006_test_v44_extinct_match_guard",
        "fm2006_test_v45_match_player_and_cup_guards",
        "fm2006_test_v46_file_stream_guards",
        "fm2006_test_v47_match3d_shm",
    };
    for (const char* name : void_tests) {
        run_void_test(dll, name, pass, total);
    }

    // 21. v39 HD 2D++ modules
    {
        ++total;
        auto fn = reinterpret_cast<Hd2dTestFn>(GetProcAddress(dll, "fm2006_test_v39_hd2d_modules"));
        double avg_ms = 0.0;
        uint32_t ram_kb = 0u;
        int rc = fn ? fn(&avg_ms, &ram_kb) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0 (d2d=%.2fms ram=%uKB)\n", "fm2006_test_v39_hd2d_modules", avg_ms, ram_kb);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v39_hd2d_modules", rc);
        }
    }

    // 22. v43 perf & fixes
    {
        ++total;
        auto fn = reinterpret_cast<V43TestFn>(GetProcAddress(dll, "fm2006_test_v43_perf_and_fixes"));
        double m[8] = {};
        int rc = fn ? fn(pl_hist_dt, m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v43_perf_and_fixes");
            printf("         v43 attr(500k): %.2fms -> %.2fms (%.2fx) | ct(500k): %.2fms -> %.2fms (%.2fx)\n",
                   m[0], m[1], m[1] > 0 ? m[0]/m[1] : 0.0, m[2], m[3], m[3] > 0 ? m[2]/m[3] : 0.0);
            printf("         v43 intern(200k): %.2fms -> %.2fms (%.2fx) | vopen(2k): %.2fms -> %.2fms (%.1fx)\n",
                   m[4], m[5], m[5] > 0 ? m[4]/m[5] : 0.0, m[6], m[7], m[7] > 0 ? m[6]/m[7] : 0.0);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v43_perf_and_fixes", rc);
        }
    }

    // 23. v50 speedup suite & Before->After microbenchmarks
    {
        ++total;
        auto fn = reinterpret_cast<V50TestFn>(GetProcAddress(dll, "fm2006_test_v50_speedup_suite"));
        double m[6] = {};
        int rc = fn ? fn(pl_hist_dt, m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v50_speedup_suite");
            printf("         v50 weighted_attr 0x19..0x30 (500k): %.2fms -> %.2fms (%.2fx faster)\n",
                   m[0], m[1], m[1] > 0 ? m[0]/m[1] : 0.0);
            printf("         v50 person_get_club_team devirt (500k): %.2fms -> %.2fms (%.2fx faster)\n",
                   m[2], m[3], m[3] > 0 ? m[2]/m[3] : 0.0);
            printf("         v50 pl_hist_dt vopen_ex ptr-tuple (2k): %.2fms -> %.2fms (%.1fx faster)\n",
                   m[4], m[5], m[5] > 0 ? m[4]/m[5] : 0.0);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v50_speedup_suite", rc);
        }
    }

    // 24. v51 speedup suite & Before->After microbenchmarks
    {
        ++total;
        auto fn = reinterpret_cast<V51TestFn>(GetProcAddress(dll, "fm2006_test_v51_speedup_suite"));
        double m[10] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v51_speedup_suite");
            printf("         v51 pos_getters 15B in-place (2M):     %.2fms -> %.2fms (%.2fx faster)\n",
                   m[0], m[1], m[1] > 0 ? m[0]/m[1] : 0.0);
            printf("         v51 PLAYER::plays_position (500k):     %.2fms -> %.2fms (%.2fx faster)\n",
                   m[2], m[3], m[3] > 0 ? m[2]/m[3] : 0.0);
            printf("         v51 can_sign_nation_rules (500k):      %.2fms -> %.2fms (%.2fx faster)\n",
                   m[4], m[5], m[5] > 0 ? m[4]/m[5] : 0.0);
            printf("         v51 PLAYER::0x00A52F30 devirt (500k):  %.2fms -> %.2fms (%.2fx faster)\n",
                   m[6], m[7], m[7] > 0 ? m[6]/m[7] : 0.0);
            printf("         v51 rtti_hash 1-mul vs 4-mul (2M):     %.2fms -> %.2fms (%.2fx faster)\n",
                   m[8], m[9], m[9] > 0 ? m[8]/m[9] : 0.0);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v51_speedup_suite", rc);
        }
    }

    // 25. v52 speedup suite & Before->After microbenchmarks
    {
        ++total;
        auto fn = reinterpret_cast<V52TestFn>(GetProcAddress(dll, "fm2006_test_v52_speedup_suite"));
        double m[10] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v52_speedup_suite");
            printf("         v52 special_folder 0x00C5D030 (2k):    %.2fms -> %.2fms (%.1fx faster)\n",
                   m[0], m[1], m[1] > 0 ? m[0]/m[1] : 0.0);
            printf("         v52 nation_is_foreign 0x00A48EB0 (1M): %.2fms -> %.2fms (%.2fx faster)\n",
                   m[2], m[3], m[3] > 0 ? m[2]/m[3] : 0.0);
            printf("         v52 AI transfer Loop #1 (512k scans):  %.2fms -> %.2fms (%.2fx faster)\n",
                   m[4], m[5], m[5] > 0 ? m[4]/m[5] : 0.0);
            printf("         v52 AI transfer Loop #2 (512k scans):  %.2fms -> %.2fms (%.2fx faster)\n",
                   m[6], m[7], m[7] > 0 ? m[6]/m[7] : 0.0);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v52_speedup_suite", rc);
        }
    }

    // 26. v53 max-safe speedup suite & Before->After microbenchmarks
    {
        ++total;
        auto fn = reinterpret_cast<V53TestFn>(GetProcAddress(dll, "fm2006_test_v53_speedup_suite"));
        double m[10] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v53_speedup_suite");
            printf("         v53 FindFirstFileExW LargeFetch (kits): %.2fms -> %.2fms (%.2fx faster)\n",
                   m[0], m[1], m[1] > 0 ? m[0]/m[1] : 0.0);
            printf("         v53 FM_STRING::operator== 0xC4FA90 (1M):%.2fms -> %.2fms (%.2fx faster)\n",
                   m[2], m[3], m[3] > 0 ? m[2]/m[3] : 0.0);
            printf("         v53 hash_utf16 0x00C4E6B0 (500k):      %.2fms -> %.2fms (%.2fx faster)\n",
                   m[4], m[5], m[5] > 0 ? m[4]/m[5] : 0.0);
            printf("         v53 PERSON::is_foreign 0xA25680 (1M):  %.2fms -> %.2fms (%.2fx faster)\n",
                   m[6], m[7], m[7] > 0 ? m[6]/m[7] : 0.0);
            printf("         v53 CLUB::wants_player 0xA2B8C0 (500k):%.2fms -> %.2fms (%.2fx faster)\n",
                   m[8], m[9], m[9] > 0 ? m[8]/m[9] : 0.0);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v53_speedup_suite", rc);
        }
    }

    // 27. v54 O(1) shadow hash indexes + SSE2 CLUB::wants_person + Loop #2 hoist
    {
        ++total;
        auto fn = reinterpret_cast<V54TestFn>(GetProcAddress(dll, "fm2006_test_v54_speedup_suite"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v54_speedup_suite");
            printf("         v54 STRING_POOL O(1) index (120k+120k):  %.2fms -> %.2fms (%.2fx faster)\n",
                   m[0], m[1], m[1] > 0 ? m[0]/m[1] : 0.0);
            printf("         v54 SYM_MAP 0xC58E00 O(1) (120k hits):   %.2fms -> %.2fms (%.2fx faster)\n",
                   m[2], m[3], m[3] > 0 ? m[2]/m[3] : 0.0);
            printf("         v54 CLUB::wants_person 0xA2B4A0 (500k):  %.2fms -> %.2fms (%.2fx faster)\n",
                   m[4], m[5], m[5] > 0 ? m[4]/m[5] : 0.0);
            printf("         v54 Loop #2 hoisted club filter (256k):  %.2fms -> %.2fms (%.2fx faster)\n",
                   m[6], m[7], m[7] > 0 ? m[6]/m[7] : 0.0);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v54_speedup_suite", rc);
        }
    }

    // 28. v55 Ukraine Druha Liha balanced multi-tier amateur promotion lottery
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v55_ukr_lottery"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v55_ukr_lottery");
            printf("         v55 UKR 1000-yr Monte Carlo (190 pool):  %.0f/190 distinct promoted | top=%.1f%% mid=%.1f%% grass=%.1f%% (w-ratio=%.2fx)\n",
                   m[0], m[1], m[2], m[3], m[4]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v55_ukr_lottery", rc);
        }
    }

    // 29. v55 SSE2 2D Blit kernels (0x00D14E80 + 0x00CAB1E6) + AI Club Helpers
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v55_2d_blit_sse2"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v55_2d_blit_sse2");
            printf("         v55 0x00D14E80 1080p x8 SSE2+0skip:      %.2fms -> %.2fms (%.2fx faster)\n",
                   m[0], m[1], m[1] > 0 ? m[0]/m[1] : 0.0);
            printf("         v55 0x00CAB1E6 1080p x8 tiled SSE2:      %.2fms -> %.2fms (%.2fx faster)\n",
                   m[2], m[3], m[3] > 0 ? m[2]/m[3] : 0.0);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v55_2d_blit_sse2", rc);
        }
    }

    // 30. v55 .cmt In-Memory Read/Write RAM-Disk (coherency, flush, eviction & I/O bench)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v55_cmt_ramdisk"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v55_cmt_ramdisk");
            printf("         v55 .cmt RAM-Disk 2,000 open/rw/close:   %.2fms -> %.2fms (%.1fx faster)\n",
                   m[0], m[1], m[1] > 0 ? m[0]/m[1] : 0.0);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v55_cmt_ramdisk", rc);
        }
    }

    // 31. v56 L3 Flat 18-Bucket Index (dual-nat EU passport, boundary rep/caps, invalidation & Loop #1/#2 bench)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v56_bucket_index"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v56_bucket_index");
            printf("         v56 Loop #1 (524k scattered, no_forgn=1): %.2fms -> %.2fms (%.2fx faster)\n",
                   m[0], m[1], m[1] > 0 ? m[0]/m[1] : 0.0);
            printf("         v56 Loop #2 (524k scattered, rep+pos):    %.2fms -> %.2fms (%.2fx faster | L3 skip=%.1f%% | build16k=%.2fms)\n",
                   m[2], m[3], m[3] > 0 ? m[2]/m[3] : 0.0, m[5], m[4]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v56_bucket_index", rc);
        }
    }

    // 32. v57 AI Perf & Staff Index (MRU cache, pre-RNG L3 Loop #1, eval helpers, L3 Staff Loop #3)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v57_ai_perf_and_staff"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v57_ai_perf_and_staff");
            printf("         v57A Loop #1 MRU+preRNG (524k, nf=0):    %.2fms -> %.2fms (%.2fx faster vs v56)\n",
                   m[0], m[1], m[1] > 0 ? m[0]/m[1] : 0.0);
            printf("         v57C Loop #3 Staff L3 (1.05M scattered):  %.2fms -> %.2fms (%.2fx faster | L3 skip=%.1f%% | build32k=%.2fms)\n",
                   m[2], m[3], m[3] > 0 ? m[2]/m[3] : 0.0, m[4], m[5]);
            printf("         v57B NON_PLAYER wants_person (500k):      %.2fms -> %.2fms (%.2fx faster)\n",
                   m[6], m[7], m[7] > 0 ? m[6]/m[7] : 0.0);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v57_ai_perf_and_staff", rc);
        }
    }

    // 33. v58 Ukraine Druha Liha Pyramid Fix (5/5 vtable targets, 2x10 audit gate, A/B names & 3-letter codes)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v58_ukraine_druha_liha"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v58_ukraine_druha_liha");
            printf("         v58 UKR Druha Liha: %.0f groups x %.0f teams = %.0f rounds / %.0f matches per group (A/B names OK)\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v58_ukraine_druha_liha", rc);
        }
    }

    // 34. v58 .cmt Read-Only ("rb") RAM-Disk Virtual Open (0 disk flush, header_base parity & 3,000-cycle bench)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v58_cmt_read_ramdisk"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v58_cmt_read_ramdisk");
            printf("         v58 .cmt rb RAM-Disk 3,000 open/read/close: %.2fms -> %.2fms (%.1fx faster)\n",
                   m[0], m[1], m[2]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v58_cmt_read_ramdisk", rc);
        }
    }

    // 35. v59 HD 2D++ Broadcast Renderer (Z-order, trapezoidal nets/wave, BT.601 luma, unified static cache, D2D recovery)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v59_hd2d_broadcast"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v59_hd2d_broadcast");
            printf("         v59 HD 2D++ broadcast: steady=%.2fms/frame | cache_rebuilds=%.0f (0 steady-state) | 0 COM leaks\n",
                   m[0], m[1]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v59_hd2d_broadcast", rc);
        }
    }

    // 36. v59.1 20 Stadium Archetypes, 5 Mow Patterns, Pitch Quality, Bench/Medic Non-Overlap & Symmetric Nets
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v591_stadiums_and_alignment"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v591_stadiums_and_alignment");
            printf("         v59.1 HD 2D++ polish: %.0f archetypes | %.0f mow patterns | steady=%.2fms/frame | 0 steady rebuilds\n",
                   m[0], m[1], m[2]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v591_stadiums_and_alignment", rc);
        }
    }

    // 37. v60 Russia Season 2 Rollover Fixes + 50 Regional/Reputation HD 2D++ Stadiums
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v60_rus_and_50_stadiums"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v60_rus_and_50_stadiums");
            printf("         v60 RUS+HD2D: %.0f RUS patches | %.0f/50 stadium variants across %.0f regions | steady=%.2fms/frame | 0 steady rebuilds\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v60_rus_and_50_stadiums", rc);
        }
    }

    // 38. v61 Russia Feb 2024/2025 -> June 2024 Start & Eurocups + UEFA 323 Clubs Variant A + FinanceSync (Module 22)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v61_rusfeb_uefa_fin"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v61_rusfeb_uefa_fin");
            printf("         v61 RUS+UEFA+FIN: %.0f RUS patches | %.0f UEFA clubs | EPL Villa sync=+£%.1fM/yr int | 2.BL Schalke=+£%.1fM/yr int\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v61_rusfeb_uefa_fin", rc);
        }
    }

    // 39. v62 Universal Currency Scaling (x2.80 all 53 currencies incl. GBP/EUR/USD) + Reverse Input + Cross-Rate Invariance
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v62_currency_scale_and_econ"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v62_currency_scale_and_econ");
            printf("         v62 CURRENCY+ECON: mult=%.2fx | Haaland=€%.1fM / £%.1fM | Haaland wage=€%.0fk/wk | reverse-input & cross-rate OK\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v62_currency_scale_and_econ", rc);
        }
    }

    // 40. v0.2-exp VAR System (Module 24): League Filter, Anti-Spoiler False Checks, FSM Hold/Verdict & HD 2D++ TV Overlay
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v63_var_system"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v63_var_system");
            printf("         v0.2 VAR (Mod %.0f): false_check_rate=%.2f%% (10k rolls) | HD2D+VAR steady=%.2fms/frame | extra_rebuilds=%.0f | 0 COM leaks\n",
                   m[3], m[0], m[1], m[2]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v63_var_system", rc);
        }
    }

    // 41. v0.2-exp Phase 1: UEFA Euro-24 (6x4 + 4 best 3rd -> R16, all 15 UEFA combos) + Multi-Host (2..5+ nations)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v64_phase1_euro24_multihost"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v64_phase1_euro24_multihost");
            printf("         v0.2 Phase 1 (Euro-24 + Multi-Host): %.0f teams | %.0f/15 UEFA R16 combos (0 rematches) | Euro28 hosts=%.0f (auto=%.0f)\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v64_phase1_euro24_multihost", rc);
        }
    }

    // 42. v0.2-exp Phase 2: FIFA World Cup 48 (12x4 + 8 best 3rd -> R32, all 495/495 combos) + Multi-Host 2026/2030/2034+
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v65_phase2_wc48_multihost"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v65_phase2_wc48_multihost");
            printf("         v0.2 Phase 2 (WC-48 + Multi-Host): %.0f teams | %.0f/495 R32 combos (0 rematches) | WC26 hosts=%.0f | WC30 hosts=%.0f\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v65_phase2_wc48_multihost", rc);
        }
    }

    // 43. v0.2-exp Phase 3: UCL-36 & UEL-36 Swiss League Phase (4 pots x 9, 8 MDs = 144 matches) + 24-team Paired KO
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v66_phase3_ucl_uel_36"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v66_phase3_ucl_uel_36");
            printf("         v0.2 Phase 3 (UCL-36 & UEL-36 Swiss): %.0f matches/season (10 runs) | same_nat=%.0f | max_foreign=%.0f | max_HA_streak=%.0f\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v66_phase3_ucl_uel_36", rc);
        }
    }

    // 44. v0.2-exp Phase 4: UECL-36 on 1301398 (6 pots x 6, 6 MDs = 108 matches) + 55-Nation 3-Tier Access List + 2 EPS + VAR Sync
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v67_phase4_uecl36_3tier"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v67_phase4_uecl36_3tier");
            printf("         v0.2 Phase 4 (UECL-36 + 3-Tier UEFA): %.0f matches (6 MDs, 3H+3A) | %.0f UEFA nations | %.0f UECL slots | same_nat=%.0f | VAR sync OK\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v67_phase4_uecl36_3tier", rc);
        }
    }

    // 45. v0.2-exp Crash-Fix Regression Suite: Re-entrant VEH Guard, CONCACAF Dynamic Stage 0 (N=24..34) & Multi-Host Confed Count
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v67_crashfix_guards"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v67_crashfix_guards");
            printf("         v0.2 CrashFix: nested VEH %.0f/3 OK | CONCACAF N=24..34 (%.0f plans; WC26 N=32 -> %.0fm R0 + %.0f R1 byes) | 0 popups\n",
                   m[3], m[0], m[1], m[2]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v67_crashfix_guards", rc);
        }
    }

    // 46. Block 0A + 0B Regression Suite: CrashShield (0x00B0096A / 0x00B44BF0) + 3-Tier 108-Club Validator (UCL/UEL/UECL-36)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v68_block0_eurocup_108_and_crashshield"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v68_block0_eurocup_108_and_crashshield");
            printf("         Block 0 (CrashShield + 3x36 Eurocups): %.0f/108 unique D1 clubs | ITA=%.0f GER=%.0f (EPS) | overlaps/traps=%.0f\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v68_block0_eurocup_108_and_crashshield", rc);
        }
    }

    // 47. Block 2 + Block 3: Global B-Teams (42 verified independent pairs) + FinanceSync [TEAM+0x54] fix
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v69_bteams_and_finsync_fix"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v69_bteams_and_finsync_fix");
            printf("         Block 2+3 (BTeams + FinSync): %.0f pairs (0 FP) | BL Lev=+£%.2fM/yr vs 2.BL Koln=+£%.2fM/yr (was £%.2fM/yr bug!)\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v69_bteams_and_finsync_fix", rc);
        }
    }

    // 48. Block 5 (Downloads v0.2 ONLY): Youth Package (Phase Y1 U21-16 + Y2 48-cap + Y3 UYL/U20WC & Save/Load Gate)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v70_youth_y1_y2_y3"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v70_youth_y1_y2_y3");
            printf("         Block 5 (Youth Y1+Y2+Y3): U21=%.0ft | protected_wk=%.0f/12 | UYL=%.0fm | U20WC=%.0ft (sidecar CRC OK)\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v70_youth_y1_y2_y3", rc);
        }
    }

    // 49. Block 6A + 6B (Downloads v0.2): HD 2D++ 30 Iconic World Stadiums + v0.2 Runtime UI Strings (RU/EN)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v71_hd2d_real_stadiums"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v71_hd2d_real_stadiums");
            printf("         Block 6A+6B (Iconic Stadiums + UI): %.0f/30 iconic | steady=%.2fms/frame | extra_rebuilds=%.0f | %.0f langs (1301398/0xA9/0xA8)\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v71_hd2d_real_stadiums", rc);
        }
    }

    // 50. Block 1 Live Fixes Regression Suite (Downloads v0.2 ONLY): 1A (0-based D1 + 1 Vaduz) + 1B (UEL R1) + 1C (0xA9/0xA8) + 1D (0x0110D2BC shield)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v72_block1_v02_live_fixes"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v72_block1_v02_live_fixes");
            printf("         Block 1 (1A..1D): D1_lvl=%.0f (0 D2 leaks) | LIE=%.0f (FC Vaduz) | UEL_R1_fill=%.0f | shields=%.0f\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v72_block1_v02_live_fixes", rc);
        }
    }

    // 51. EuroPrizes + Strict LIE + 2024/25 FIFA Rankings + Past-Winner COMP_HISTORY + R16 (0xA5) + Reserve Team Guard
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v73_prizes_lie_fifa_winner_guard"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v73_prizes_lie_fifa_winner_guard");
            printf("         v0.2 Polish: Champ GBP int (UCL=%.2fM > UEL=%.2fM > UECL=%.2fM) | FIFA ARG=%.0f | LIE=0 UCL/UEL | Hist+R16+Guard OK\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v73_prizes_lie_fifa_winner_guard", rc);
        }
    }

    // 52. Pre-Release v0.2 Audit Fixes: UCL 29+7 modern allocation, 0 Lugano leaks, 14 clean stage names, VAR lvl=255 fix, BTeams +0x74 fix
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v74_ucl_alloc_noleak_names_var_bteams"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v74_ucl_alloc_noleak_names_var_bteams");
            printf("         Pre-Release Audit: UCL=%.0f dir + %.0f qual(->7) | 0 Lugano leak | %.0f stage names | VAR lvl=255=%.0f | BTeams +0x74 OK\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v74_ucl_alloc_noleak_names_var_bteams", rc);
        }
    }

    // 53. Euro U-21 (150783) 16-Team Crash Fix: COMP_YOUTH_FILL no-truncate (16->16) + deferred 8-team QF->SF->Final bracket
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v75_u21_euro16_fill_and_ko"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v75_u21_euro16_fill_and_ko");
            printf("         U21-16 Fix: in16->out=%.0f (0 trunc) | in8+pool->out=%.0f (backfill=%.0f) | QF=%.0f teams (0 QF/SF rematches)\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v75_u21_euro16_fill_and_ko", rc);
        }
    }

    // 54. June 15, 2026 Crash + ABA Fix: UECL vt[69], CLUB/NATION +0x20/+0x30, cmt_ramdisk & mmap ABA guard
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v76_uecl_vt69_clubstr_cmtram_aba"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v76_uecl_vt69_clubstr_cmtram_aba");
            printf("         UECL+ABA Fix: vt[%.0f]=0x01122E60 | CLUB/NAT +0x20/+0x30=%.0f | ABA aliases=%.0f | pl_hist guard=%.0f\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v76_uecl_vt69_clubstr_cmtram_aba", rc);
        }
    }

    // 55. July 1, 2028 Crash Fix: CLUB_FINANCE_BASE::calc_wage_budget (0x008ABFA2) NULL-div PIC stub
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v77_cf_nulldiv_guard_008ABFA2"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v77_cf_nulldiv_guard_008ABFA2");
            printf("         CF NULL-Div Guard (0x008ABFA2): stub=%.0fB | null/low catches=%.0f | rep<=%.0f skip, rep>=%.0f cont\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v77_cf_nulldiv_guard_008ABFA2", rc);
        }
    }

    // 56. Active Playable League Euro Clubs Fix: COMP_ACTIVE (+0xB8 via vt[+0xF4]) vs Inactive COMP (+0x74)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v78_active_league_euro_clubs"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v78_active_league_euro_clubs");
            printf("         Active-League Euro Fix: UCL_dir=%.0f | active ENG clubs: UCL=%.0f UEL=%.0f UECL=%.0f (0 OOB, 0 Reserve/D2)\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v78_active_league_euro_clubs", rc);
        }
    }

    // 57. v0.2.0-beta.3 Regression Suite: Eurocups 4/4/4 Qual & 55/55 UEFA + WC-48 + Euro-24 Pl/Cal + NT Staff (0x009E5A90)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v79_v020_beta3_fixes"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v79_v020_beta3_fixes");
            printf("         v0.2.0-beta.3: UEFA=%.0f/55 (4/4/4 qual, 0x400A) | WC48 viol=%.0f (min_gap=%.0fd, SF<Fin) | Euro24 QF->Fin=%.0fd | NT Staff OK\n",
                   m[0], m[1], m[3], m[2]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v79_v020_beta3_fixes", rc);
        }
    }

    // 58. v0.3.0 Living World (InactiveLeagueSim Module 32) + Spring-Autumn + [3DViewer] 10s Debounce & Early Release
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v80_living_world_and_3dviewer"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v80_living_world_and_3dviewer");
            printf("         v0.3.0 LivingWorld: 100yr upsets(L=%.0f%%[3-6] Cup=%.0f%%[18-26] LCup=%.0f%%[24-32]) in %.2fms | Spring-Autumn+10sDebounce OK\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v80_living_world_and_3dviewer", rc);
        }
    }

    // 59. v0.3.0-beta.1 Block 1: HD 2D++ Exact Yardx10 Penalty Box (3 stadium sizes), Ball-in-Net Containment, Z-Order & Corners
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v81_hd2d_pitch_net_corners"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v81_hd2d_pitch_net_corners");
            printf("         v0.3.0 HD 2D++ Geom: %.0f pitch sizes | box err=%.4fpx | %.0f/4 corners visible | net clamp+Z-order OK\n",
                   m[0], m[1], m[2]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v81_hd2d_pitch_net_corners", rc);
        }
    }

    // 60. v0.3.0-beta.1 Part II: UEFA 2024/25 4/4/4 Qualifying Ladders, Tue/Thu/Thu Weekdays, Russian Suspension & Geopolitical Separation
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v82_uefa_2024_25_qual_and_geo"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v82_uefa_2024_25_qual_and_geo");
            printf("         v0.3.0 UEFA 24/25: %.0f qual slots (Tue/Thu/Thu) | RUS=%.0f | Q1_max/nat=%.0f | same_nat+geo_viol=%.0f\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v82_uefa_2024_25_qual_and_geo", rc);
        }
    }

    // 61. v0.3.0-beta.1 Surgical Fix: UCL vt[69] 52-Slot LP Trigger, UEL/UECL Strict Thu MD1-MD8 Calendar (6 Seasons), & Strict D1/Cup Guard
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v83_ucl_lp_uel_thu_and_tails"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v83_ucl_lp_uel_thu_and_tails");
            printf("         v0.3.0 UCL LP + UEL Thu: %.0f/48 UEL Thu MDs | %.0f/36 UECL Thu MDs | min_gap=%.0fd | D2_non_cup_leaks=%.0f\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v83_ucl_lp_uel_thu_and_tails", rc);
        }
    }

    // 62. v0.3.0-beta.1 Block 2: Headless Harness Validator + ALL 6 Deliberately-Failing Negative Cases
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v84_headless_harness_negatives"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v84_headless_harness_negatives");
            printf("         v0.3.0 CMD Harness Validator: baseline=PASS | negative fault detectors caught=%.0f/%.0f\n",
                   m[1], m[2]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v84_headless_harness_negatives", rc);
        }
    }

    // 63. v0.3.0-beta.1 Reference CMD Harness: 7 Negative Detectors (incl. CWC) + 12/12 Spring-Autumn June 15 yr-1 (fast <10ms)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v85_ref_cmd_harness"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v85_ref_cmd_harness");
            printf("         v0.3.0 Ref CMD Harness: neg_detectors=%.0f/7 (incl. CWC) | SA_june15_yr-1=%.0f/12 | fast=OK\n",
                   m[0], m[1]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v85_ref_cmd_harness", rc);
        }
    }

    // 64. v0.3.0-beta.1 Post-Audit Surgical Fixes: Swiss 200-Case Dense Stress (0 fails), Serbia D2=5776050, WC-48 Multi-Confed Draw
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v86_swiss_stress_and_fixes"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v86_swiss_stress_and_fixes");
            printf("         v0.3.0 Post-Audit Fixes: Swiss_200_fails=%.0f (worst=%.2fms) | SRB_D2=5776050(ok=%.0f) | WC48_confed_viol=%.0f\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v86_swiss_stress_and_fixes", rc);
        }
    }

    // 65. v0.4.0-beta Module 33: Native HiDPI UI Scaling (1.0x..3.0x mouse round-trip, 4K overlay RECT sync, [Display] INI persistence)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v04_display_hidpi"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v04_display_hidpi");
            printf("         v0.4 HiDPI Display: %.0f mouse round-trips (err=%.0f) | 4K overlay RECT=%.0f | [Display] INI=%.0f\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v04_display_hidpi", rc);
        }
    }

    // 66. v0.4.0-beta Module 34: Save Armor Mandatory Negative Tests (Disk-Full + 100ms AV Retry + 5s AV Abort + 2.5 GiB 64-bit Seek)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v04_save_armor_negative"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v04_save_armor_negative");
            printf("         v0.4 Save Armor: disk_full_safe=%.0f | AV_100ms_retry_att=%.0f | AV_5s_abort_safe=%.0f | seek64=%.0f MiB\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v04_save_armor_negative", rc);
        }
    }

    // 67. v0.4.0-beta Module 35: Modern Match Rules (5-in-3 Windows, HT Free, ET Bonus, 500-Match AI, 26-Man Squad, UEFA Homegrown)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v04_match_rules_and_hg"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v04_match_rules_and_hg");
            printf("         v0.4 MatchRules: 5in3+HT+ET=%.0f | AI_500m_viol=%.0f | Squad26_ser=%.0f | UEFA_HG_Art45=%.0f\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v04_match_rules_and_hg", rc);
        }
    }

    // 68. v0.4.0-beta Module 36: Optional [MatchEngine] & [Development] (Default OFF + 10-Season Stat Benchmark)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v04_me_dev_10yr"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v04_me_dev_10yr");
            printf("         v0.4 ME+Dev 10yr: goals/m=%.2f | 20s_2034(van->tuned)=%.0f->%.0f | top100_CA=%.1f | default_OFF=OK\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v04_me_dev_10yr", rc);
        }
    }

    // 69. v0.4.0-beta Modules 24+37: Real VAR ReduceRefErrors (500 Matches) + HoF Dual-Job + Retiring History + Japan + 40K config.xml
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v04_var_ref_and_legacy"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v04_var_ref_and_legacy");
            printf("         v0.4 VAR+Legacy: 500m_ref_err(0->1)=%.0f->%.0f | HoF+Retire+JPN=%.0f | cfg_xml_40k=%.0f\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v04_var_ref_and_legacy", rc);
        }
    }

    // 70. v0.4.0-beta Modules 29/38/39/40/41: Multi-Pos, 56 B-Teams, Euro-2028 Clean, Menu Live BG, HD 2D++ Audio & EXE SHA-256
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v04_ui_bteams_euro28_menu_audio_sec"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v04_ui_bteams_euro28_menu_audio_sec");
            printf("         v0.4 Polish+Sec: MP+BTeams(%.0f)+E28=%.0f | MenuBG+Audio=%.0f | SHA256_ExeCheck=%.0f\n",
                   m[1], m[0], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v04_ui_bteams_euro28_menu_audio_sec", rc);
        }
    }

    // 71. v0.4.1-beta ANA-01 & ANA-02: Zero-Mutation Parity + 500-Match Independent xG Calibration (<= 8% error)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v041_ana01_ana02_xg_calibration"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v041_ana01_ana02_xg_calibration");
            printf("         v0.4.1 ANA-01/02: 500m sum_xG=%.1f vs goals=%.0f (err=%.2f%% <= 8%%) | 6-feat+cone+RO=%.0f\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d (xG=%.1f goals=%.0f err=%.2f%%)\n",
                   "fm2006_test_v041_ana01_ana02_xg_calibration", rc, m[0], m[1], m[2]);
        }
    }

    // 72. v0.4.1-beta ANA-03: Sub/Red-Card person_id Isolation, NaN/OOB Guard, 5s VAR Offside Lines & UCL-36 Live Table
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v041_ana03_subs_red_nan_var_table"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v041_ana03_subs_red_nan_var_table");
            printf("         v0.4.1 ANA-03: Sub+Red_iso=%.0f | NaN_safe=%.0f | VAR_offside=+%0.0fcm | LiveTable_Top8_rank=#%.0f\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v041_ana03_subs_red_nan_var_table", rc);
        }
    }

    // 73. v0.4.1-beta ANA-04: Direct2D 1920x1080 Frame Budget Benchmark (ALL overlays ON simultaneously < 1.0 ms!)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v041_ana04_d2d_frame_budget"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v041_ana04_d2d_frame_budget");
            printf("         v0.4.1 ANA-04 D2D %.0fx%.0f: avg=%.3f ms (< 1.0 ms!) | worst=%.3f ms (ALL overlays ON)\n",
                   m[2], m[3], m[0], m[1]);
        } else {
            printf("  [FAIL] %-46s rc=%d (avg=%.3f ms worst=%.3f ms)\n",
                   "fm2006_test_v041_ana04_d2d_frame_budget", rc, m[0], m[1]);
        }
    }

    // 74. v0.4.1-beta Post-Match Broadcast Card Export (1600x960 PNG via Direct2D+WIC + structured JSON)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v041_postmatch_card_export"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v041_postmatch_card_export");
            printf("         v0.4.1 Card Export: %.0fx%.0f PNG (%.0f B) + JSON verified (ok=%.0f)\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d (%.0fx%.0f sz=%.0f)\n",
                   "fm2006_test_v041_postmatch_card_export", rc, m[0], m[1], m[2]);
        }
    }

    // 75. v0.4.1-beta Point 3: HiDPI Fractional Scroll Benchmark (1.25x/1.5x/2.0x) & Overlay Alignment
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v041_hidpi_audit"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v041_hidpi_audit");
            printf("         v0.4.1 HiDPI Scroll: 1440p@1.25x=%.2fms(HT)/%.2fms(CC) | 1440p@1.5x=%.2fms(HT)/%.2fms(CC) | 4K@2.0x=%.2fms(CC)/%.2fms(HT) | align_err=%.0fpx\n",
                   m[0], m[4], m[1], m[5], m[2], m[3], m[6]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v041_hidpi_audit", rc);
        }
    }

    // 76. v0.4.1-beta Point 5: Menu BG & HD 2D++ Audio 10-Cycle Handle-Leak + Alt+Tab + Save-Load Stress
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v041_lifecycle_leaks"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v041_lifecycle_leaks");
            printf("         v0.4.1 Lifecycle (10 cycles): dGDI=%+.0f (base=%.0f) | dUSER=%+.0f (base=%.0f) | dHandles=%+.0f (base=%.0f) | stuck_audio=%.0f\n",
                   m[0], m[4], m[1], m[5], m[2], m[6], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d (dGDI=%+.0f dUSR=%+.0f dHnd=%+.0f audio=%.0f)\n",
                   "fm2006_test_v041_lifecycle_leaks", rc, m[0], m[1], m[2], m[3]);
        }
    }

    // 77. v0.4.1-beta Point 6: Stage 4 Hotkey Swallowing, HiDPI Hit-Test, 1440p/4K D2D Budget & Card BBox
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v041_analytics_edge_cases"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v041_analytics_edge_cases");
            printf("         v0.4.1 Stage4 Edges: swallow=%.0f | HiDPI_hit=%.0f/88(max_err=%.2fpx) | 1440p=%.3f/%.3fms | 4K=%.3f/%.3fms | card_err=%.0f\n",
                   m[7], m[4], m[5], m[0], m[1], m[2], m[3], m[6]);
        } else {
            printf("  [FAIL] %-46s rc=%d (1440p=%.3fms 4K=%.3fms hit=%.0f/88 card=%.0f sw=%.0f)\n",
                   "fm2006_test_v041_analytics_edge_cases", rc, m[0], m[2], m[4], m[6], m[7]);
        }
    }

    // 78. v0.4.1-beta Point 7 L3: 5,000/5,000 Swiss + 10,000-Match Rules Fuzz + 100-Season InactiveLeagueSim
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v041_l3_stress_fuzz"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v041_l3_stress_fuzz");
            printf("         v0.4.1 L3 Stress: Swiss5000 fails=%.0f worst=%.3fms (4x9=%.3fms 6x6=%.3fms) | Fuzz10k err=%.0f | ILS100=%.3fms/s drift=%.2f%% SA=%.0f/12\n",
                   m[0], m[1], m[2], m[3], m[4], m[5], m[6], m[7]);
        } else {
            printf("  [FAIL] %-46s rc=%d (sw_fail=%.0f sw_wst=%.3fms fuzz=%.0f ils=%.3fms/s drift=%.2f%% SA=%.0f/12)\n",
                   "fm2006_test_v041_l3_stress_fuzz", rc, m[0], m[1], m[4], m[5], m[6], m[7]);
        }
    }

    // 79. v0.4.1-beta Point 7 L4: Full 15/15 Negative Fault Detector Verification Suite
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v041_neg15_suite"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v041_neg15_suite");
            printf("         v0.4.1 NegDetectors: %.0f/%.0f CAUGHT (ref_harness=%.0f/7 + v041_extended=%.0f/8)\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d (caught=%.0f/%.0f)\n", "fm2006_test_v041_neg15_suite", rc, m[0], m[1]);
        }
    }

    // 80. v0.4.1-beta Live 10-Bug Regression Suite (Native Shots, User Heatmap, Alt+LMB, Auto-VAR, Windowed, 5in3+HG, Skin)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v041_live_10bug_regressions"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v041_live_10bug_regressions");
            printf("         v0.4.1 10-Bug Regressions: shots=%.0f userHM=%.0f altLMB+VAR=%.0f(err=%.2fpx) windowed=%.0f 5in3+HG=%.0f skin=%.0f(miss=%.0f)\n",
                   m[0], m[1], m[2], m[7], m[3], m[4], m[5], m[6]);
        } else {
            printf("  [FAIL] %-46s rc=%d (shots=%.0f hm=%.0f alt=%.0f win=%.0f rules=%.0f skin=%.0f/%.0f)\n",
                   "fm2006_test_v041_live_10bug_regressions", rc, m[0], m[1], m[2], m[3], m[4], m[5], m[6]);
        }
    }

    // 81. v0.4.1-beta Live UEFA Homegrown 0x00A51080 Hook & Real Madrid pl_hist + MrHgResultCache Hygiene
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v041_live_uefa_homegrown_hook"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v041_live_uefa_homegrown_hook");
            printf("         v0.4.1 UEFA HG Live(0xA51080)+Cache: db=%.0f RealMadrid HGC=%.0f HGN=%.0f neg_ok=%.0f/4 ListA=%.0f/25 idx=%.0f\n",
                   m[0], m[1], m[2], m[3], m[4], m[5]);
        } else {
            printf("  [FAIL] %-46s rc=%d (db=%.0f HGC=%.0f HGN=%.0f)\n",
                   "fm2006_test_v041_live_uefa_homegrown_hook", rc, m[0], m[1], m[2]);
        }
    }

    // 82. v0.4.1.2 Item 1: Match Top Header WCAG 2.1 Contrast Guard (8 clubs + full dead-zone sweep)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0412_match_header_contrast"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v0412_match_header_contrast");
            printf("         v0.4.1.2 Header WCAG: clubs=%.0f/8 minCR=%.2f:1 sweepMinCR=%.2f:1 (dark=%.0f light=%.0f)\n",
                   m[0], m[1], m[2], m[3], m[4]);
        } else {
            printf("  [FAIL] %-46s rc=%d (minCR=%.2f sweep=%.2f)\n",
                   "fm2006_test_v0412_match_header_contrast", rc, m[1], m[2]);
        }
    }

    // 83. v0.4.1.2 Item 2: Calibrated PPDA Multi-Match Cohort (6.0-14.0 median + def==0 safety)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0412_ppda_calibration"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v0412_ppda_calibration");
            printf("         v0.4.1.2 PPDA(%.0f matches): median=%.2f (HighPress=%.2f MidBlock=%.2f LowBlock=%.2f)\n",
                   m[4], m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d (med=%.2f hi=%.2f mid=%.2f lo=%.2f)\n",
                   "fm2006_test_v0412_ppda_calibration", rc, m[0], m[1], m[2], m[3]);
        }
    }

    // 84. v0.4.1.2 Item 3: FM 2008 8.0.2 Match Engine Preset (preset=fm08, 100-match balance)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0412_fm08_engine_preset"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v0412_fm08_engine_preset");
            printf("         v0.4.1.2 ME preset=fm08 (%.0fm): goals=%.2f/m GK_save=%.1f%% NaN=%.0f (vanilla=%.2f modern=%.2f)\n",
                   m[4], m[0], m[1], m[5], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d (fm08_g=%.2f gk=%.1f%%)\n",
                   "fm2006_test_v0412_fm08_engine_preset", rc, m[0], m[1]);
        }
    }

    // 85. v0.4.1.2 Item 4: Preferred Moves (PPM) people_db.dat Integrity & 48-Bit Hygiene
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0412_ppm_db_integrity"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v0412_ppm_db_integrity");
            printf("         v0.4.1.2 PPM DB: ok=%.0f size=%.1fMB recs=%.0f bits=%.0f invalid=%.0f\n",
                   m[0], m[1], m[2], m[3], m[4]);
        } else {
            printf("  [FAIL] %-46s rc=%d (ok=%.0f size=%.1fMB)\n",
                   "fm2006_test_v0412_ppm_db_integrity", rc, m[0], m[1]);
        }
    }

    // 86. v0.4.1.2 Item 5: Skin v3.2 + 3 Curated Color Themes Switch & Header Overlays
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0412_skin_v32_themes"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v0412_skin_v32_themes");
            printf("         v0.4.1.2 Skin v%.1f: themes_switched=%.0f/3 header_png=%.0f/2\n",
                   m[2], m[0], m[1]);
        } else {
            printf("  [FAIL] %-46s rc=%d (themes=%.0f/3 overlays=%.0f/2)\n",
                   "fm2006_test_v0412_skin_v32_themes", rc, m[0], m[1]);
        }
    }

    // 87. v0.4.1.2 Item 6: Instant Result (3 Plans, Rollback, Knockout Guard, Zero Leaks)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0412_instant_result_plans"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v0412_instant_result_plans");
            printf("         v0.4.1.2 InstantResult: rotate_swaps=%.0f cond_saved=+%.1f%% rollback=%.0f dGDI=%+.0f dUSER=%+.0f dHnd=%+.0f\n",
                   m[0], m[1], m[2], m[3], m[4], m[5]);
        } else {
            printf("  [FAIL] %-46s rc=%d (swaps=%.0f rb=%.0f dGDI=%.0f dUSER=%.0f)\n",
                   "fm2006_test_v0412_instant_result_plans", rc, m[0], m[2], m[3], m[4]);
        }
    }

    // 88. v0.4.1.2 Turbo Instant Result (90' < 3s, 0 HT Freeze, HighlightMode+ESC Rollback, Skip-2D Render)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0412_instant_result_turbo_bench"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v0412_instant_result_turbo_bench");
            printf("         v0.4.1.2 TurboIR (90'): %.2fms (<3000ms) frames=%.0f ht_adv=%.0f full_rb=%.0f skip2D=%.0f\n",
                   m[0], m[1], m[2], m[3], m[4]);
        } else {
            printf("  [FAIL] %-46s rc=%d (ms=%.2f frames=%.0f ht=%.0f rb=%.0f skip2D=%.0f)\n",
                   "fm2006_test_v0412_instant_result_turbo_bench", rc, m[0], m[1], m[2], m[3], m[4]);
        }
    }

    // 89. v0.4.1.3 Instant Result Smart Batched Auto-Substitutions (3 Plans, Injury, GK Guard, 5-in-3, 0 Leaks)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0412_instant_result_autosubs"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v0412_instant_result_autosubs");
            printf("         v0.4.1.3 IR AutoSubs: Off(Win=%.0f Def=%.0f Rot=%.0f <=5) Friendly(Rot=%.0f Win=%.0f <=12) inj+GK=1 rb=1 dGDI=%+.0f dUSER=%+.0f dHnd=%+.0f\n",
                   m[0], m[1], m[2], m[3], m[4], m[5], m[6], m[7]);
        } else {
            printf("  [FAIL] %-46s rc=%d (win=%.0f def=%.0f rot=%.0f)\n",
                   "fm2006_test_v0412_instant_result_autosubs", rc, m[0], m[1], m[2]);
        }
    }

    // 90. v0.5.0 DoF Mode: Mode=manager 100% Zero-Hook Vanilla Isolation
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v050_dof_manager_isolation"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v050_dof_manager_isolation");
            printf("         v0.5.0 DoF Isolation: Mode=manager hooks=%.0f active=%.0f lock=%.0f key=%.0f boost=%.0f\n",
                   m[0], m[1], m[2], m[3], m[4]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v050_dof_manager_isolation", rc);
        }
    }

    // 91. v0.5.0 DoF Mode: Watch from Box + Instant Result (HC) + Rollback + Neg#1 Stuck Holiday
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v050_dof_match_modes_rollback"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v050_dof_match_modes_rollback");
            printf("         v0.5.0 DoF MatchModes: WatchBox=%.0f InstantHC=%.0f pts=%.0f NegHoliday=CAUGHT(%.0f) rb=%.0f\n",
                   m[0], m[1], m[2], m[3], m[4]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v050_dof_match_modes_rollback", rc);
        }
    }

    // 92. v0.5.0 DoF Subsystems: Deal Grader (S..Flop), Coach Wishlist, Bosman Radar, Project Player, Calendar
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v050_dof_subsystems"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v050_dof_subsystems");
            printf("         v0.5.0 DoF Subsystems: DealGrader=%.0f/6 Wishlist=%.0f Bosman=%.0f ProjBoost=+%.0f IgnStreak=%.0f\n",
                   m[0], m[1], m[2], m[3], m[4]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v050_dof_subsystems", rc);
        }
    }

    // 93. v0.5.0 DoF 30 External Events (data/dof_events.json) + Clamp Bounds + Neg#2 AttrOOB + Neg#3 Cooldown
    {
        ++total;
        using DofEvTestFn = int (__cdecl*)(const wchar_t*, double*);
        auto fn = reinterpret_cast<DofEvTestFn>(GetProcAddress(dll, "fm2006_test_v050_dof_events_30_and_neg"));
        wchar_t ev_path[MAX_PATH] = {};
        wchar_t env_db[MAX_PATH]  = {};
        if (GetEnvironmentVariableW(L"FM2006_TEST_DB_DIR", env_db, MAX_PATH - 32) > 0) {
            wcsncpy(ev_path, env_db, MAX_PATH - 32);
            wchar_t* sl = wcsrchr(ev_path, L'\\');
            if (sl) wcscpy(sl + 1, L"dof_events.json");
        }
        if (!ev_path[0] || GetFileAttributesW(ev_path) == INVALID_FILE_ATTRIBUTES) {
            wchar_t dll_w[MAX_PATH] = {};
            MultiByteToWideChar(CP_UTF8, 0, dll_path, -1, dll_w, MAX_PATH - 32);
            wchar_t* sl = wcsrchr(dll_w, L'\\');
            if (sl) { *sl = L'\0'; _snwprintf(ev_path, MAX_PATH - 1, L"%ls\\data\\dof_events.json", dll_w); }
            else    { wcscpy(ev_path, L"data\\dof_events.json"); }
        }
        double m[8] = {};
        int rc = fn ? fn(ev_path, m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v050_dof_events_30_and_neg");
            printf("         v0.5.0 DoF Events: events=%.0f opts=%.0f clamp_viol=%.0f NegAttrOOB=CAUGHT(%.0f) NegCooldown=CAUGHT(%.0f)\n",
                   m[0], m[1], m[2], m[3], m[4]);
        } else {
            printf("  [FAIL] %-46s rc=%d (events=%.0f opts=%.0f viol=%.0f)\n",
                   "fm2006_test_v050_dof_events_30_and_neg", rc, m[0], m[1], m[2]);
        }
    }

    // 94. v0.5.0 DoF Atomic Sidecar JSON (dof_saves/*.json + dof_career.json + Corrupt Recovery + 0 Leaks)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v050_dof_atomic_sidecar_json"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v050_dof_atomic_sidecar_json");
            printf("         v0.5.0 DoF SidecarJSON: atomic=%.0f corrupt_rec=%.0f hof=%.0f dGDI=%+.0f dUSER=%+.0f dHnd=%+.0f\n",
                   m[0], m[1], m[2], m[3], m[4], m[5]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v050_dof_atomic_sidecar_json", rc);
        }
    }

    // 95. v0.5.0 DoF Live Memory Resolver (Larne FC mock: StepArray, Seamus Lynch role=0x14, U23, Wishlist, Bosman, Loans, 2.80x TB)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v050_dof_live_memory_resolver"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v050_dof_live_memory_resolver");
            printf("         v0.5.0 DoF LiveBind: club=Larne FC hc=%.0f(Seamus Lynch) squad=%.0f u23=%.0f wl=%.0f bosman=%.0f loans=%.0f tb_disp=%.2fM\n",
                   m[0], m[1], m[2], m[3], m[4], m[5], m[6]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v050_dof_live_memory_resolver", rc);
        }
    }

    // 96. v0.5.0 DoF Display-Only Role Override (RU+EN) + Manager Revert + Neg#24 Raw job_role Mutation Detector
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v050_dof_display_role_override_and_neg"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v050_dof_display_role_override_and_neg");
            printf("         v0.5.0 DoF RoleDisplay: ru_en=%.0f mgr_revert=%.0f raw_job=0x%02X(UNTOUCHED) NegRawMut=CAUGHT(%.0f)\n",
                   m[0], m[1], static_cast<unsigned>(m[3]), m[2]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v050_dof_display_role_override_and_neg", rc);
        }
    }

    // 97. v0.5.0 DoF In-Game Mode Switcher + Atomic INI Persistence (Preserves All Other Sections + Neg#25)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v050_dof_mode_switcher_and_ini_atomic"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v050_dof_mode_switcher_and_ini_atomic");
            printf("         v0.5.0 DoF ModeSwitch: to_dof=%.0f to_mgr=%.0f other_ini_intact=%.0f missing_sec_ok=%.0f\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v050_dof_mode_switcher_and_ini_atomic", rc);
        }
    }

    // 98. v0.5.0 DoF Full RU Localization (30/30 Dilemmas, 0 Empty) + 3 Skin v3.2 Theme Palettes + 0 Leaks
    {
        ++total;
        using DofEvTestFn = int (__cdecl*)(const wchar_t*, double*);
        auto fn = reinterpret_cast<DofEvTestFn>(GetProcAddress(dll, "fm2006_test_v050_dof_ru_localization_and_skin_themes"));
        wchar_t ev_path[MAX_PATH] = {};
        wchar_t env_db[MAX_PATH]  = {};
        if (GetEnvironmentVariableW(L"FM2006_TEST_DB_DIR", env_db, MAX_PATH - 32) > 0) {
            wcsncpy(ev_path, env_db, MAX_PATH - 32);
            wchar_t* sl = wcsrchr(ev_path, L'\\');
            if (sl) wcscpy(sl + 1, L"dof_events.json");
        }
        if (!ev_path[0] || GetFileAttributesW(ev_path) == INVALID_FILE_ATTRIBUTES) {
            wchar_t dll_w[MAX_PATH] = {};
            MultiByteToWideChar(CP_UTF8, 0, dll_path, -1, dll_w, MAX_PATH - 32);
            wchar_t* sl = wcsrchr(dll_w, L'\\');
            if (sl) { *sl = L'\0'; _snwprintf(ev_path, MAX_PATH - 1, L"%ls\\data\\dof_events.json", dll_w); }
            else    { wcscpy(ev_path, L"data\\dof_events.json"); }
        }
        double m[8] = {};
        int rc = fn ? fn(ev_path, m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v050_dof_ru_localization_and_skin_themes");
            printf("         v0.5.0 DoF RU+Themes: events=%.0f/30 ru_opts=%.0f empty_ru=%.0f themes=%.0f/3 dGDI=%+.0f dUSER=%+.0f dHnd=%+.0f\n",
                   m[0], m[1], m[2], m[3], m[4], m[5], m[6]);
        } else {
            printf("  [FAIL] %-46s rc=%d (ev=%.0f opts=%.0f empty=%.0f)\n",
                   "fm2006_test_v050_dof_ru_localization_and_skin_themes", rc, m[0], m[1], m[2]);
        }
    }

    // 99. v0.5.0.1 DoF Auto-Lineup + Auto-Captain + Project Player Soft Priority + NegOutfieldAsGK Detector
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0501_dof_autopick_captain_projects_and_neg"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v0501_dof_autopick_captain_projects_and_neg");
            printf("         v0.5.0.1 AutoPick: xi=%.0f/11 cap_slot=%.0f proj_promoted=%.0f/2 NegOutfieldAsGK=CAUGHT(%.0f)\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v0501_dof_autopick_captain_projects_and_neg", rc);
        }
    }

    // 100. v0.5.0.1 DoF Always-On Box Lock + g_dof_ai_sub_in_progress Pass-Through + HC Use-of-Subs Auto-Subs
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0501_dof_box_lock_and_hc_autosubs"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v0501_dof_box_lock_and_hc_autosubs");
            printf("         v0.5.0.1 BoxLock+Subs: gate_ok=%.0f instant_subs=%.0f box_subs=%.0f t1_pro=%.0f' t1_caut=%.0f' rb_clean=%.0f\n",
                   m[0], m[1], m[2], m[3], m[4], m[5]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v0501_dof_box_lock_and_hc_autosubs", rc);
        }
    }

    // 101. v0.5.0.1 DoF Bosman Radar (23.05.2024->30.06.2024, 3 Contract VTs, Small-Club Fallback) + 4 Finances
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0501_dof_bosman_may23_and_finances"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v0501_dof_bosman_may23_and_finances");
            printf("         v0.5.0.1 Bosman+Fin: targets=%.0f diff=%.0fd bal=%.2fM tb=%.0fk wbud=%.0f cur_wages=%.0f\n",
                   m[0], m[1], m[2], m[3], m[4], m[5]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v0501_dof_bosman_may23_and_finances", rc);
        }
    }

    // 102. v0.5.0.1 DoF Real Native HC Sack (Comp+Caretaker+Shield=6) + Post-Match Digest + Proj Mins/3+Ign + Wishlist
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0501_dof_native_sack_digest_and_mechanics"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v0501_dof_native_sack_digest_and_mechanics");
            printf("         v0.5.0.1 Sack+Digest+WL: comp=%.0f shield=%.0f proj_mins=%.0f' ign_streak=%.0f wl_ok=%.0f win_pen=%.0f\n",
                   m[0], m[1], m[2], m[3], m[4], m[5]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v0501_dof_native_sack_digest_and_mechanics", rc);
        }
    }

    // 103. v0.5.0.2 DoF Real Head Coach Formation (4-4-2->4-2-3-1) + Sliders (ATT/DIR/PRS) + Manager/Caretaker Isolation
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0502_dof_hc_tactics_and_formation"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v0502_dof_hc_tactics_and_formation");
            printf("         v0.5.0.2 HC Tactics: form_enum=%.0f(4-2-3-1) ment=%.0f pass=%.0f press=%.0f mgr_isolated=%.0f\n",
                   m[0], m[1], m[2], m[3], m[4]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v0502_dof_hc_tactics_and_formation", rc);
        }
    }

    // 104. v0.5.0.2 DoF Live CLUB_FINANCE (0x010EFE14) + Bosman 15%% Wage Cap + Accurate GK/D/DM/M/AM/ST Positions
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0502_dof_live_finance_bosman_cap_and_positions"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v0502_dof_live_finance_bosman_cap_and_positions");
            printf("         v0.5.0.2 Fin+BosCap+Pos: bal=%.0f wbud=%.0f cur_w=%.0f bos=%.0f/6 max_w=%.0f(<=15%%) roles=%.0f/6\n",
                   m[0], m[1], m[2], m[3], m[4], m[5]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v0502_dof_live_finance_bosman_cap_and_positions", rc);
        }
    }

    // 105. v0.5.0.2 DoF Idempotent Match FT Commit (Form 2/2, Shield 6->4, Digest in Journal) + UTF-8 Safe Truncation
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0502_dof_ft_commit_idempotent_and_utf8_trunc"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v0502_dof_ft_commit_idempotent_and_utf8_trunc");
            printf("         v0.5.0.2 FT+UTF8: form=%.0f/2 shield=%.0f(6->4) journal=%.0f dup_ignored=%.0f utf8_cuts=%.0f bad=%.0f\n",
                   m[0], m[1], m[2], m[3], m[4], m[5]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v0502_dof_ft_commit_idempotent_and_utf8_trunc", rc);
        }
    }

    // 106. v0.4.1.4 WC-48 & Euro-24: Podium (Final != 3rd), Neutral Host Venues, Dates >=4d & 0 CAF Collisions (100 seeds)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0414_wc48_podium_venues_dates_confed"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v0414_wc48_podium_venues_dates_confed");
            printf("         v0.4.1.4 WC48/E24: wc_gs_gap=%.0fd e24_gs_gap=%.0fd confed_viol=%.0f/100 caf_viol=%.0f/100 neut_host=%.0f fin_host=%.0f\n",
                   m[0], m[1], m[2], m[3], m[4], m[5]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v0414_wc48_podium_venues_dates_confed", rc);
        }
    }

    // 107. v0.4.1.4 UEFA 2024/25: UCL Q3 Drop-Down Save/Load-Invariant Slots + Ranks #52..#55 / San Marino (792)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0414_uefa_q3_dropdown_and_ranks52_55"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v0414_uefa_q3_dropdown_and_ranks52_55");
            printf("         v0.4.1.4 UEFA: bot4_ucl_q1=%.0f/4 bot4_uecl_q1=%.0f/8 q2_cp=%.0f q2_lp=%.0f (Save/Load-invariant)\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v0414_uefa_q3_dropdown_and_ranks52_55", rc);
        }
    }

    // 108. v0.4.1.4 HD 2D++ Highlights: Net Wobble ~1.35s (No Re-Pin) + Post-1st-Goal Tick Interval Reset
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0414_hd2d_net_wobble_and_highlights_reset"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v0414_hd2d_net_wobble_and_highlights_reset");
            printf("         v0.4.1.4 HD2D: net_settle=%.2fs max_stall_iv=%.3fs post_hl_iv=%.3fs\n",
                   m[0], m[1], m[2]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v0414_hd2d_net_wobble_and_highlights_reset", rc);
        }
    }

    // 109. v0.4.1.4 Russia FNL Relegation 5->3 (23 patches) + B-Team Late Relegation Popup Suppressor (0x00B0A519)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0414_russia_fnl_rel3_and_bteam_popup_guard"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v0414_russia_fnl_rel3_and_bteam_popup_guard");
            printf("         v0.4.1.4 RUS+BT: rus_patches=%.0f fnl_rel=%.0f popup_guard_hits=%.0f\n",
                   m[0], m[1], m[2]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v0414_russia_fnl_rel3_and_bteam_popup_guard", rc);
        }
    }

    // 110. v0.4.1.4 UECL (1301398) History Screen Unlock (vtable slot[59] 0x01122E38 -> true) + LIE/SMR Gate
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0414_uecl_history_slot59"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v0414_uecl_history_slot59");
            printf("         v0.4.1.4 UECL_HIST: vt59_va=0x%08X unlocked=%.0f\n",
                   static_cast<unsigned>(m[0]), m[1]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v0414_uecl_history_slot59", rc);
        }
    }

    // 111. v0.5.0.3 DoF Docked UI Geometry (1024p/1080p/1440p/4K Zero Chrome Overlap) + Screen-Change Auto-Dismiss
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0503_dof_docked_ui_and_autodismiss"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v0503_dof_docked_ui_and_autodismiss");
            printf("         v0.5.0.3 DockedUI: res_ok=%.0f/4 chrome(H=%.0f,S=%.0f,F=%.0f) autodismiss=%.0f\n",
                   m[0], m[1], m[2], m[3], m[4]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v0503_dof_docked_ui_and_autodismiss", rc);
        }
    }

    // 112. v0.5.0.3 DoF Bosman 1-Click Profile Resolver + Dynamic Formation Wishlist (4-3-3/3-5-2/4-2-3-1) + Top-11 Sale Conflict
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0503_dof_bosman_profile_wishlist_sale"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v0503_dof_bosman_profile_wishlist_sale");
            printf("         v0.5.0.3 Profile+WL+Sale: profile_ok=%.0f wl_352_rg=%.0f wl_4231_rg=%.0f star_sale_pen=-%.0f no_fp=%.0f\n",
                   m[0], m[1], m[2], m[3], m[4]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v0503_dof_bosman_profile_wishlist_sale", rc);
        }
    }

    // 113. v0.5.0.3 DoF Season Review Grade (S..F + HoF + Clamped +12%/+8% Bonus) + Native Board Shield ([TEAM+0xF0]+0x24)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0503_dof_season_grade_and_native_shield"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v0503_dof_season_grade_and_native_shield");
            printf("         v0.5.0.3 Season+Shield: S=%.0f(+%.0f%%) A=+%.0f%% F=%.0f native_shield=2200->%.0f fan=%.0f%%\n",
                   m[0], m[1], m[2], m[3], m[4], m[5]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v0503_dof_season_grade_and_native_shield", rc);
        }
    }

    // 114. v0.5.0.3 DoF 234-Event Bilingual Catalog Full Audit (234 Unique, 0 Empty, 0 Free-Lunch, 0 OOB, <15ms Parse)
    {
        ++total;
        using DofEvTestFn = int (__cdecl*)(const wchar_t*, double*);
        auto fn = reinterpret_cast<DofEvTestFn>(GetProcAddress(dll, "fm2006_test_v0503_dof_events_234_full_audit"));
        wchar_t ev_path[MAX_PATH] = {};
        wchar_t env_db[MAX_PATH]  = {};
        if (GetEnvironmentVariableW(L"FM2006_TEST_DB_DIR", env_db, MAX_PATH - 32) > 0) {
            wcsncpy(ev_path, env_db, MAX_PATH - 32);
            wchar_t* sl = wcsrchr(ev_path, L'\\');
            if (sl) wcscpy(sl + 1, L"dof_events.json");
        }
        if (!ev_path[0] || GetFileAttributesW(ev_path) == INVALID_FILE_ATTRIBUTES) {
            wchar_t dll_w[MAX_PATH] = {};
            MultiByteToWideChar(CP_UTF8, 0, dll_path, -1, dll_w, MAX_PATH - 32);
            wchar_t* sl = wcsrchr(dll_w, L'\\');
            if (sl) { *sl = L'\0'; _snwprintf(ev_path, MAX_PATH - 1, L"%ls\\data\\dof_events.json", dll_w); }
            else    { wcscpy(ev_path, L"data\\dof_events.json"); }
        }
        double m[8] = {};
        int rc = fn ? fn(ev_path, m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v0503_dof_events_234_full_audit");
            printf("         v0.5.0.3 Events234: count=%.0f unique=%.0f empty=%.0f free_lunch=%.0f oob=%.0f parse=%.2fms\n",
                   m[0], m[1], m[2], m[3], m[4], m[5]);
        } else {
            printf("  [FAIL] %-46s rc=%d (cnt=%.0f uniq=%.0f emp=%.0f fl=%.0f oob=%.0f ms=%.2f)\n",
                   "fm2006_test_v0503_dof_events_234_full_audit", rc, m[0], m[1], m[2], m[3], m[4], m[5]);
        }
    }

    // 115. v0.5.5 Opt-In Isolation (Mode=manager + 0/3 Modules -> 0 Hooks) + Mode=owner Sentinel 0x7A + Atomic 4-Section INI
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v055_optin_isolation_and_owner_role"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v055_optin_isolation_and_owner_role");
            printf("         v0.5.5 OptIn+Owner: isolated=%.0f hooks=%.0f sentinel=0x%02X atomic_ini=%.0f\n",
                   m[0], m[1], static_cast<unsigned>(m[2]), m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v055_optin_isolation_and_owner_role", rc);
        }
    }

    // 116. v0.5.5 Owner Wealth (25-45% Tax, 4 Assets, 3-Tier Takeover, Consortium/LBO) + L3 NegInfiniteOwnerInjection
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v055_owner_wealth_assets_takeover_neg"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v055_owner_wealth_assets_takeover_neg");
            printf("         v0.5.5 Owner+Neg: val(D=%.0fk M=%.0fk E=%.0fM) psr_cap=%.0fM NegInfiniteOwnerInjection=CAUGHT(%.0f)\n",
                   m[0], m[1], m[2], m[3], m[4]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v055_owner_wealth_assets_takeover_neg", rc);
        }
    }

    // 117. v0.5.5 Personal Life (Relocation Friction, Burnout 14d Leave, 4 Lifestyle Tiers Debt, Charity & Academy Son)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v055_personal_life_burnout_reloc_tiers"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v055_personal_life_burnout_reloc_tiers");
            printf("         v0.5.5 Life: reloc_hit=%.0f(pkg=%.0f) med_leave=%.0fd unemp_debt=%.0f acad_son=%.0f\n",
                   m[0], m[1], m[2], m[3], m[4]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v055_personal_life_burnout_reloc_tiers", rc);
        }
    }

    // 118. v0.5.5 Club Campus Blueprint (8 Plots, Board Request P_approve/90d CD/Ultimatum, 4 Synergies, Native CLUB/STADIUM Bridge)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v055_club_campus_blueprint_board_native"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v055_club_campus_blueprint_board_native");
            printf("         v0.5.5 Campus: p_approve=%.0f%% native_tr=%.0f native_cap=%.0f synergies=%.0f/4 opex_disc=-%.0f%%\n",
                   m[0], m[1], m[2], m[3], m[4]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v055_club_campus_blueprint_board_native", rc);
        }
    }

    // 119. v0.5.5 Merch Studio (3 Models + Megastore Guard, Limited Drops, Inventory Overstock vs Sold-Out, Top-5 Squad Sellers)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v055_merch_studio_inventory_top5"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v055_merch_studio_inventory_top5");
            printf("         v0.5.5 Merch: inhouse_guard=%.0f champ_drop=%.0f overstock=%.0f soldout=%.0f top1_shirts=%.0f\n",
                   m[0], m[1], m[2], m[3], m[4]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v055_merch_studio_inventory_top5", rc);
        }
    }

    // 120. v0.5.5 Hard Monthly P&L + Relegation Shock + 3-Yr PSR Breach Sanctions + Atomic Sidecar JSON & .bak Recovery + 0 Leaks
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v055_pnl_psr_relegation_and_sidecar_json"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v055_pnl_psr_relegation_and_sidecar_json");
            printf("         v0.5.5 P&L+PSR+JSON: shock_m1=%+.0f psr_fines=%.0f rtb_cut=%.0f bak_recovery=%.0f dGDI=%.0f\n",
                   m[0], m[1], m[2], m[3], m[4]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v055_pnl_psr_relegation_and_sidecar_json", rc);
        }
    }

    // 121. v0.5.5 Gate-2 Anti-Arcade Suite: All 5 Mandatory Negative Detectors (100% CAUGHT) + Build Inertia + Naming Fan Hit
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v055_anti_arcade_5_neg_detectors"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v055_anti_arcade_5_neg_detectors");
            printf("         v0.5.5 Gate2-Neg: 5/5 CAUGHT (Inj/Overbuild/InHouse/Spam/FastTop) p_over40=%.0f%% small_m1=%+.0f 2yr_cash=%.0fk fan_naming=%.0f\n",
                   m[1], m[2], m[3], m[4]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v055_anti_arcade_5_neg_detectors", rc);
        }
    }

    // 122. v0.5.5 Bilingual 48-Event Catalog Full Audit (data/owner_events.json: 48 Unique, 0 Empty, 0 Free-Lunch, 0 OOB)
    {
        ++total;
        using EvTestFn = int (__cdecl*)(const wchar_t*, double*);
        auto fn = reinterpret_cast<EvTestFn>(GetProcAddress(dll, "fm2006_test_v055_owner_events_48_full_audit"));
        wchar_t ev_path[MAX_PATH] = {};
        wchar_t dll_w[MAX_PATH] = {};
        MultiByteToWideChar(CP_UTF8, 0, dll_path, -1, dll_w, MAX_PATH - 32);
        wchar_t* sl = wcsrchr(dll_w, L'\\');
        if (sl) { *sl = L'\0'; _snwprintf(ev_path, MAX_PATH - 1, L"%ls\\data\\owner_events.json", dll_w); }
        else    { wcscpy(ev_path, L"data\\owner_events.json"); }
        double m[8] = {};
        int rc = fn ? fn(ev_path, m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v055_owner_events_48_full_audit");
            printf("         v0.5.5 OwnerEvents48: count=%.0f unique=%.0f empty=%.0f free_lunch=%.0f oob=%.0f parse=%.2fms\n",
                   m[0], m[1], m[2], m[3], m[4], m[5]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v055_owner_events_48_full_audit", rc);
        }
    }

    // 123. v0.5.5 Procedural CAD & Kit Direct2D Graphics: 3x 1600x900 PNG Export, <=0.5ms/frame Cached CAD, 100-Cycle 0-Leak Stress
    {
        ++total;
        using GfxTestFn = int (__cdecl*)(const wchar_t*, double*);
        auto fn = reinterpret_cast<GfxTestFn>(GetProcAddress(dll, "fm2006_test_v055_procedural_gfx_previews_and_100_cycles"));
        wchar_t out_dir[MAX_PATH] = {};
        if (GetEnvironmentVariableW(L"FM2006_V055_GFX_OUT", out_dir, MAX_PATH - 32) == 0) {
            wchar_t tmp_d[MAX_PATH] = {};
            GetTempPathW(MAX_PATH - 40, tmp_d);
            _snwprintf(out_dir, MAX_PATH - 1, L"%lsfm2006_v055_gfx_preview", tmp_d);
        }
        double m[8] = {};
        int rc = fn ? fn(out_dir, m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v055_procedural_gfx_previews_and_100_cycles");
            printf("         v0.5.5 CAD+Kits Gfx: cached=%.3fms/frame (<=0.50ms) rebuilds=%.0f pngs=%.0f/3 100cyc(dGDI=%+.0f,dUSER=%+.0f,dHnd=%+.0f)\n",
                   m[0], m[1], m[2], m[3], m[4], m[5]);
        } else {
            printf("  [FAIL] %-46s rc=%d (ms=%.3f reb=%.0f dGDI=%+.0f dUSER=%+.0f dHnd=%+.0f)\n",
                   "fm2006_test_v055_procedural_gfx_previews_and_100_cycles", rc, m[0], m[1], m[3], m[4], m[5]);
        }
    }

    // 124 (UI Polish). Main Menu Centered Two-Card Stack Layout & Unified Version Constant
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_mainmenu_ui_layout_and_version_sync"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_mainmenu_ui_layout_and_version_sync");
            printf("         MainMenu UI: %.0f/7 window sizes OK (0 overlap) | 1080p pitch=%.0fx%.0f (%.1f%% of the free width)\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_mainmenu_ui_layout_and_version_sync", rc);
        }
    }
    } // end if (!v0415_only)

    // 124. v0.4.1.5 5-in-3 Sub Slot Counter (36'/45'HT/72'/85'/89' blocked + Commentary stale-slice reconciliation)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0415_sub_slots_5in3_36_45_72_85_89"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v0415_sub_slots_5in3_36_45_72_85_89");
            printf("         v0.4.1.5 SubSlots: 36'=%.0f/3 -> 45'HT=%.0f/3 -> 72'=%.0f/3 -> 85'=%.0f/3 | 89' blocked=%.0f | commentary_win=%.0f/3\n",
                   m[0], m[1], m[2], m[3], m[4], m[5]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v0415_sub_slots_5in3_36_45_72_85_89", rc);
        }
    }

    // 125. v0.4.1.5 WC-48 & Euro-24 Neutral Host Stadiums across ALL Stages (GS/R32/R16/QF/SF/3rd Place/Final)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0415_wc48_host_venues_all_stages"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v0415_wc48_host_venues_all_stages");
            printf("         v0.4.1.5 Venues: checked=%.0f matches (2026/2030/2034+Euro28) | foreign=%.0f non_neutral=%.0f 3rd_place_host=%.0f/3\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v0415_wc48_host_venues_all_stages", rc);
        }
    }

    // 126. v0.4.1.5 WC-48 Dynamic Gregorian Schedule (Sunday Final, Saturday 3rd Place, >=3d MD3->R32 Gap 2026..2042)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0415_wc48_sunday_final_and_gaps"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v0415_wc48_sunday_final_and_gaps");
            printf("         v0.4.1.5 WC48Sched: %.0f/5 Sun Finals (2026=Jul%.0f 2030=Jul%.0f 2034=Jul%.0f) | %.0f/5 Sat 3rd | min_gap_MD3_R32=%.0fd\n",
                   m[0], m[3], m[4], m[5], m[1], m[2]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v0415_wc48_sunday_final_and_gaps", rc);
        }
    }

    // 127. v0.4.1.5 HD 2D++ Goal Replay GPU Perf (120 frames, net wobble, bench-hide, rewind -> p95<=2.0ms, 0 rebuilds, 0 leaks)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0415_hd2d_goal_replay_perf"));
        double m[8] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v0415_hd2d_goal_replay_perf");
            printf("         v0.4.1.5 GoalReplay: p50=%.3fms p95=%.3fms max=%.3fms avg=%.3fms (legacy_rebuild=%.2fms) rebuilds=%.0f dGDI=%+.0f dUSER=%+.0f\n",
                   m[0], m[1], m[2], m[3], m[4], m[5], m[6], m[7]);
        } else {
            printf("  [FAIL] %-46s rc=%d (p50=%.3f p95=%.3f max=%.3f reb=%.0f dGDI=%+.0f dUSER=%+.0f)\n",
                   "fm2006_test_v0415_hd2d_goal_replay_perf", rc, m[0], m[1], m[2], m[5], m[6], m[7]);
        }
    }

    if (!v0415_only) {
    // 128. v0.5.5 DoF 2.0 Save-Scoped Career Lock, Atomic Sidecar JSON & Zero Cross-Save Leak
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v055_dof2_save_lock_isolation"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v055_dof2_save_lock_isolation");
            printf("         DoF 2.0 SaveLock: atomic_json=%.0f in_save_blk=%.0f menu_unlock=%.0f vanilla_fb=%.0f (0 leaks)\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v055_dof2_save_lock_isolation", rc);
        }
    }

    // 129. v0.5.5 DoF 2.0 Live Board & Chairman Dossier + Strict 0x010EFE14 vs 0x010EF344 Vtable Guard
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v055_dof2_board_and_vtable_guard"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v055_dof2_board_and_vtable_guard");
            printf("         DoF 2.0 Board+Guard: wage/turn=%.1f%% stub_blk=%.0f pat_mult=%.2fx req_rich=%.0f%% req_poor=%.0f%%\n",
                   m[0], m[1], m[2], m[3], m[4]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v055_dof2_board_and_vtable_guard", rc);
        }
    }

    // 130. v0.5.5 DoF 2.0 Coach Tactical DNA (0x00A67E80 CA Scaling), Soft Influence (FD 27) & Sacking Cohesion Penalty
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v055_dof2_coach_dna_soft_influence"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v055_dof2_coach_dna_soft_influence");
            printf("         DoF 2.0 CoachDNA: tac_hi=%.0f vs tac_lo=%.0f stars=%.1f/5.0 fit=%.0f%% sack_pen=%.0fm\n",
                   m[0], m[1], m[2], m[3], m[4]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v055_dof2_coach_dna_soft_influence", rc);
        }
    }

    // 131. v0.5.5 DoF 2.0 Smart Bosman Positional Tiers, Scout Fog-of-War Tags, Unified Sidebar & Zero Raw Hex
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v055_dof2_bosman_fog_and_zero_hex"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v055_dof2_bosman_fog_and_zero_hex");
            printf("         DoF 2.0 Bosman+UI: tiers=%.0f/4 elite_tags=%.0f sidebar(van=%.0f,dof=%.0f,own=%.0f) raw_hex_caught=1\n",
                   m[0], m[1], m[2], m[3], m[4]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v055_dof2_bosman_fog_and_zero_hex", rc);
        }
    }

    // 132. v0.5.5 Campus 2.0 Strict 0x010EFE14 vs 0x010EF344 Vtable Guard & 3-Club World Symmetry (CLUB+0x14 UID)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v055_campus2_vtable_guard_and_symmetry"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v055_campus2_vtable_guard_and_symmetry");
            printf("         Campus 2.0 Guard+Sym: clubs=%.0f/3 stub_0x010EF344_blk=%.0f stars(top=%.1f,min=%.1f) rented_buy_gate=%.0f\n",
                   m[0], m[1], m[2], m[3], m[4]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v055_campus2_vtable_guard_and_symmetry", rc);
        }
    }

    // 133. v0.5.5 Campus 2.0 Nonlinear CAPEX/OPEX, GAME_DATE Completion, Native Memory Mutations & Medical Jadedness Relief
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v055_campus2_capex_opex_gamedate_mutations"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v055_campus2_capex_opex_gamedate_mutations");
            printf("         Campus 2.0 Engine: capex_hi/lo=%.1fx CLUB+EB=%.0f opex_paid=%.0f jade_lv5=%.0f/400 completed=%.0f/2\n",
                   m[0], m[1], m[2], m[3], m[4]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v055_campus2_capex_opex_gamedate_mutations", rc);
        }
    }

    // 134. v0.5.5 Campus 2.0 Multi-Club Sidecar Persistence (CLUB+0x14), Save-Scoped Lock & Zero Raw Hex UI Audit
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v055_campus2_sidecar_lock_and_zero_hex"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v055_campus2_sidecar_lock_and_zero_hex");
            printf("         Campus 2.0 Sidecar+Hex: clubs_persisted=%.0f/2 ui_strings_audited=%.0f raw_hex_leaks=%.0f\n",
                   m[0], m[1], m[2]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v055_campus2_sidecar_lock_and_zero_hex", rc);
        }
    }

    // 135. v0.5.5 Campus 2.0 20-Cycle Architectural CAD Render Stress (7 Zones, Amber Hatching, 3 Themes -> 0 Leaks)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v055_campus2_20cycle_cad_stress_zero_leaks"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v055_campus2_20cycle_cad_stress_zero_leaks");
            printf("         Campus 2.0 CAD Stress: cycles=%.0f dGDI=%+.0f dUSER=%+.0f non_black_samples=%.0f\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v055_campus2_20cycle_cad_stress_zero_leaks", rc);
        }
    }

    // 136. v0.5.5 Owner 2.0 Native Financial Cockpit (FINANCE_RECORD[4], Loans, Sponsors, Valuation & 0x010EF344 Guard)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v055_owner2_cockpit_and_vtable_guard"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v055_owner2_cockpit_and_vtable_guard");
            printf("         Owner 2.0 Cockpit: s_net=%.0f loan=%.0f sponsors=%.0f val=%.0f stub_0x010EF344_blk=%.0f\n",
                   m[0], m[1], m[2], m[3], m[4]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v055_owner2_cockpit_and_vtable_guard", rc);
        }
    }

    // 137. v0.5.5 Owner 2.0 Levers (Inject/Dividend/Equity), Majority Immunity, LBO Default & Minority EGM Revolt
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v055_owner2_levers_defeat_and_immunity"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v055_owner2_levers_defeat_and_immunity");
            printf("         Owner 2.0 Levers+Defeat: ffp_inj=%.0f div_fan_d=%+.0f egm_oust=%.0f lbo_default=%.0f immune=%.0f\n",
                   m[0], m[1], m[2], m[3], m[4]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v055_owner2_levers_defeat_and_immunity", rc);
        }
    }

    // 138. v0.5.5 Owner 2.0 Club Flip (Sell/Buy by CLUB+0x14), Virtual Feeders (Max 2) & Unified Atomic Sidecar JSON
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v055_owner2_club_flip_feeders_sidecar"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v055_owner2_club_flip_feeders_sidecar");
            printf("         Owner 2.0 Flip+Feeders: sold=%.0f new_uid=%.0f lbo=%.0f deals=%.0f feeders=%.0f/2\n",
                   m[0], m[1], m[2], m[3], m[4]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v055_owner2_club_flip_feeders_sidecar", rc);
        }
    }

    // 139. v0.5.5 Owner 2.0 20-Cycle 4-Tab Direct2D Stress + Zero Raw Hex & Zero Internal Filenames Audit
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v055_owner2_ui_stress_and_zero_leaks"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v055_owner2_ui_stress_and_zero_leaks");
            printf("         Owner 2.0 UI Stress: cycles=%.0f dGDI=%+.0f dUSER=%+.0f leaks=%.0f (filename_guard=1)\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v055_owner2_ui_stress_and_zero_leaks", rc);
        }
    }

    // 140. v0.5.5 Personal Life 2.0: FM config.xml Portrait Tags, Fallback, 1000-Trial Son PA Pyramid & FavPerson Write
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v055_pl2_portraits_son_pyramid_favrel"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v055_pl2_portraits_son_pyramid_favrel");
            printf("         PL 2.0 Son+Portraits: 1000-PA(mod=%.0f pro=%.0f top=%.0f rare=%.0f >180=0) cfg_xml+fav=1\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v055_pl2_portraits_son_pyramid_favrel", rc);
        }
    }

    // 141. v0.5.5 Merch Studio 2.0: 6 Categories, Hard +25% Boost Cap, Overstock Loss + Fan Hit & 0x010EF344 Guard
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v055_merch2_6cats_cap25_overstock_guard"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v055_merch2_6cats_cap25_overstock_guard");
            printf("         Merch 2.0 Economy: cats=%.0f cap=%.1f%%/18%% overstock_net=%.0f fan_d=%+.0f stub_blk=%.0f\n",
                   m[0], m[1], m[2], m[3], m[4]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v055_merch2_6cats_cap25_overstock_guard", rc);
        }
    }

    // 142. v0.5.5 Commercial Sponsors 2.0: 3 Offers, Manager RO, Rented Stadium Naming Lock & 5-Block Sidecar Roundtrip
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v055_spon2_native_and_naming_ownership_lock"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v055_spon2_native_and_naming_ownership_lock");
            printf("         Sponsors 2.0: naming_fix=%.0f fan_d=%+.0f rented_blk=%.0f mgr_ro=%.0f sidecar5=%.0f\n",
                   m[0], m[1], m[2], m[3], m[4]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v055_spon2_native_and_naming_ownership_lock", rc);
        }
    }

    // 143. v0.5.5 Ecosystem 2.0 20-Cycle D2D Stress (PL2 + Merch 6 Artworks + Sponsors) & Zero Hex/Filename Leaks
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v055_eco2_ui_stress_and_zero_leaks"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v055_eco2_ui_stress_and_zero_leaks");
            printf("         Eco 2.0 UI Stress: cycles=%.0f dGDI=%+.0f dUSER=%+.0f leaks=%.0f\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v055_eco2_ui_stress_and_zero_leaks", rc);
        }
    }

    // 144. v0.5.5 Training & Medical 2.0: 8-Zone Anatomical Injury Mapper + Safe Torso Fallback + Severity
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v055_tm2_injury_8zone_mapper_and_severity"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v055_tm2_injury_8zone_mapper_and_severity");
            printf("         TM 2.0 Injury Map: mapped=%.0f/%.0f (RU+EN+fallback) severity_colors=%.0f\n",
                   m[0], m[1], m[2]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v055_tm2_injury_8zone_mapper_and_severity", rc);
        }
    }

    // 145. v0.5.5 Training & Medical 2.0: 9-Category Coach Stars, Overtraining & Fog-of-War Injury Proneness
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v055_tm2_coach_stars_workload_fog_risk"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v055_tm2_coach_stars_workload_fog_risk");
            printf("         TM 2.0 Stars+Fog: gk_hi=%.1f vs gk_lo=%.1f wl_hi=%.0f%% elite_prone=%.0f weak_lim=%.0f\n",
                   m[0], m[1], m[2], m[3], m[4]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v055_tm2_coach_stars_workload_fog_risk", rc);
        }
    }

    // 146. v0.5.5 Training & Medical 2.0: Opt-In Isolation, Sidebar Preservation & Sidecar Lock Round-Trip
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v055_tm2_optin_isolation_and_sidecar_lock"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v055_tm2_optin_isolation_and_sidecar_lock");
            printf("         TM 2.0 Isolation: sb(van=%.0f,campus=%.0f,campus+tm=%.0f) sidecar_tm=%.0f stub_blk=%.0f\n",
                   m[0], m[1], m[2], m[3], m[4]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v055_tm2_optin_isolation_and_sidecar_lock", rc);
        }
    }

    // 147. v0.5.5 Training & Medical 2.0: 20-Cycle D2D Stress (Sliders + Radar + 8-Zone Body) & 0 Leaks
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v055_tm2_20cycle_d2d_stress_and_zero_leaks"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v055_tm2_20cycle_d2d_stress_and_zero_leaks");
            printf("         TM 2.0 UI Stress: cycles=%.0f dGDI=%+.0f dUSER=%+.0f leaks=%.0f (hidden_guard=1)\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v055_tm2_20cycle_d2d_stress_and_zero_leaks", rc);
        }
    }

    // 148. v0.5.5 Scouting Center 2.0: 35,000-Player Filter Perf (< 15 ms), 9 Regions, 4 Presets & 0x010EFE14 Guard
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v055_sc2_35k_perf_and_filters"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v055_sc2_35k_perf_and_filters");
            printf("         Scout 2.0 Perf: rows=%.0f max_filt=%.2fms (<15ms) bos=%0.f underval=%.0f stub_blk=%.0f\n",
                   m[0], m[1], m[2], m[3], m[4]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v055_sc2_35k_perf_and_filters", rc);
        }
    }

    // 149. v0.5.5 Scouting Center 2.0: Fog-of-War JudA/JudP Stars, Out-of-Range Lock & Scout Nationality Unlock
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v055_sc2_fog_of_war_stars_and_reach"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v055_sc2_fog_of_war_stars_and_reach");
            printf("         Scout 2.0 Fog+Reach: reach=%.0f err(elite=%.0f,weak=%.0f) fog=%.0f zero_capa=%.0f\n",
                   m[0], m[1], m[2], m[3], m[4]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v055_sc2_fog_of_war_stars_and_reach", rc);
        }
    }

    // 150. v0.5.5 Scouting Center 2.0: Opt-In Isolation, Sidebar Preservation & Sidecar Lock Round-Trip
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v055_sc2_optin_isolation_and_sidecar_lock"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v055_sc2_optin_isolation_and_sidecar_lock");
            printf("         Scout 2.0 Isolation: sb(van=%.0f,campus=%.0f,campus+sc=%.0f) sidecar_sc=%.0f\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v055_sc2_optin_isolation_and_sidecar_lock", rc);
        }
    }

    // 151. v0.5.5 Scouting Center 2.0: 20-Cycle D2D Stress (CAD World Map + Filters + Report Card) & 0 Leaks
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v055_sc2_20cycle_d2d_stress_and_zero_leaks"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v055_sc2_20cycle_d2d_stress_and_zero_leaks");
            printf("         Scout 2.0 UI Stress: cycles=%.0f dGDI=%+.0f dUSER=%+.0f leaks=%.0f\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v055_sc2_20cycle_d2d_stress_and_zero_leaks", rc);
        }
    }

    // 152. v0.5.5 60-Year Balance: i32/i64 Overflow Guards, Wear/Obsolescence & AI World Pyramid
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v055_bal_overflow_aging_and_ai_parity"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v055_bal_overflow_aging_and_ai_parity");
            printf("         Bal 60y AI+Aging: ai2075(top=%.1f,mid=%.1f,min=%.1f) opex_ratio=%.1fx stub_skips=%.0f\n",
                   m[0], m[1], m[2], m[3], m[4]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v055_bal_overflow_aging_and_ai_parity", rc);
        }
    }

    // 153. v0.5.5 60-Year Balance: Merch <= 18% Anti-Inflation, Non-Inflationary Sponsors & Rented Lock
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v055_bal_merch18_sponsors_owner_60y"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v055_bal_merch18_sponsors_owner_60y");
            printf("         Bal 60y Merch+Spon: max_merch=%.2f%%(<=18%%) overstock=%.0f spon_drift=%.1f%% lock=%.0f\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v055_bal_merch18_sponsors_owner_60y", rc);
        }
    }

    // 154. v0.5.5 60-Year Balance: Medical 5-15% Corridor, 1000-Trial Son PA & Safe Retirement (0 Dangling Ptrs)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v055_bal_med_dynasty_and_son_retirement"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v055_bal_med_dynasty_and_son_retirement");
            printf("         Bal 60y Med+Son: mod=%.1f%% rare=%.1f%% gt185=%.0f ret_phase=%.0f(0_dangling)\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v055_bal_med_dynasty_and_son_retirement", rc);
        }
    }

    // 155. v0.5.5 60-Year Balance: Sidecar 5-Season Compaction (<256KB, <5ms) & Vanilla Parity
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v055_bal_sidecar_compaction_60y_and_vanilla"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) {
            ++pass;
            printf("  [PASS] %-46s rc=0\n", "fm2006_test_v055_bal_sidecar_compaction_60y_and_vanilla");
            printf("         Bal 60y Sidecar: size=%.2fKB(<256KB) rt=%.3fms(<5ms) deals_arc=%.0f van_sb=%.0f\n",
                   m[0], m[1], m[2], m[3]);
        } else {
            printf("  [FAIL] %-46s rc=%d\n", "fm2006_test_v055_bal_sidecar_compaction_60y_and_vanilla", rc);
        }
    }

    // 156. v0.5.5 Native look: every screen and page, RU + EN, four window sizes; no clipped, overlapping or stray text
    {
        ++total;
        using UiAuditFn = int (__cdecl*)(const wchar_t*, double*);
        auto fn = reinterpret_cast<UiAuditFn>(GetProcAddress(dll, "fm2006_test_v055_native_ui_layout_audit"));
        wchar_t out_dir[MAX_PATH] = {};                          // pictures are written only when a folder is given
        GetEnvironmentVariableW(L"FM2006_UI_AUDIT_OUT", out_dir, MAX_PATH - 32);
        double m[8] = {};
        int rc = fn ? fn(out_dir, m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v055_native_ui_layout_audit", rc);
        printf("         Native UI: screens=%.0f clipped=%.0f overlaps=%.0f outside=%.0f hit_overlaps=%.0f odd_wording=%.0f\n", m[0], m[1], m[2], m[3], m[4], m[6]);
    }

    // 157. v0.5.5 Native look: 20 rounds through all screens with a new drawing target each time
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v055_native_ui_20_screen_switches"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v055_native_ui_20_screen_switches", rc);
        printf("         Native UI rounds=%.0f dGDI=%+.0f dUSER=%+.0f dHandles=%+.0f memory=%+.0f KB\n", m[0], m[1], m[2], m[3], m[4]);
    }

    // 158. v0.5.5 Training Studio Live Write, Clamp, Revert, DoF Lock & Clean UI
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v055_tm2_live_write_revert_and_dof_lock"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v055_tm2_live_write_revert_and_dof_lock", rc);
        printf("         TM 2.0 LiveWrite: write=%.0f revert=%.0f dof_lock=%.0f other_ok=%.0f leaks=%.0f\n", m[0], m[1], m[2], m[3], m[4]);
    }

    // 159. v0.5.5 Scouting Center Actions: VirtualQuery Guards, Shortlist Sidecar Roundtrip & Zero Leaks
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v055_sc2_actions_profile_scout_shortlist"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v055_sc2_actions_profile_scout_shortlist", rc);
        printf("         Scout 2.0 Actions: vq_ro=%.0f shortlist_rt=%.0f(n=%.0f) leaks=%.0f\n", m[0], m[1], m[2], m[3]);
    }

    // 160. v0.5.5 Scouting Center 8-Column Clickable Sorting (ASC/DESC, Edge Cases, Strict Fog-of-War & 18.5k Perf)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v055_sc2_8col_sorting_fog_and_perf"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v055_sc2_8col_sorting_fog_and_perf", rc);
        printf("         Scout 2.0 8-Col Sort: cols=%.0f/8 18.5k_ms(age=%.2f ab_fog=%.2f name=%.2f)\n", m[0], m[1], m[2], m[3]);
    }

    // 161. v0.5.5 Merch Star Player Name, Native CLUB+0x70 Rivals, CLUB+0xBC Nickname & Vtable Guards
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v055_m2_star_rivals_nicknames_and_guards"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v055_m2_star_rivals_nicknames_and_guards", rc);
        printf("         Merch Rivals+Nick: top_rival_uid=%.0f(rt=%.0f) guards=%.0f leaks=%.0f\n", m[0], m[1], m[2], m[3]);
    }

    // 162. v0.5.5 Added sidebar rows follow the game's own section list (placement, widget tree, active entry)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v055_sidebar_follows_native_list"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v055_sidebar_follows_native_list", rc);
        printf("         Sidebar: placements=%.0f folded=%.0f widget_states=%.0f\n", m[0], m[1], m[2]);
    }

    // 163. v0.5.5 Market Manager Contracts (6 Tiers + Budget Cap + HUMAN Guard) & Personal Life 2.0 Comfort
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v055_market_contracts_and_pl2_comfort"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v055_market_contracts_and_pl2_comfort", rc);
        printf("         Contracts+PL2: Flora=EUR %.0f/wk (T%.0f, +EUR %.0f/mo) | Mid=EUR %.0f/wk | Giant=EUR %.0f/wk\n",
               m[0], m[3], m[4], m[1], m[2]);
    }

    // 164. v0.4.1.6 5-in-3 Substitutions Off-by-One Fix (Strict 3 Live Windows + Free HT, 4th Blocked)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0416_subs_5in3_strict_offbyone"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v0416_subs_5in3_strict_offbyone", rc);
        printf("         5-in-3 Strict: 36'=1H, 45'=HT(free), 62'=W2, 70'=W3, 74'_blocked=%.0f | ET_total=%.0f subs / %.0f win\n",
               m[1], m[2], m[0]);
    }

    // 165. v0.4.1.6 WC-2026 Multi-Stadium Pool (15 Venues, 0 Rose Bowl Monopoly) & Final Jul 19 Calendar
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0416_wc2026_stadium_pool_and_calendar"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v0416_wc2026_stadium_pool_and_calendar", rc);
        printf("         WC-2026 Venues: unique_slots=%.0f/104 (max_single=%.0f) | Final=Jul %.0f | STADIUM+0x2C OK\n",
               m[0], m[1], m[2]);
    }

    // 166. v0.4.1.6 Clickable Chairman/Director (VirtualQuery Guard) & Goal Replay Smooth Cadence
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0416_chairman_clickable_and_replay_smooth"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v0416_chairman_clickable_and_replay_smooth", rc);
        printf("         Chairman+Replay: VQ_guard=%.0f | replay_cadence=%.1fms -> live=%.1fms\n",
               m[0], m[1], m[2]);
    }

    // 167. v0.4.1.8 WC-2026 Confederation-Separated 12x4 Draw (100 Seeds) & AFC R3/R2 Qualifier Fix
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0418_wc48_draw_and_afc"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v0418_wc48_draw_and_afc", rc);
        printf("         WC-2026+AFC: seeds=%.0f confed_viol=%.0f uefa_bad=%.0f | AFC_direct=%.0f R3_4th_auto=%.0f\n",
               m[0], m[1], m[2], m[3], m[4]);
    }

    // 168. v0.4.1.8 BoldFatCat 5-in-3 Strict HT + Fixture-Copy Key (38'/45'HT/57'/64'/68' & 16'/45'HT/55'/71'/74' blocked)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0418_boldfatcat_5in3_strict_ht"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v0418_boldfatcat_5in3_strict_ht", rc);
        printf("         5-in-3 FxCopy+HT: 38'/45'HT/57'/64' -> win=%.0f/3 subs=%.0f/5 | 68'&74'_blocked=%.0f fx_copy_ok=%.0f\n",
               m[0], m[2], m[1], m[3]);
    }

    // 169. v0.4.1.8 HD 2D++ 5-Consecutive-Goals GPU Stress Test (No 2nd+ Goal Lag, 0 Evictions)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0418_hd2d_5goals_stress"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v0418_hd2d_5goals_stress", rc);
        printf("         HD2D 5-Goals p50: G1=%.2fms G2=%.2fms G3=%.2fms G4=%.2fms G5=%.2fms | G5_p95=%.2fms (0 evict/rb)\n",
               m[0], m[1], m[2], m[3], m[4], m[5]);
    }

    // 170. v0.4.1.8 RUS (791) <-> UKR (800) Friendly Separation (Clubs & National Teams)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0418_rus_ukr_friendlies_ban"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v0418_rus_ukr_friendlies_ban", rc);
        printf("         RUS-UKR Friendlies: rus_ukr_leaked=%.0f blocked=%.0f allowed=%.0f hooks=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 171. v0.4.1.9 Italy 2024/25 5-Tier Pyramid Parity (A/B/C/D/Ecc) & 3 U23 B-Teams
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0419_italy_pyramid_and_u23_bteams"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v0419_italy_pyramid_and_u23_bteams", rc);
        printf("         Italy 24/25: tiers=%.0f | C->D=%.0f/9 | D->Ecc=%.0f/18 | U23_bteams=%.0f/3\n",
               m[0], m[1], m[2], m[3]);
    }

    // 172. v0.4.1.9 Halftime 45' Free Window Fix (31' -> 45' HT[0x220290 FREE!] -> 58' -> 71' -> 74' BLOCKED)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0419_ht45_free_window_boldfatcat"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v0419_ht45_free_window_boldfatcat", rc);
        printf("         HT 45' Free: after_45'=Win %.0f/3 | after_58'=Win %.0f/3 | 74'_blocked=%.0f | 45+1'_paid=Win %.0f/3\n",
               m[0], m[1], m[2], m[3]);
    }

    // 173. v0.4.1.9 HD 2D++ 2nd+ Goal Real-World Stutter Fix (Persistent RT + Scale-Free Pool) & Smaller Ball
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0419_hd2d_2nd_goal_live_stutter_and_ball"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v0419_hd2d_2nd_goal_live_stutter_and_ball", rc);
        printf("         HD2D v0.4.1.9: ball_r(10)=%.2fpx (-18%%) | G2 p50=%.2fms p95=%.2fms | G5 p95=%.2fms | RT_allocs=%.0f evict=%.0f\n",
               m[0], m[1], m[2], m[3], m[4], m[5]);
    }

    // 174. v0.4.1.9 xG 0.01 Audit & Proof (1H + 2H Side-Swap + Header Off 30m Cross + Post-Goal-Line Lag)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0419_xg_both_halves_and_lag_audit"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v0419_xg_both_halves_and_lag_audit", rc);
        printf("         xG Audit: 6m_1H=%.2f | 6m_2H_noGK=%.2f | 6m_hdr_30m_cross=%.2f | goal_line=%.2f (all >=0.35 / never 0.01!)\n",
               m[0], m[1], m[2], m[3]);
    }

    // 175. v0.5.9 Audit Fix: Training Studio Custom/Imported Schedules (24 Slots, Paging, Auto-Pick, ID Writeback)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v059_tm2_custom_schedules_and_id_binding"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v059_tm2_custom_schedules_and_id_binding", rc);
        printf("         Training Custom: max_slots=%.0f | auto_pick=%.0f (assigned) / %.0f (custom) | id_slot_preserved=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 176. v0.5.9 Audit Fix: 3-Ledger ACTUAL_CLUB_FINANCE, Gradual Merch Sales, Serie D Sponsors & Board Auto-Signing
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v059_m2_gradual_sales_3ledgers_and_spon_scaling"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v059_m2_gradual_sales_3ledgers_and_spon_scaling", rc);
        printf("         Merch+Spon: wk1_sold=%.0f | gradual_cr=%+.0f GBP | SerieD_Naming=EUR %.0f/yr | board_auto=%+.0f GBP\n",
               m[0], m[1], m[2], m[3]);
    }

    // 177. v0.5.9 Audit Fix: Scouting Realistic Filter, Region/Country Sync & Cyrillic/Diacritic Search + CP1251 WM_CHAR
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v059_sc2_realistic_country_and_cyrillic_search"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v059_sc2_realistic_country_and_cyrillic_search", rc);
        printf("         Scouting2: realistic_ITA=%.0f (rejected=%.0f stars) | reg_cty_sync=%.0f | cp1251_cyr_diac=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 178. v0.5.9 Audit Fix: Campus 2.0 CAPEX/OPEX 3-Ledger Ground Maintenance & Expired Native Sponsor Filter
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v059_campus_ledgers_and_expired_spon"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v059_campus_ledgers_and_expired_spon", rc);
        printf("         Campus+Spon: ground_maint_run=%.0f season=%.0f GBP | active_native_spon=%.0f (%.0f GBP/yr)\n",
               m[0], m[1], m[2], m[3]);
    }

    // 179. v0.5.9 Live Fix: HD 2D++ 2nd-Goal Stutter Root Causes (0 Mid-Match CRT Allocs, Amortized Cap, PWP Throttle, Jitter EMA)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v059_hd2d_2nd_goal_live_root_cause_regression"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v059_hd2d_2nd_goal_live_root_cause_regression", rc);
        printf("         HD2D RootFix: mid_sprite_rt=%.0f mid_panel_rt=%.0f | cold_tok_cap=%.0f | goal2_max=%.2fms | iv=%.1fms\n",
               m[0], m[1], m[2], m[3], m[4]);
    }

    // 180. v0.5.9 Live Fix: Save / Rolling V2 / Load Last Game Cyrillic Campus Sidecar & MSLU Hook Chaining
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v059_save_load_last_game_cyrillic_campus_sidecar"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v059_save_load_last_game_cyrillic_campus_sidecar", rc);
        printf("         Cyrillic Sidecar: commit=%.0f | v2_prop=%.0f | load_last_reload=%.0f | vanilla_iso=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 181. v0.5.9 Live Fix: HT Free Window (Player Ratings / 45+2' / Save A->B Reset) & Player Ratings Idle Fast-Path
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v059_ht_sub_ratings_save_switch_and_idle_path"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v059_ht_sub_ratings_save_switch_and_idle_path", rc);
        printf("         HT+Ratings Fix: stop45p2=%.0f | save_reset=%.0f | ratings_ht_free=%.0f | idle_fast_path=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 182. v0.5.9.4 Complete 17-Scenario 5-in-3 + Extra-Time (90'->91' / 105' ET HT / 0x008FF8FB +1 Sub / Repeat Confirm)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0594_5in3_full_17scenario_and_et_matrix"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v0594_5in3_full_17scenario_and_et_matrix", rc);
        printf("         5-in-3 17-Matrix: scenarios=%.0f/%.0f | all_ok=%.0f | et_0x8FF8FB_native=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 183. v0.5.10 Block 3: Multi-Zone xG v2 Calibration + Replay/Rebound/Phantom/Save-Switch Guards
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0510_xg_v2"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v0510_xg_v2", rc);
        printf("         xG v2: pen=%.2f | avg_team_xG=%.3f | 500m_err=%.2f%% | long_26m=%.3f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 184. v0.5.10 Block 2: Global 457+ B-Teams Table & Native Parent-Club Logo Fallback
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0510_bteam_logo_fallback"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v0510_bteam_logo_fallback", rc);
        printf("         BTeams+Logo: links=%.0f | AtalantaU23->%.0f | ClubNXT->%.0f | fallback_ok=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 185. v0.5.10 Block 4: Main Menu SI Update Button ('CHUP' 0x004BE4C0) -> GitHub Releases Redirect
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0510_si_github_redirect"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v0510_si_github_redirect", rc);
        printf("         SI->GitHub: url_ok=%.0f | startup_clicks=%.0f | cfg_en=%.0f | hook_va=0x%08X\n",
               m[0], m[1], m[2], static_cast<unsigned>(m[3]));
    }

    // 186. v0.5.10 Block 1A/1B: Expanded World D2/D3 Pyramids & FM24 Rules Parity
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0510_world_d3_and_rules"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v0510_world_d3_and_rules", rc);
        printf("         World D2/D3: d2_nations=%.0f | d3_nations=%.0f | fm24_rules=%.0f | std_fallback=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 187. v0.5.10 Hotfix: ALL 51/51 Stock Nations (incl. England 765) + Custom World Nations Guard
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0510_all51_stock_and_world_nations_guard"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v0510_all51_stock_and_world_nations_guard", rc);
        printf("         All 51 Stock+World: stock=%.0f/51 | nonstock=%.0f | total=%.0f | eng_765_ok=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 188. v0.5.10 Hotfix: Brazil State Championships Backfill (0x00AC6F70) + BRA_STATE_SANTA NULL-Guard (0x00BB748D)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0510_bra_por_lowest_tier_newgame_guards"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v0510_bra_por_lowest_tier_newgame_guards", rc);
        printf("         BRA/POR Lowest-Tier Guards: bra_states=%.0f/27 | santa_min=%.0f | backfill=%.0f/5 | tiny_cap=%.0f/2\n",
               m[0], m[1], m[2], m[3]);
    }

    // 189. v0.5.11 Block 1: Season 1 (2024/25) Authentic UEFA Entrants (Ferencvaros UCL + All 10+ UEL incl. D2) + Dynamic Bug A/B
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0511_euro_season1_authentic_and_bugs"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v0511_euro_season1_authentic_and_bugs", rc);
        printf("         UEFA S1+Dyn: UCL=%.0f/81 (Ferencvaros Q2 CP) | UEL_must=%.0f/12 (incl. D2) | yr25_BugA=%.0f | yr25_BugB=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 190. v0.5.11 Block 2: Modern France (18/18 Ligue 1 & 2, Abolished Coupe de la Ligue 1301408) & Spain Copa del Rey Cleanup
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0511_france_spain_modern_rules"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v0511_france_spain_modern_rules", rc);
        printf("         FRA/ESP Modern: L1=%.0f | L2=%.0f | CoupeLigue_on=%.0f | code_patches=%.0f/5\n",
               m[0], m[1], m[2], m[3]);
    }

    // 191. v0.5.12 Block 1: WC-48 (2026/2030/2034) Qualification & Playoff Integrity (OFC/AFC/UEFA/CONMEBOL/CAF, 0 PO Losers)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0512_wc48_quals_3cycles_zero_losers"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v0512_wc48_quals_3cycles_zero_losers", rc);
        printf("         WC-48 3-Cycle: cycles=%.0f/3 | teams=%.0f | po_losers=%.0f | confed_viol=%.0f | caf_Q=%.0f/3\n",
               m[0], m[1], m[2], m[3], m[4]);
    }

    // 192. v0.5.12 Block 2: UEFA Euro U-21 (150783/150784) Odd-Year Schedule (2025/2027/2029/2031) & Olympic Qual
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0512_euro_u21_odd_years"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v0512_euro_u21_odd_years", rc);
        printf("         Euro U-21 Odd: odd_cycles=%.0f/4 | even=%.0f | clashes=%.0f | oly_qual=%.0f/2\n",
               m[0], m[1], m[2], m[3]);
    }

    // 193. v0.6.1 Huge-DB Perf & Compressed Save/Load Roundtrip (BEFORE vs AFTER + Byte-Exact Parity + Invalidation)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v061_huge_db_perf_and_save_roundtrip"));
        double m[16] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v061_huge_db_perf_and_save_roundtrip", rc);
        printf("         Save 32MB: %.1fms (%.0f MB/s) -> %.1fms (%.0f MB/s, %.2fx) | WriteFile: %.0f -> %.0f\n",
               m[0], (m[0] > 0.01 ? 32000.0 / m[0] : 0.0),
               m[1], (m[1] > 0.01 ? 32000.0 / m[1] : 0.0),
               (m[1] > 0.01 ? m[0] / m[1] : 0.0), m[10], m[11]);
        printf("         Load 32MB: %.1fms (%.0f MB/s) -> %.1fms (%.0f MB/s, %.2fx) | BTeam 200k: %.2fms -> %.2fms (%.1fx)\n",
               m[2], (m[2] > 0.01 ? 32000.0 / m[2] : 0.0),
               m[3], (m[3] > 0.01 ? 32000.0 / m[3] : 0.0),
               (m[3] > 0.01 ? m[2] / m[3] : 0.0),
               m[4], m[5], (m[5] > 0.001 ? m[4] / m[5] : 0.0));
        printf("         HugeDB UID 160k (8 tbls): %.2fms -> %.2fms (%.2fx) | Stat 10k: %.2fms -> %.2fms (%.1fx)\n",
               m[6], m[7], (m[7] > 0.001 ? m[6] / m[7] : 0.0),
               m[8], m[9], (m[9] > 0.001 ? m[8] / m[9] : 0.0));
        printf("         Hits: UID_LF=%.2f%% | Stat=%.2f%% | ZlibPool=%.2f%% | MaxBoundedRAM=%.1f KB (%.2f MB)\n",
               m[12], m[13], m[14], m[15], m[15] / 1024.0);
    }

    // 194. v0.6.1b Module 45B Suite (Graphics Dir Index 692k+ | 256KB FILE_STREAM::read | .pks/.mdt RAM Cache | SSE2 isqrt 0x98E100)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v061b_mod45b_suite"));
        double m[16] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v061b_mod45b_suite", rc);
        printf("         GfxDirIdx (%.0f entries, build=%.1fms, RAM=%.2fMB<=24MB): 4k probes %.2fms -> %.2fms (%.1fx)\n",
               m[0], m[1], m[2], m[3], m[4], (m[4] > 0.001 ? m[3] / m[4] : 0.0));
        printf("         ReadBuf256K (16MB): %.2fms -> %.2fms (%.2fx) | ReadFile: %.0f -> %.0f | PKS+MDT hits=%.0f/1100\n",
               m[5], m[6], (m[6] > 0.001 ? m[5] / m[6] : 0.0), m[7], m[8], m[9]);
        printf("         Match isqrt SSE2 (0x0098E100): checked=%.0f mismatches=%.0f | 10M calls: %.2fms -> %.2fms (%.2fx) | Mod45B_RAM=%.2fMB (cap=%.1fMB)\n",
               m[10], m[11], m[12], m[13], (m[13] > 0.001 ? m[12] / m[13] : 0.0), m[14], m[15]);
    }

    // 195. v0.6.1 Fix #1: Italy Serie A <-> B <-> C <-> D <-> Eccellenza Promotion/Relegation (lss+0x0C bit 0x02 + 4-season rollover)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v061_italy_promo_releg_fix"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v061_italy_promo_releg_fix", rc);
        printf("         Italy 4-Season (24/25..27/28): A<->B=%.0f | B<->C=%.0f | C<->D=%.0f | D<->Ecc=%.0f | unique=%.0f/424\n",
               m[1], m[2], m[3], m[4], m[5]);
    }

    // 196. v0.6.1 Fix #2: Europa League Q1 Sheriff (478105) Inclusion & Zero Halmstad/Sweden Duplicate
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v061_uel_q1_sheriff_no_halmstad"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v061_uel_q1_sheriff_no_halmstad", rc);
        printf("         UEL Q1: count=%.0f/12 | Sheriff(478105)=%.0f | SWE_cnt=%.0f (fallback_SWE=%.0f)\n",
               m[0], m[1], m[2], m[3]);
    }

    // 197. v0.6.1 Fix #3: UEFA Euro U-21 Moved Cleanly to June (Jun 11..28, Odd Years 2025/2027/2029/2031)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v061_euro_u21_june_dates"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v061_euro_u21_june_dates", rc);
        printf("         Euro U-21 June: GS=Jun %.0f..%.0f | QF=Jun %.0f | SF=Jun %.0f | Final=Jun %.0f | OlyQual=%.0f/2\n",
               m[0], m[1], m[2], m[3], m[4], m[5]);
    }

    // 198. v0.6.1 Fix #5: HD 2D++ (F9) Enhanced Solid Goals & Exact Goal-Line Alignment
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v061_hd2d_enhanced_goals"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v061_hd2d_enhanced_goals", rc);
        printf("         HD2D Goals @0.88: mouth_hw=%.2fpx | depth=%.2fpx | post_w=%.2fpx | rear_w=%.2fpx\n",
               m[0], m[1], m[2], m[3]);
    }

    // 199. v0.6.1 Fix #6: [Speedup] include_russia_in_europe=0 (default) vs =1 (Season 1 + 2025+, 0 dups)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v061_russia_europe_flag"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v061_russia_europe_flag", rc);
        printf("         RUS UEFA Flag: flag=0 -> %.0f clubs | flag=1 S1(24/25) -> %.0f clubs | 25/26+ -> %.0f clubs | dups=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 200. v0.6.1 Fix #7: World Cup 2026/2030/2034 (48 Teams) R32 5-Day Spread & 3-Day MD3->R32 Gap
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v061_wc48_r32_multiday_spread"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v061_wc48_r32_multiday_spread", rc);
        printf("         WC-48 Schedule (%.0f cycles): R32=%.0f matchdays (16m) | MD3->R32 gap=%.0fd | R16=%.0f matchdays\n",
               m[0], m[1], m[2], m[3]);
    }

    // 201. v0.6.1 Fix #8: Club Fixtures Tab ('fxyr') Pre-2024/25 Season Filter (UI-Only, Zero History Mutation)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v061_fixtures_fxyr_filter"));
        double m[2] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v061_fixtures_fxyr_filter", rc);
        printf("         Fixtures 'fxyr' Filter: %.0f/7 boundary cases PASS | floor_year=%.0f\n", m[0], m[1]);
    }

    // 202. v0.6.2 Fix #1: Freeze / Stutter Elimination Audit (Throttle OFF/Hardened, Async GfxDirIdx, 0 False Invals, HD2D 5-Goal)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v062_freeze_stutter_audit"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v062_freeze_stutter_audit", rc);
        printf("         Freeze Audit: async_call=%.3fms | false_invals=%.0f/100 | real_invals=%.0f | HD2D_G2_p95=%.2fms max_p95=%.2fms | dGDI+dUSER=%.0f\n",
               m[0], m[1], m[2], m[3], m[4], m[5]);
    }

    // 203. v0.6.2 Fix #2: WC-48 IPO #2 (AFC vs OFC) & Full 48-Team Audit (2026/2030/2034, Universal finish_pos)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v062_wc48_ipo2_and_full48_audit"));
        double m[5] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v062_wc48_ipo2_and_full48_audit", rc);
        printf("         WC-48 IPO#2 Audit: scenarios=%.0f/6 | teams=%.0f | dropped_ipo=%.0f | po_losers_leaked=%.0f | dups=%.0f\n",
               m[0], m[1], m[2], m[3], m[4]);
    }

    // 204. v0.6.2 Fix #3: Locked World Cup Final Stadiums (2026=1354, 2030=1056, 2034=136608, 2038+=Primary Host Rank 0)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v062_wc48_locked_final_stadiums"));
        double m[5] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v062_wc48_locked_final_stadiums", rc);
        printf("         WC Final Stadiums: 2026=%.0f | 2030=%.0f | 2034=%.0f | jumps=%.0f/1000 | non_final_USA_ranks=%.0f\n",
               m[0], m[1], m[2], m[3], m[4]);
    }

    // 205. v0.6.2 Fix #4: Club Board Multi-Chairman Normalization (1 Chairman per club, 0-byte-delta people_db.dat)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v062_chairman_db_normalization"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v062_chairman_db_normalization", rc);
        printf("         Chairman Norm: primary=%.0f | extra_MD=%.0f | extra_Dir=%.0f | people_db=%.2fMB\n",
               m[0], m[1], m[2], m[3]);
    }

    // 206. v0.6.3 Fix #1: UEFA Coefficient Table & 55-Nation 3-Tier Access List (flag=0 & flag=1, UI + Season 2+ Dynamic)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v063_uefa_coeff_table_and_access_list_55"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v063_uefa_coeff_table_and_access_list_55", rc);
        printf("         UEFA 55 Access List: flag0=%.0f/55 | flag1=%.0f/55 | false_zero_uecl=%.0f | dups=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 207. v0.6.3 Fix #2: National Team Stadiums Full DB Audit & Belgium -> King Baudouin Stadium Check
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v063_national_stadiums_audit"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v063_national_stadiums_audit", rc);
        printf("         NT Stadiums Audit: BEL_srid=%.0f | live_anchors=%.0f/6 | server_db=%.2fMB | patched=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 208. Module 46 (UEFA Nations League v1): Core 54/55 Partitioning, League D PPG, 4-Stage Barrier, FIFA Weight & Guard
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v064_nations_league_core"));
        double m[5] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v064_nations_league_core", rc);
        printf("         Nations League Core: teams=%.0f/%.0f | FIFA_imp=%.2fx/%.2fx | def_guard_hits=%.0f\n",
               m[0], m[1], m[2], m[3], m[4]);
    }

    // 209. Module 46 (UEFA Nations League v1): 5-Season Multi-Cycle Simulation (54/55), Pro/Rel & Zero-Collision Calendar
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v064_nations_league_5season_sim"));
        double m[6] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v064_nations_league_5season_sim", rc);
        printf("         NL 5-Season Sim: cycles=%.0f/6 | prorel_ok=%.0f | collisions=%.0f | min_rest=%.0fd | dates=%.0f | u21_err=%.0f\n",
               m[0], m[1], m[2], m[3], m[4], m[5]);
    }

    // 210. Module 46 (UEFA Nations League v1): Mid-Tournament Sidecar Round-Trip (3 Checkpoints), Pre-NL Gate & GDI/USER
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v064_nations_league_save_and_u21"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v064_nations_league_save_and_u21", rc);
        printf("         NL Save & U21: checkpoints=%.0f/3 | cyr_v2=%.0f | stage_ids=%.0f/6 | dGDI+dUSER=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 211. Module 46 Crash & Polish Fixes: 0x00947290/0x0091C4D0 Guard, Stage 4 Leg1/Leg2 Gap, Zones A-D, Pre-2018 History Filter
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v064_nl_crash_and_polish_fixes"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v064_nl_crash_and_polish_fixes", rc);
        printf("         NL Crash+Polish: me_guard=%.0f | stg4_gap=%.0fd | zones=%.0f/4 | hist_filtered=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 212. Module 46 2026 Cycle Transition Fixes: 3-Team 6-MD RR, setup_yr_off=0 (NL/WC/Euro), Sep Start & Cycle 2 Pro/Rel
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v064_nl_2026_cycle_transition"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v064_nl_2026_cycle_transition", rc);
        printf("         NL 2026 Fix: 3team_mds=%.0f | nl26_yr=%.0f | wc26_draw_yr=%.0f | c2_new_in_A=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 213. Module 47 (Phases 0+1+3): EraConfig 2024/25 Parity, 60-Site Switcher, Save-Lock Round-Trip & GfxDirIdx Slot 1
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v080_era_profile_and_gfx_overlay"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v080_era_profile_and_gfx_overlay", rc);
        printf("         Era+GfxOverlay: sites=%.0f/60 | db_redir=%.0f | gfx_redir=%.0f | legacy24_restores=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 214. Priority #0 WC IPO NULL Stage 0 Crash Guards (0x00C42120 / 0x00C41DE0) + Hajduk Split & 55-Nation Zero-Ghost UECL/UEL
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v080_wc_sam_ipo_null_guard_and_uecl_zero_ghosts"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v080_wc_sam_ipo_null_guard_and_uecl_zero_ghosts", rc);
        printf("         WC-IPO+ZeroGhost: ipo_guards=%.0f | hajduk_uecl=%.0f/2 | ghosts=%.0f | shortfalls=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 215. 5-Season UEFA 3-Tier Dynamic Parity Harness (2024/25 + 2026/27, rus=0 & rus=1, 55/55 Nations, 0 Ghosts/Drift/Dupes)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v080_uefa_5season_zero_ghost_parity"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v080_uefa_5season_zero_ghost_parity", rc);
        printf("         UEFA 5-Season Parity: season_modes=%.0f/20 | quota_drift=%.0f | ghost_ph=%.0f | dupes=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 217. Multi-Era DB Redirect (Relative/Absolute/Forward-Slash/ANSI) + Cache Invalidation + Skip-Jump Reload
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v080_era_db_redirect_and_cache_invalidation"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v080_era_db_redirect_and_cache_invalidation", rc);
        printf("         Era DB Redirect: hits=%.0f/6 | zero_2024=%.0f | cache_cleared=%.0f | skip_patch=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 218. 2026/27 UCL Tier-1 last_div Guard, Non-Blank Club Coeffs & WC 2030 Early-Qualification Fix
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v080_ucl_tier1_guard_and_wc2030_early_qual_fix"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v080_ucl_tier1_guard_and_wc2030_early_qual_fix", rc);
        printf("         UCL-T1+WC30 Fix: t1_guard=%.0f | coeff_sum=%.0f | wcq_floor=%.0f/6 | early_blocked=%.0f/20\n",
               m[0], m[1], m[2], m[3]);
    }

    // 219. v0.7.2 / era-0.1.1: 2024/25 UECL 5-Nation Authentic Entrants, Gornik Coeff Lazy-Create & Weak-NT Grey Cap
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v072_uecl5_gornik_coeff_and_weak_nt_grey_cap"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v072_uecl5_gornik_coeff_and_weak_nt_grey_cap", rc);
        printf("         UECL5+Gornik+GreyCap: uecl5_in=%.0f/11 | capped_attrs=%.0f | max_disp=%.0f | natural_kept=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 220. Module 46 Gold-Standard Fix: Stage 4 ET+Pens (0 Replays), Stage 5 Final Four + COMP_HISTORY & Aug 2026 Cycle 2
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v073_nl_stage4_et_pens_final4_and_cycle2"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v073_nl_stage4_et_pens_final4_and_cycle2", rc);
        printf("         NL Final4+Cycle2: stg4_leg2_flags=0x%04X | stg4_winners=%.0f | aug_setup_doy=%.0f | s108_tiers=%.0f/6\n",
               static_cast<unsigned>(m[0]), m[1], m[2], m[3]);
    }

    // 221. v0.7.3 / era-0.1.2: Day-1 & Dropdown Menu NL Branding + Home Stadiums + UEFA-55 Senior & Youth Squads
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v073_nl_early_branding_and_uefa55_nt_squads"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v073_nl_early_branding_and_uefa55_nt_squads", rc);
        printf("         NL Brand+UEFA55 NT: venue_type=%.0f | uefa=%.0f/55 | small_db_cap=%.0f (S+U21+U19) | brand_hooks=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 222. v0.7.3 / era-0.1.2 Hotfix: Domestic Cup Stage Underflow Top-Up (78->80) & OOB NULL Crash Guard
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v073_cup_stage_underflow_and_oob_fix"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v073_cup_stage_underflow_and_oob_fix", rc);
        printf("         Cup Underflow+OOB: rom_req=%.0f | prepend_new=%.0f | append_rescue=%.0f | hooks=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 223. v0.7.3 / era-0.1.2 Live NT Fix: Balkan/Gibraltar TEAM_NAT+0x52 Self-Heal & Day-1 Squad Backfill
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v073_balkan_team_nat_flag52_and_day1_squads"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v073_balkan_team_nat_flag52_and_day1_squads", rc);
        printf("         NT Flag52+Day1: corrupt_caught=%.0f/4 | healthy_ok=%.0f/3 | uefa=%.0f/55 | ned_backfill=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 224. exp/multi-era Phase 1: 2005/06 Profile Discovery, Gating & Save Sidecar Isolation
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v081_multiera_2005_06_profile_isolation"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v081_multiera_2005_06_profile_isolation", rc);
        printf("         Multi-Era 2005/06: profiles=%.0f | start_yr=%.0f | modern_bleed=%.0f | sidecar_iso=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 225. exp/multi-era Phase 1: Timeline Rules, Intertoto/Confed Retirements, Renames & Phase 2 Stubs
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v081_era_timeline_rules_and_renames"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v081_era_timeline_rules_and_renames", rc);
        printf("         Timeline Rules: intertoto_end=%.0f | confed_end=%.0f | phase2_stubs=%.0f | renames=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 226. exp/multi-era Phase 1: All 9 Real Historical & Confirmed Tournament Hosts + Co-Host Safety
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v081_historical_hosts_all9_and_cohost_safety"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v081_historical_hosts_all9_and_cohost_safety", rc);
        printf("         Hist Hosts: comps=%.0f | table_entries=%.0f | verified=%.0f | native_fallbacks=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 227. exp/multi-era Phase 1: SCG -> SRB + MNE Heritage Map & TEAM_NAT+0x4C/+0x50 Shield
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v081_scg_split_mne_uids_and_team_nat_guard"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v081_scg_split_mne_uids_and_team_nat_guard", rc);
        printf("         SCG->SRB+MNE: mne_uids=%.0f | sorted=%.0f | team_nat_4c50_shield=%.0f | split_yr=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 228. exp/multi-era Phase 1: Historical Youth Regens Binary Loader, Scheduler & Position Shaper
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v081_historical_regens_scheduler_and_shaper"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v081_historical_regens_scheduler_and_shaper", rc);
        printf("         Hist Regens: records=%.0f | span=%.0f-%.0f | stars_PA165+=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 229. v0.8.1 Crash Regression: Match Engine Dangling RELATIONSHIP Guard (0x0063567D) & Pre-Free Scrub
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v081_match_rel_dangling_guard_and_prune_scrub"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v081_match_rel_dangling_guard_and_prune_scrub", rc);
        printf("         Match Rel Guard: sites=%.0f | scrubbed=%.0f | kept=%.0f | live_uid=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 230. v0.8.1 Chronological Main Menu Season Profile Sorting (2005/06 -> 2024/25 -> 2026/27) & 2024 Default
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v081_chronological_profile_sort_and_2024_default"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v081_chronological_profile_sort_and_2024_default", rc);
        printf("         Profile Sort: count=%.0f | slot0_yr=%.0f | default_yr=%.0f (idx=%.0f)\n",
               m[0], m[1], m[2], m[3]);
    }

    // 231. exp/multi-era Phase 2: Dynamic Multi-Era Economy & Inflation Engine (Curve, Cap, Clamp & Idempotency)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v081_dynamic_multi_era_economy_engine"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v081_dynamic_multi_era_economy_engine", rc);
        printf("         Dynamic Economy: E(2005)=%.2fx | E(2019)=%.2fx | E(2025)=%.2fx | E(2035)=%.2fx\n",
               m[0], m[1], m[2], m[3]);
    }

    // 232. exp/multi-era Bugfix #1: SCG -> SRB + MNE Migration, Mirko Vucinic & PERSON::set_nation
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v082_scg_mne_migration_and_vucinic"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v082_scg_mne_migration_and_vucinic", rc);
        printf("         SCG->MNE Fix: uids=%.0f | vucinic_uid=%.0f | core_stars=%.0f/10 | set_nat_vtbl=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 233. exp/multi-era Bugfix #2: Dormant Nations Guard & Exact Historical Activation Dates
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v082_dormant_nations_guard_and_dates"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v082_dormant_nations_guard_and_dates", rc);
        printf("         Dormant Guard: MNE=%.0f | GIB=%.0f | KOS=%.0f | modern_bleed=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 234. exp/multi-era Bugfix #3: HREG Small-DB Star Fallback & Atomic <save>.fm.regens.json Sidecar
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v082_hreg_star_fallback_and_regens_sidecar"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v082_hreg_star_fallback_and_regens_sidecar", rc);
        printf("         HREG v1 Fix: stars2006_PA155+=%.0f | ita_stars=%.0f | sidecar_uids=%.0f | atomic_io=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 235. exp/multi-era Phase 3: 4-Era Chronological Sort, Save Sidecar Isolation & E(2008) Economy
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v083_four_era_sort_isolation_and_e2008"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v083_four_era_sort_isolation_and_e2008", rc);
        printf("         4-Era & E(2008): profiles=%.0f | E(2008)=%.2fx | E(2025)=%.2fx | E(2035)=%.2fx\n",
               m[0], m[1], m[2], m[3]);
    }

    // 236. exp/multi-era Phase 3: 2008/09 Timeline Rules & SRB+MNE Active Day 1
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v083_2008_09_timeline_and_srb_mne_day1"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v083_2008_09_timeline_and_srb_mne_day1", rc);
        printf("         2008/09 Timeline: SRB+MNE_day1=%.0f | UEL=%.0f | GIB=%.0f | KOS=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 237. exp/multi-era Phase 3: regens_2008_09.bin & 4-Era 2005/06 PA Calibration
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v083_regens_2008_09_and_4era_pa_calibration"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v083_regens_2008_09_and_4era_pa_calibration", rc);
        printf("         4-Era Regens: regens_08=%.0f (PA170+=%.0f) | 2005_06 Kroos_PA=%.0f | Suarez_PA=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 238. exp/multi-era Part B: Historical Competition Names (EN+RU Latin) & LNC Isolation Guard
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v083_hist_comp_names_and_lnc_isolation"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v083_hist_comp_names_and_lnc_isolation", rc);
        printf("         Comp Names & LNC: comps=%.0f | EN+RU_checks=%.0f | cyr_bytes=%.0f | lnc_iso=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 239. exp/multi-era Retro Facepack Overlay Priority (2005_06 + 2008_09 Junction) & 2024/26 Isolation
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v084_retro_facepack_overlay_priority_and_isolation"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v084_retro_facepack_overlay_priority_and_isolation", rc);
        printf("         Retro FaceOverlay: indexed=%.0f | spot05=%.0f/10 | spot08=%.0f/10 | idx_ms=%.0fms | modern_leaks=0\n",
               m[0], m[1], m[2], m[3]);
    }

    // 240. Crash Regression (0x0089651E): Active-League CLUB+0xDC Heal & Direct NULL Guard
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v084_club_nation_null_heal_and_89651e_guard"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v084_club_nation_null_heal_and_89651e_guard", rc);
        printf("         Club+0xDC Fix: div_heal_paths=%.0f | zero_team_safe=%.0f | sig_89651E=%.0f | crashes=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 241. exp/multi-era Year-Gated Scalar Match Rules (3->5 Subs >= 2020-05-01 & UEFA Away Goals < 2021-07-01)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v085_era_scalar_match_rules"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v085_era_scalar_match_rules", rc);
        printf("         Era Scalar Rules: subs_sites=%.0f (2020-05-01) | uefa_ag_sites=%.0f (2021-07-01) | 2024/2026 unchanged\n",
               m[0], m[1]);
    }

    // 242. Even-Year Late-June OOB Guard (0x00B5A2E0) + slot[108] Exact 48/24 Sums + Forensic SIOS::warning
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v085_oob_best_placed_and_slot108"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v085_oob_best_placed_and_slot108", rc);
        printf("         OOB & slot[108]: WC=%.0f/48 | EURO=%.0f/24 | prologues=%.0f/3 | re-entry_oob=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 243. EL Q3/PO -> UECL Drop-Down Zero-Loss (CP/MP Slots, D2 Cup-Winner Bypass, Stage 1 Deferral)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v085_uel_uecl_dropdown_zero_loss"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v085_uel_uecl_dropdown_zero_loss", rc);
        printf("         EL->UECL Drops: UEL52 CP=%.0f MP=%.0f | D2_dropdown_bypass=%.0f | Stage1_defer=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 244. WC 2026 & EURO 2028 Venues (fx+0x3C/0x3E/0x5C, Cap Floors) + EURO KO Multi-Day Spread
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v085_wc26_euro28_venues_and_ko_spread"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v085_wc26_euro28_venues_and_ko_spread", rc);
        printf("         WC26+EURO28 Venues: WC26_Final_uid=%.0f | USA_GS=%.0f/80 (75%%) | EURO28_SF_minCap=%.0f | EURO_KO_slots=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 245. Residual Role-Less (JOB_NONE) National Team Staff Sanitizer
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v085_roleless_nt_staff_sanitizer"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v085_roleless_nt_staff_sanitizer", rc);
        printf("         NT Staff Sanitizer: roleless_detect=%.0f | job14_keep=%.0f | nt_team=+0x%X | nt_job=+0x%X\n",
               m[0], m[1], static_cast<unsigned>(m[2]), static_cast<unsigned>(m[3]));
    }

    // 246. Neutral AI-vs-AI Match Stats Sidebar Auto-Hide + Alt+F6 Manual Toggle
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v086_neutral_sidebar_autohide"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v086_neutral_sidebar_autohide", rc);
        printf("         Sidebar Auto-Hide: neutral_def=%.0f | altF6_on=%.0f | human_def=%.0f | reset_ok=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 247. Zero Blank/Retired NT Staff (Josef Schmitt Fix + TEAM_NAT Scrubber + Scout Remove)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v075_nt_staff_zero_ghosts_and_scout_remove"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v075_nt_staff_zero_ghosts_and_scout_remove", rc);
        printf("         NT Staff Zero-Ghosts: nt_employed_fix=%.0f | remaining_blank=%.0f | scout_job=%.0f | sigs=%.0f/2\n",
               m[0], m[1], m[2], m[3]);
    }

    // 248. Old-Save GROUP_STAGE lss[0x11] Load-Time Heal + Rule Bounds + Dual SIOS::warning Logger
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v075_oob_old_save_heal_and_dual_sios_warn"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v075_oob_old_save_heal_and_dual_sios_warn", rc);
        printf("         OOB Old-Save Heal: max_lss11_4t=%.0f | rule_guard=%.0f | sios_hooks=%.0f/2 | oob=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 249. EL 3Q/PO -> UECL Save/Reload Invariance & Leap-Year 2028 Fix
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v075_el_uecl_save_reload_and_leap2028"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v075_el_uecl_save_reload_and_leap2028", rc);
        printf("         EL->UECL Save/Reload: defer_doy_max=%.0f | live_rescue=%.0f | Q3_drops=%.0f | PO_drops=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 250. SCG -> SRB + MNE Club/League Split (July 2006) & Montenegro 2007/08+ UEFA Slots
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v087_scg_league_split_and_mne_uefa_2007"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v087_scg_league_split_and_mne_uefa_2007", rc);
        printf("         SCG->SRB+MNE 2006/07: SRB_D1=%.0f MNE_D1=%.0f (0 leaks) | MNE_UEFA_2007=%.0f (1 UCL+2 UC, 0 OOB) | sigs=%.0f/4\n",
               m[0], m[1], m[2], m[3]);
    }

    // 251. Part A: PLAYER_STATS_INFO R6025 (STREAMABLE _purecall) & NULL-Vtable Self-Heal Shield
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v088_psi_r6025_shield"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v088_psi_r6025_shield", rc);
        printf("         PSI R6025 Shield: healed=%.0f (null_vt=%.0f purecall_R6025=%.0f) | sigs=%.0f/5\n",
               m[0], m[1], m[2], m[3]);
    }

    // 252. Part C: Gibraltar (2014/15+) & Kosovo (2017/18+) + Simultaneous MNE+GIB+KOS UEFA Admission
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v088_gib_kos_mne_uefa_timeline"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v088_gib_kos_mne_uefa_timeline", rc);
        printf("         GIB+KOS+MNE UEFA: kos_clubs=%.0f | total_swaps=%.0f | UCL_Q1=%.0f UEFA_Q1=%.0f (0 OOB, 0 conflicts)\n",
               m[0], m[1], m[2], m[3]);
    }

    // 253. Part B: Modular Modern Transfer Market Engine (All 10 Submodules + Enabled=0 Fallback)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v088_transfer_market_modern"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v088_transfer_market_modern", rc);
        printf("         TransferMarket Mod: PA180_05=%.1fM PA180_24=%.1fM | FYD5m=%.1fM | sigs=%.0f/4 | Enabled=0 OK\n",
               m[0], m[1], m[2], m[3]);
    }

    // 254. v59 CMT RAM-Disk Auto-Spill (>32MB), Paired _dt/_id Recovery, Save/Load Coherency & Neg-Idx Guards
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v59_cmt_integrity_and_neg_idx"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v59_cmt_integrity_and_neg_idx", rc);
        printf("         CMT+NegIdx Fix: spill_ok=%.0fB | pair_rpb=%.0f/2 | neg_blk=%.0f/6 | sigs=%.0f/2\n",
               m[0], m[1], m[2], m[3]);
    }

    // 255. Historical Regens (Balotelli/Kroos/De Gea/Henderson): Debut Club, Contract, Face Remap & Retro Prefix
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v089_hist_regens_club_contract_faces"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v089_hist_regens_club_contract_faces", rc);
        printf("         HistRegens+Faces: stars_clubs=%.0f/4 | bal_exp=%.0f | v3_remaps=%.0f/4 | prefix_fix=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 256. Montenegro Full Lifecycle (2006->2007/08 UEFA->2008/09 WC 2010 Qual 53 Teams) & FSCG Crest Path
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v089_mne_full_lifecycle_and_fscg_crest"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v089_mne_full_lifecycle_and_fscg_crest", rc);
        printf("         MNE Lifecycle+FSCG: WC2010_UEFA=%.0f (%.0fx6+%.0fx5) | FSCG_crest=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 257. Replay UI Ghost-Box Guard, Skip-to-FT Margin, Both-Team Subs ABI, Replay Auto-Hide & xG v2 Calibration
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v089_replay_ui_subs_and_xg_calibration"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v089_replay_ui_subs_and_xg_calibration", rc);
        printf("         Replay+Subs+xG: pen=%.2f | blocked=%.3f | avg_team_xG=%.2f | skip_right=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 258. 2013/14 Era Integration, 5-Era Main Menu, WC 2014, GIB 2014/15, FormatEvolution & 5-Era Open World Gating
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v090_era_2013_14_and_open_world"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v090_era_2013_14_and_open_world", rc);
        printf("         Era 2013/14+OpenWorld: eras=%.0f | GIB_UCL=%.0f | Econ_2013->2024=%.2fx | WC=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 259. Dynamic Historical Scenarios ([HistoricalEvents]): 7 Upward-Only Takeovers, 11 Safe Renames & Schema v4 Save/Load
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v090_historical_events"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v090_historical_events", rc);
        printf("         HistoricalEvents: takeovers=%.0f | renames=%.0f | City08=%.0fM | NUFC21=%.0fM (0 fire on 24/26, v4 OK)\n",
               m[0], m[1], m[2], m[3]);
    }

    // 260. v0.9.1 Polish: Super Cup Rotation (>=2013), Transfers History Floor (63 sites), WC/Euro <=4/day & 1999 Hooks
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v091_polish_supercup_transfers_wc_spread"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v091_polish_supercup_transfers_wc_spread", rc);
        printf("         v0.9.1 Polish: SuperCup_arenas=%.0f | WC_max/d=%.0f | Euro_max/d=%.0f | YearSites=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 261. v0.9.2 1999/00 Fixes: Slash Label, Strict Face Isolation, O(1) Retro Logo/Kit Overlay & 7-Family Comp Renames
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v092_1999_fixes_gfx_overlay_and_comp_renames"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v092_1999_fixes_gfx_overlay_and_comp_renames", rc);
        printf("         v0.9.2 1999/00 Fixes: GfxOverlay=%.0f/10 | CompRenames=%.0f specs (%.0f families) | FaceIsol=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 262. v0.9.3 HD 2D++ Pitch Resize (sx!=sy), Right Penalty Box Containment & Match/Highlight Reset
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v093_hd2d_pitch_resize_and_match_reset"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v093_hd2d_pitch_resize_and_match_reset", rc);
        printf("         v0.9.3 HD 2D++ GeomFix: right_drift=%.4fpx | rbox_w=%.1fpx | reset_gen=+%.0f | clamp=OK\n",
               m[0], m[1], m[2]);
    }

    // 263. v0.9.3 UEFA Nations League Final Four Single-Host Venue Routing (All 4 Stage 5 Matches)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v093_nl_final_four_single_host"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v093_nl_final_four_single_host", rc);
        printf("         v0.9.3 NL FinalFour Host: cyc1=%.0f -> cyc2=%.0f (no repeat) | %.0f/4 matches single-host | fin_cap>=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 264. v0.9.3 1999/00 International Tournament Cycles (delta=-6, 10 fm.exe VAs) & Copa America 2001/2004
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v093_1999_intl_cycles_and_copa"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v093_1999_intl_cycles_and_copa", rc);
        printf("         v0.9.3 1999 Intl Cycles: %.0f fm.exe VAs (delta=-6) | Euro=%.0f WC=%.0f Copa=%.0f | 2005-2026 intact\n",
               m[0], m[1], m[2], m[3]);
    }

    // 265. v0.9.3 Historical EU Membership Timeline (1999 EU-15 -> 2004 +10 -> 2007 BUL/ROU -> 2013 CRO -> 2021 Brexit)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v093_eu_membership_timeline_1999_2026"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v093_eu_membership_timeline_1999_2026", rc);
        printf("         v0.9.3 EU Timeline: %.0f epochs | %.0f nations | POL_1999=%.0f ENG_2021_Brexit=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 266. v0.9.3 Historical Match Rules Gating by current_game_year (3->5 Subs, ET+1 2018, Bench 5->7->9, Away Goals 2021)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v093_match_rules_year_gating"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v093_match_rules_year_gating", rc);
        printf("         v0.9.3 Match Rules Gating: subs=%.0f->%.0f | EPL_bench=5->7->%.0f | club_renames=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 267. v0.9.4 Italy Pyramid Slot 152 Balanced Regionalizer, Slot 153 Fix & Damaged-Save Self-Heal (8-Season Conservation)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v094_italy_slot152_balanced_and_save_heal"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v094_italy_slot152_balanced_and_save_heal", rc);
        printf("         v0.9.4 Italy Slot152/153: 8yr active min C=%.0f D=%.0f Ecc=%.0f | inactive_D_min=%.0f (0 shrink)\n",
               m[0], m[1], m[2], m[3]);
    }

    // 268. v0.9.4 Modern France Barrages Play-Offs (16th L1 vs 3rd L2 + 16th L2 vs 3rd National, Era-Gated)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v094_france_barrages_playoffs"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v094_france_barrages_playoffs", rc);
        printf("         v0.9.4 France Barrages: L1=%.0f+%.0fPO | L2=%.0f+%.0fPO (retro 20-team 3/3 intact, 18/18/20 conserved)\n",
               m[0], m[1], m[2], m[3]);
    }

    // 269. v0.9.4 TEAM_CLUB comp_rid Bounds Guard (1999/00 0x009E82D9 idx=-255..-250 Regression Test)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v094_team_club_comp_rid_oob_guard"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v094_team_club_comp_rid_oob_guard", rc);
        printf("         v0.9.4 TEAM_CLUB OOB Guard: LAST_POS=%.0f NEXT_DIV=%.0f CONT_COMP=%.0f | caught=%.0f/6 (-255..-250)\n",
               m[0], m[1], m[2], m[3]);
    }

    // 270. v0.9.5 WC_ASIA/WC_AFRICA 1999 Year-Gate Symmetry (18 VAs) & CUP_STAGE::collect_teams (0x00B3E6E0) NULL Guard
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v095_wc_intl_year_symmetry_and_stage_guard"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v095_wc_intl_year_symmetry_and_stage_guard", rc);
        printf("         v0.9.5 WC Intl Symmetry+Guard: %.0f VAs (ASIA=%.0f/6 AFR=%.0f/4) | 0xB3E6E0 NULL_guards=%.0f/2\n",
               m[0], m[1], m[2], m[3]);
    }

    // 271. v0.9.6 Dynamic Tournament Format Evolution Timeline (1999 -> 2016 Euro24 -> 2018 NL -> 2021 UECL32 -> 2024 Swiss36 -> 2026 WC48)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v096_dynamic_format_evolution_timeline"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v096_dynamic_format_evolution_timeline", rc);
        printf("         v0.9.6 Dynamic Evolution: %.0f live transitions | WC26=%.0f WC30=%.0f | killswitch+sidecar=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 272. v0.9.7 eur_upd_coeff (0x00B63B66) 5-Year UEFA Coeff Array Min-6 OOB Guard
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v097_eur_upd_coeff_min6_oob_guard"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v097_eur_upd_coeff_min6_oob_guard", rc);
        printf("         v0.9.7 UEFA Coeff Min-6 Guard: pad0=+%.0f pad2=+%.0f pad6=+%.0f | min_slots=%.0f (0 OOB)\n",
               m[0], m[1], m[2], m[3]);
    }

    // 273. v0.9.7 Historical Legend Spawner: Portrait Bit 0x40, H/W, PSI History & Cross-Era Overlay
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v097_hist_legend_portraits_hw_psi_and_overlay"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v097_hist_legend_portraits_hw_psi_and_overlay", rc);
        printf("         v0.9.7 Legend Spawner: H/W=%.0f/%.0f | bit40+PSI=%.0f | cross-era_overlay+isolation=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }

    // 274. v0.9.8 GROUP_STAGE::draw (0x00B569A0) Seeded Underfill Crash & TEAM::get_nation Ptr Guard
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v098_gs_draw_seeded_underfill_and_team_nat_guard"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v098_gs_draw_seeded_underfill_and_team_nat_guard", rc);
        printf("         v0.9.8 GS_DRAW Guard: req=%.0f backfill=%.0f | mode_guard=%.0f | team_nat_ptrs=%.0f/4\n",
               m[0], m[1], m[2], m[3]);
    }

    // 275. v0.9.9 Block 1: International Tournament Hosts Authority & Invalid-Host Guard
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v099_tournament_hosts"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v099_tournament_hosts", rc);
        printf("         v0.9.9 Tournament Hosts: verified=%.0f | future_cycles=%.0f | invalid_blocked=%.0f (WC10=RSA, WC22=QAT, 0 Nepal)\n",
               m[0], m[1], m[2]);
    }

    // 276. v0.9.9 Block 2: Germany Ligapokal (109135) -> 1-Match DFL-Supercup (2010+)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v099_germany_supercup"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v099_germany_supercup", rc);
        printf("         v0.9.9 DFL-Supercup (109135): teams=%.0f (1-match Aug %.0f) | 2024 double=%.0f vs %.0f (<=2007 Ligapokal intact)\n",
               m[0], m[3], m[1], m[2]);
    }

    // 277. v0.9.9 Block 3: Exact 2024/25 UEFA Conference League Qualifying Access List (50 Q1 + 55 Q2 + 5 PO = 110 / 152)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v099_uecl_2024_25_qualifying"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v099_uecl_2024_25_qualifying", rc);
        printf("         v0.9.9 UECL 24/25 Exact: Q1=%.0f Q2_dir=%.0f PO_dir=%.0f | Stage0=%.0f (BUL/SVK=2Q2, LTU TransINVEST=Q2, MKD Tikves=Q1)\n",
               m[0], m[1], m[2], m[3]);
    }

    // 278. v0.9.9 Block 4: Germany Lower-League Pyramid 10-Season Conservation & Self-Heal (RL/OL/VL)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v099_germany_pyramid_stability"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v099_germany_pyramid_stability", rc);
        printf("         v0.9.9 Germany Pyramid 10-Yr: RL_min=%.0f/grp | OL=%.0f | VL=%.0f | damaged_healed=+%.0f (0 lost clubs)\n",
               m[0], m[1], m[2], m[3]);
    }

    // 248. v0.9.10 Zero-Risk Speedup #1: Match Engine Pure Geometry (1,000,000 inputs bit-exact + Before/After bench)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0910_match_geom_1m_and_bench"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v0910_match_geom_1m_and_bench", rc);
        printf("         v0.9.10 MatchGeom 1M (923AD0+965B20): 0/1,000,000 mismatches | 200k calls: %.2fms -> %.2fms (%.2fx, early_rej=%.1f%%)\n",
               m[0], m[1], m[2], m[3]);
    }

    // 249. v0.9.10 Zero-Risk Speedup #2: CompareStringW ASCII 0x20..0x7E 100% Sign Parity + Punctuation Fallback + Bench
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0910_compare_string_w_ascii_exact"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v0910_compare_string_w_ascii_exact", rc);
        printf("         v0.9.10 CompareStringW ASCII: %.0f pairs 0 mismatches | 200k cmp: %.2fms -> %.2fms (%.2fx)\n",
               m[0], m[1], m[2], m[3]);
    }

    // 250. v0.9.10 Zero-Risk Speedup #3+#4: MT19937 SSE2 (10k seeds) + AI Tail SSE2 (150k pairs) + Bench
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0910_mt19937_sse2_and_ai_tails"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v0910_mt19937_sse2_and_ai_tails", rc);
        printf("         v0.9.10 MT19937+AI: 10k seeds + %.0f AI pairs 0 diff | 25k twist: %.2fms -> %.2fms (%.2fx)\n",
               m[3], m[0], m[1], m[2]);
    }

    // 251. v0.9.10 Zero-Risk Speedup #5: Skin PNG/XML RAM Cache (<=128KB, Full-Path) + PKS 2048 WT + No .pkm + IO Bench
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0910_skin_cache_and_pks_no_pkm"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v0910_skin_cache_and_pks_no_pkm", rc);
        printf("         v0.9.10 Skin+PKS (0 .pkm cached): PKS_WT=%.0f/512 | 1k 16KB PNG opens: %.2fms -> %.2fms (%.2fx)\n",
               m[3], m[0], m[1], m[2]);
    }

    // 252. Module 49: seeds, conflict rules, thread limits; then Gates 1-3 with the real match engine
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_mt_match_pure"));
        double m[2] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_mt_match_pure", rc);
        printf("         Module 49 seeds: 100k pairs < 100000, worst chi2=%.1f (99 df), equal pairs=%.0f\n", m[0], m[1]);
    }

    // 253-256. Module 50: season speed-up, every prepared answer against the plain walk it replaces
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_season_squad_profile"));
        double m[5] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_season_squad_profile", rc);
        printf("         Module 50 squad profile: %.0f pairs, %.0f different | blocked %.0f, promoted %.0f | 200k buckets, %.0f different\n",
               m[0], m[1], m[2], m[3], m[4]);
    }
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_season_comment_index"));
        double m[5] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_season_comment_index", rc);
        printf("         Module 50 comment index: %.0f questions, %.0f different | found %.0f | %.0f rebuilds, last list %.0f entries\n",
               m[0], m[1], m[2], m[3], m[4]);
    }
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_season_wait_and_scan"));
        double m[2] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_season_wait_and_scan", rc);
    }
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_season_club_wants_lazy"));
        double m[5] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_season_club_wants_lazy", rc);
        printf("         Module 50 club wants: %.0f players, %.0f different | wanted %.0f | transfer list looked up %.0f -> %.0f times\n",
               m[0], m[1], m[2], m[3], m[4]);
    }
    // 257. v0.7.5.5 Crash #1 (CUP_STAGE int16 + bounds + PRD save), Crash #2 (geo-box vtable + COMP save), UEFA Super Cup No-ET
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0755_crashes_and_super_cup"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v0755_crashes_and_super_cup", rc);
        printf("         v0.7.5.6 Crash1-3+SuperCup+ReserveFallback+LAA: prd_healed=%.0f comp_heals=%.0f sc_tb=0x%04X asserts=%.0f/56\n",
               m[0], m[1], static_cast<unsigned>(m[2]), m[3]);
    }
    // 258. Module 54: Dynamic Era Graphics (4-cat logos/flags/players/kits, multi-stage years, Tier1>Tier2, fallback, kill-switch)
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0912_dynamic_era_graphics"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v0912_dynamic_era_graphics", rc);
        printf("         Module 54 DynamicEraGraphics (4-cat + det-map + row-year + kits + EraCutoffs): tier1=%.0f packs=%.0f tier2=%.0f asserts=%.0f/128\n",
               m[0], m[1], m[2], m[3]);
    }
    // 259. v0.9.13 Crash Shields (GROUP_STAGE 0x00B588EF + RULE_GROUP_LIST 0x0049A540) + Shared 0x00B662D0 + Emerging UEFA Coeffs/UECL-32/Swiss-36
    {
        ++total;
        auto fn = reinterpret_cast<V55TestFn>(GetProcAddress(dll, "fm2006_test_v0913_crash_shields_and_uefa_emerging"));
        double m[4] = {};
        int rc = fn ? fn(m) : -99;
        if (rc == 0) ++pass;
        printf("  [%s] %-46s rc=%d\n", rc == 0 ? "PASS" : "FAIL", "fm2006_test_v0913_crash_shields_and_uefa_emerging", rc);
        printf("         v0.9.13 Shields+UEFA_Emerging: asserts=%.0f/38 | nations=%.0f (MNE/GIB/KOS) | shared_00B662D0=%.0f | shields=%.0f\n",
               m[0], m[1], m[2], m[3]);
    }
    run_mt_gates(dll, false, false, pass, total);
    }

    if (created_temp_pl_hist) { DeleteFileW(pl_hist_buf); RemoveDirectoryW(pl_hist_dir); }
    printf("=== RESULT: %d/%d PASS ===\n", pass, total);
    return (pass == total) ? 0 : 1;
}
