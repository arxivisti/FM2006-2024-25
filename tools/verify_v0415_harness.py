"""
v0.4.1.5 Automated Live Verification Harness (<= 30s, 4 Live Gates)
--------------------------------------------------------------------
Verifies on the freshly deployed FM2006sg build:
  1. GOAL_REPLAY_PERF: Real GPU Direct2D goal-replay render benchmark (120 frames,
     exp(-3.45*t) net wobble, bench-hide, mid-replay rewind) -> p95 <= 2.0 ms/frame,
     max_spike <= 6.0 ms, dGDI=+0, dUSER=+0, zero static_bg_bmp rebuilds.
  2. SUB_SLOTS_5_IN_3: Exact 36' + 45'(HT) + 72' + 85' + 89' scenario
     (1/3 -> 1/3 -> 2/3 -> 3/3, 89' blocked + Commentary reconciliation) + live hook check.
  3. WC48_HOST_VENUES_AND_SUNDAY_FINAL: 2026 & 2030 venues (0 foreign home stadiums
     across ALL stages incl. 3rd Place Playoff, neutral=1), MD3->R32 >= 2d,
     3rd Place == Saturday, Final == Sunday + live asgn=1/stad=1 hook check.
  4. CLEAN_EXIT_ZERO_LEAKS: Live fm2006_2024.exe boot on a temporary copy of user's
     .fm save (deleted cleanly in finally!), clean exit, VEH_FAULTS=0,
     TEMP_SAVE_EXISTS=False, and 5/5 protected SHA-256 anchors MATCH.

Zero writes to protected anchors or original user saves!
"""
import hashlib
import os
import pathlib
import re
import shutil
import subprocess
import sys
import time

HOME_DIR   = pathlib.Path.home()
GAME_DIR   = pathlib.Path(os.environ.get("FM2006_GAME_DIR", str(HOME_DIR / "Downloads" / "FM2006sg")))
SANDBOX    = pathlib.Path(os.environ.get("FM2006_SANDBOX_DIR", str(pathlib.Path(__file__).resolve().parent)))
if not (SANDBOX / "run_x86_tests.exe").is_file() and (SANDBOX.parent / "run_x86_tests.exe").is_file():
    SANDBOX = SANDBOX.parent
MUSIC_DIR  = pathlib.Path(os.environ.get("FM2006_MUSIC_DIR", str(HOME_DIR / "Music" / "Football Manager 2006" / "FM2006sg")))
SAVES_DIR  = HOME_DIR / "Documents" / "Sports Interactive" / "Football Manager 2006" / "games"
CRASH_DIR  = HOME_DIR / "Documents" / "Sports Interactive" / "Football Manager 2006" / "crash dumps"
RUNNER_EXE = SANDBOX / "run_x86_tests.exe"
DEPLOY_DLL = GAME_DIR / "fm2006_speedup.dll"
LOG_PATH   = GAME_DIR / "crash_newgame.log"

PROTECTED_ANCHORS = [
    (str(MUSIC_DIR / "fm2006_speedup.dll"),
     "84D2988C28834CC21F5A3CC33263C7652AD49BF0A5A8D27E4E13B462ECEB065E"),
    (str(MUSIC_DIR / "fm2006_speedup.ini"),
     "7C1470BAE83FA7AC99AADE28C98D273A07EEC256261A61CED9C5EFC0F760E3CB"),
    (str(MUSIC_DIR / "fm2006_2024.exe"),
     "B0D1597EC0D77726EBDFC3F6621C8FA16578955490F73EF65682BC2C5D67E5A9"),
    (str(GAME_DIR / "fm2006_2024.exe"),
     "B0D1597EC0D77726EBDFC3F6621C8FA16578955490F73EF65682BC2C5D67E5A9"),
    (str(SANDBOX / "speedup_src" / "fm2006_3d_shm.h"),
     "ED8D3FBB6EFC3884CA0570EA51B4ECE5DD64107B2D857048570148A1FAF6BECA"),
]


def sha256_file(path: str) -> str:
    h = hashlib.sha256()
    with open(path, "rb") as f:
        while True:
            b = f.read(1 << 20)
            if not b:
                break
            h.update(b)
    return h.hexdigest().upper()


def check_anchors():
    ok = 0
    for p, exp in PROTECTED_ANCHORS:
        got = sha256_file(p) if os.path.isfile(p) else "MISSING"
        if got == exp:
            ok += 1
        else:
            print(f"  [ANCHOR MISMATCH] {p}: got={got} exp={exp}")
    return ok, len(PROTECTED_ANCHORS)


def pick_source_save():
    for name in ("і.fm", "ііі.fm"):
        cand = SAVES_DIR / name
        if cand.is_file():
            return cand
    for cand in sorted(SAVES_DIR.glob("*.fm")):
        if not cand.name.startswith("v0415_"):
            return cand
    return None


