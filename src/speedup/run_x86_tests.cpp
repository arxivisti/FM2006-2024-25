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

int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0);
    const char* dll_path = (argc >= 2 && argv[1][0] != '-')
        ? argv[1]
        : ".\\fm2006_speedup.dll";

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

    if (created_temp_pl_hist) { DeleteFileW(pl_hist_buf); RemoveDirectoryW(pl_hist_dir); }
    printf("=== RESULT: %d/%d PASS ===\n", pass, total);
    return (pass == total) ? 0 : 1;
}