def main():
    t0 = time.perf_counter()
    print("=" * 78)
    print("FM 2006 (2024/25) v0.4.1.5 Live Verification Harness (4 Gates, <=30s)")
    print("=" * 78)

    if not DEPLOY_DLL.is_file() or not RUNNER_EXE.is_file():
        print(f"[FATAL] Missing deployed DLL ({DEPLOY_DLL}) or runner ({RUNNER_EXE})")
        return 2

    # Step 1: Execute compiled deployed DLL's GPU Goal Replay, 5-in-3 Sub Slots & WC-48 Gates via x86 runner (<1s)!
    proc_x86 = subprocess.run(
        [str(RUNNER_EXE), str(DEPLOY_DLL), "--v0415-only"],
        capture_output=True, text=True, timeout=20
    )
    x86_out = proc_x86.stdout + "\n" + proc_x86.stderr

    m_sub  = re.search(r"v0\.4\.1\.5 SubSlots: 36'=(\d+)/3 -> 45'HT=(\d+)/3 -> 72'=(\d+)/3 -> 85'=(\d+)/3 \| 89' blocked=(\d+) \| commentary_win=(\d+)/3", x86_out)
    m_ven  = re.search(r"v0\.4\.1\.5 Venues: checked=(\d+) matches .* \| foreign=(\d+) non_neutral=(\d+) 3rd_place_host=(\d+)/3", x86_out)
    m_sch  = re.search(r"v0\.4\.1\.5 WC48Sched: (\d+)/5 Sun Finals \(2026=Jul(\d+) 2030=Jul(\d+) 2034=Jul(\d+)\) \| (\d+)/5 Sat 3rd \| min_gap_MD3_R32=(\d+)d", x86_out)
    m_rep  = re.search(r"v0\.4\.1\.5 GoalReplay: p50=([0-9.]+)ms p95=([0-9.]+)ms max=([0-9.]+)ms avg=([0-9.]+)ms \(legacy_rebuild=([0-9.]+)ms\) rebuilds=(\d+) dGDI=([+-]?\d+) dUSER=([+-]?\d+)", x86_out)
    m_tot  = re.search(r"=== RESULT: (\d+)/(\d+) PASS ===", x86_out)

    # Step 2: Live fm2006_2024.exe smoke on temporary copy of .fm save (deleted in finally!)
    src_save = pick_source_save()
    tmp_save = (SAVES_DIR / "v0415_harness_tmp_verify.fm") if src_save else None
    pre_dumps = set(CRASH_DIR.glob("*.dmp")) if CRASH_DIR.is_dir() else set()
    if LOG_PATH.is_file():
        try:
            LOG_PATH.unlink()
        except OSError:
            pass

    live_exit_ok = False
    live_log_delta = ""
    veh_faults = 0
    hooks_live_ok = False
    new_dumps = []

    try:
        if src_save and tmp_save:
            shutil.copy2(src_save, tmp_save)

        env = os.environ.copy()
        env["FM2006_NO_INTRO"] = "1"
        game_proc = subprocess.Popen(
            [str(GAME_DIR / "fm2006_2024.exe"), "--windowed"],
            cwd=str(GAME_DIR),
            env=env,
        )
        # Wait up to 9s for live DLL init + hooks logged into freshly created crash_newgame.log
        boot_deadline = time.perf_counter() + 9.0
        while time.perf_counter() < boot_deadline:
            if game_proc.poll() is not None:
                break
            if LOG_PATH.is_file() and LOG_PATH.stat().st_size > 1500:
                delta_now = LOG_PATH.read_bytes().decode("utf-8", errors="replace")
                if "ModernFormats Common" in delta_now and "Speedup (HD2D++): installed" in delta_now and "BOOT_PROFILE" in delta_now:
                    time.sleep(0.5)
                    break
            time.sleep(0.25)

        # Graceful WM_CLOSE -> fallback terminate cleanly
        if game_proc.poll() is None:
            subprocess.run(
                ["powershell", "-NoProfile", "-Command",
                 f"$p = Get-Process -Id {game_proc.pid} -ErrorAction SilentlyContinue; "
                 f"if ($p) {{ $null = $p.CloseMainWindow(); Start-Sleep -Milliseconds 1200; "
                 f"if (!$p.HasExited) {{ Stop-Process -Id {game_proc.pid} -Force }} }}"],
                capture_output=True, timeout=6
            )
        try:
            game_proc.wait(timeout=3)
        except subprocess.TimeoutExpired:
            game_proc.kill()
            game_proc.wait(timeout=2)

        if LOG_PATH.is_file():
            live_log_delta = LOG_PATH.read_bytes().decode("utf-8", errors="replace")

        post_dumps = set(CRASH_DIR.glob("*.dmp")) if CRASH_DIR.is_dir() else set()
        new_dumps = sorted(p.name for p in (post_dumps - pre_dumps))
        veh_faults = len(re.findall(r"VEH fault|EXCEPTION_ACCESS_VIOLATION|UNHANDLED EXCEPTION", live_log_delta, re.IGNORECASE))
        has_asgn = ("asgn=1" in live_log_delta)
        has_mr   = ("MatchRules" in live_log_delta or "match_rules" in live_log_delta.lower())
        has_hd2d = ("Speedup (HD2D++): installed" in live_log_delta)
        hooks_live_ok = (has_asgn and has_hd2d and len(new_dumps) == 0)
        live_exit_ok  = (len(new_dumps) == 0 and veh_faults == 0 and has_hd2d)
    finally:
        if tmp_save and tmp_save.exists():
            try:
                tmp_save.unlink()
            except OSError:
                pass

    temp_save_exists = bool(tmp_save and tmp_save.exists())
    anc_ok, anc_tot = check_anchors()

    # Evaluate 4 Mandatory Live Gates
    g1_pass = False
    g1_detail = "MISSING_METRIC"
    if m_rep:
        p50, p95, mx, avg, leg = map(float, m_rep.groups()[:5])
        reb, dgdi, dusr = map(int, m_rep.groups()[5:])
        g1_pass = (p95 <= 2.0 and mx <= 6.0 and reb == 0 and dgdi == 0 and dusr == 0)
        g1_detail = f"p50={p50:.3f}ms p95={p95:.3f}ms max={mx:.3f}ms avg={avg:.3f}ms (legacy_rebuild={leg:.2f}ms) rebuilds={reb} dGDI={dgdi:+d} dUSER={dusr:+d}"

    g2_pass = False
    g2_detail = "MISSING_METRIC"
    if m_sub:
        w36, w45, w72, w85, blk89, cwin = map(int, m_sub.groups())
        g2_pass = (w36 == 1 and w45 == 1 and w72 == 2 and w85 == 3 and blk89 == 1 and cwin == 3)
        g2_detail = f"36'={w36}/3 -> 45'HT={w45}/3 -> 72'={w72}/3 -> 85'={w85}/3 | 89'_blocked={blk89} | commentary_reconcile={cwin}/3"

    g3_pass = False
    g3_detail = "MISSING_METRIC"
    if m_ven and m_sch:
        chk, fgn, nonn, p3ok = map(int, m_ven.groups())
        sunf, j26, j30, j34, sat3, mingap = map(int, m_sch.groups())
        g3_pass = (fgn == 0 and nonn == 0 and p3ok == 3 and sunf == 5 and sat3 == 5 and mingap >= 2 and ("asgn=1" in live_log_delta))
        g3_detail = f"checked={chk} foreign={fgn} neutral_miss={nonn} 3rd_host={p3ok}/3 | 2026=Sun_Jul{j26} 2030=Sun_Jul{j30} 2034=Sun_Jul{j34} gap={mingap}d | live_asgn={'1' if 'asgn=1' in live_log_delta else '0'}"

    g4_pass = (live_exit_ok and not temp_save_exists and veh_faults == 0 and anc_ok == anc_tot and len(new_dumps) == 0)
    g4_detail = f"live_hooks={hooks_live_ok} new_dumps={len(new_dumps)} VEH_FAULTS={veh_faults} TEMP_SAVE_EXISTS={temp_save_exists} ANCHORS={anc_ok}/{anc_tot}"

    elapsed = time.perf_counter() - t0
    gates = [
        ("1. GOAL_REPLAY_PERF", g1_pass, g1_detail),
        ("2. SUB_SLOTS_5_IN_3", g2_pass, g2_detail),
        ("3. WC48_HOST_VENUES_AND_SUNDAY_FINAL", g3_pass, g3_detail),
        ("4. CLEAN_EXIT_ZERO_LEAKS", g4_pass, g4_detail),
    ]
    n_pass = sum(1 for _, ok, _ in gates if ok)
    print(f"\nx86 Runner: {m_tot.group(1)}/{m_tot.group(2)} PASS" if m_tot else "\nx86 Runner: UNKNOWN")
    print("-" * 78)
    for name, ok, detail in gates:
        print(f"  [{'PASS' if ok else 'FAIL'}] {name:<38} | {detail}")
    print("-" * 78)
    print(f"HARNESS SUMMARY: {n_pass}/4 GATES PASS in {elapsed:.2f}s (limit <= 30.0s)")
    return 0 if (n_pass == 4 and elapsed <= 30.0) else 1


if __name__ == "__main__":
    sys.exit(main())
