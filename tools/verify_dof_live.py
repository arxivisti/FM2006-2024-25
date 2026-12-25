#!/usr/bin/env python3
"""
FM 2006 (2024/25) v0.5.0 Director of Football — L6 Live Auto-Soak Launcher.

Clean-Room (CC0 1.0). Zero hardcoded personal paths.
Safety guarantees:
  * NEVER modifies, overwrites, or deletes any original user .fm save!
  * Copies the chosen .fm save to a temporary file (`dof_autoverify_tmp.fm`),
    runs fm2006_2024.exe with FM2006_DOF_MODE=1 + FM2006_DOF_AUTO_VERIFY=1,
    waits for completion (timeout 150s), deletes the temporary copy in `finally`,
    prints the honest 8-check PASS/FAIL table, and returns exit code 0 ONLY on 8/8 PASS.
"""

import argparse
import json
import os
import pathlib
import shutil
import subprocess
import sys
import time


TEMP_SAVE_STEM = "dof_autoverify_tmp"
TEMP_SAVE_FILE = TEMP_SAVE_STEM + ".fm"


def find_default_games_dir() -> pathlib.Path:
    home = pathlib.Path.home()
    candidates = [
        home / "Documents" / "Sports Interactive" / "Football Manager 2006" / "games",
        home / "My Documents" / "Sports Interactive" / "Football Manager 2006" / "games",
    ]
    for c in candidates:
        if c.is_dir():
            return c
    return candidates[0]


def find_latest_save(games_dir: pathlib.Path) -> pathlib.Path:
    if not games_dir.is_dir():
        raise FileNotFoundError(f"FM 2006 games folder not found: {games_dir}")
    saves = [
        p for p in games_dir.glob("*.fm")
        if p.is_file()
        and p.name.lower() != TEMP_SAVE_FILE.lower()
        and p.stat().st_size >= 100_000  # Skip tiny corrupt/stub files (e.g. 31B)
    ]
    if not saves:
        raise FileNotFoundError(f"No valid .fm save files (>=100 KB) found in: {games_dir}")
    saves.sort(key=lambda p: p.stat().st_mtime, reverse=True)
    return saves[0]


def find_default_exe() -> pathlib.Path:
    here = pathlib.Path(__file__).resolve().parent
    candidates = [
        here / "fm2006_2024.exe",
        here.parent / "fm2006_2024.exe",
        pathlib.Path.home() / "Downloads" / "FM2006sg" / "fm2006_2024.exe",
    ]
    for c in candidates:
        if c.is_file():
            return c
    raise FileNotFoundError("fm2006_2024.exe not found; pass --exe <path>")


def print_log_tail(log_path: pathlib.Path, n_lines: int = 30) -> None:
    if not log_path.is_file():
        print(f"[INFO] Log not found: {log_path}")
        return
    lines = log_path.read_text(encoding="utf-8", errors="replace").splitlines()
    print(f"--- Last {min(n_lines, len(lines))} lines of {log_path.name} ---")
    for ln in lines[-n_lines:]:
        print(" ", ln)


def main() -> int:
    if hasattr(sys.stdout, "reconfigure"):
        try:
            sys.stdout.reconfigure(encoding="utf-8", errors="replace")
        except Exception:
            pass

    ap = argparse.ArgumentParser(description="FM 2006 v0.5.0 DoF Mode L6 Live Auto-Soak Verifier")
    ap.add_argument("--save", type=str, default="", help="Path to source .fm save (READ-ONLY; copied to temp)")
    ap.add_argument("--exe", type=str, default="", help="Path to fm2006_2024.exe")
    ap.add_argument("--timeout", type=int, default=180, help="Process timeout in seconds (default 180)")
    ap.add_argument("--dll-watchdog", type=int, default=150, help="In-DLL watchdog timeout in seconds (default 150)")
    args = ap.parse_args()

    games_dir = find_default_games_dir()
    src_save = pathlib.Path(args.save).resolve() if args.save else find_latest_save(games_dir)
    if not src_save.is_file():
        print(f"[ERROR] Source save does not exist: {src_save}")
        return 2

    exe_path = pathlib.Path(args.exe).resolve() if args.exe else find_default_exe()
    if not exe_path.is_file():
        print(f"[ERROR] Game executable does not exist: {exe_path}")
        return 2

    game_dir = exe_path.parent
    audit_json = game_dir / "dof_live_audit.json"
    audit_txt = game_dir / "dof_live_audit.txt"
    crash_log = game_dir / "crash_newgame.log"

    # Place temporary copy inside FM 2006's default games folder so native GAME_MANAGER loads it cleanly
    target_dir = games_dir if games_dir.is_dir() else src_save.parent
    tmp_save = target_dir / TEMP_SAVE_FILE

    # Never collide with the user's source save!
    if tmp_save.resolve() == src_save.resolve():
        print("[ERROR] Refusing to overwrite source save!")
        return 2

    print(f"[L6 AUTO-SOAK] Source save (READ-ONLY): {src_save.name} ({src_save.stat().st_size:,} B)")
    print(f"[L6 AUTO-SOAK] Temporary copy:          {tmp_save}")
    print(f"[L6 AUTO-SOAK] Executable:              {exe_path}")

    # Clear previous audit outputs so stale results can NEVER be mistaken for fresh ones
    for old_f in (audit_json, audit_txt):
        if old_f.exists():
            old_f.unlink()

    shutil.copy2(src_save, tmp_save)

    env = os.environ.copy()
    env.pop("FM2006_NO_DOF", None)
    env["FM2006_DOF_MODE"] = "1"
    env["FM2006_DOF_AUTO_VERIFY"] = "1"
    env["FM2006_DOF_AUTO_SAVE_NAME"] = TEMP_SAVE_STEM
    env["FM2006_DOF_AUTO_TIMEOUT"] = str(args.dll_watchdog)
    if target_dir != games_dir:
        env["FM2006_DOF_AUTO_SAVE_DIR"] = str(target_dir)

    proc = None
    timed_out = False
    t0 = time.time()
    try:
        proc = subprocess.Popen([str(exe_path)], cwd=str(game_dir), env=env)
        try:
            proc.wait(timeout=args.timeout)
        except subprocess.TimeoutExpired:
            timed_out = True
            print(f"[ERROR] Timeout ({args.timeout}s) exceeded — terminating process...")
            proc.terminate()
            try:
                proc.wait(timeout=5)
            except subprocess.TimeoutExpired:
                proc.kill()
                proc.wait()
    finally:
        # Always remove temporary save copy (and any backup copy FM might create)
        for cleanup_p in (tmp_save, target_dir / (TEMP_SAVE_STEM + " (backup).fm")):
            if cleanup_p.exists():
                for _ in range(5):
                    try:
                        cleanup_p.unlink()
                        break
                    except PermissionError:
                        time.sleep(0.3)
        print(f"[L6 AUTO-SOAK] Temporary save deleted: {not tmp_save.exists()}")

    elapsed = time.time() - t0
    if timed_out or not audit_json.is_file():
        print(f"[FAIL] Auto-Soak did not produce {audit_json.name} (elapsed={elapsed:.1f}s, timed_out={timed_out})")
        print_log_tail(crash_log, 30)
        return 1

    data = json.loads(audit_json.read_text(encoding="utf-8", errors="replace"))
    checks = data.get("checks", [])
    passed = int(data.get("passed", 0))
    total = int(data.get("total", len(checks)))

    print("\n" + "=" * 96)
    print(f" FM 2006 v0.5.0 DoF Mode — L6 LIVE AUTO-SOAK RESULT: {passed}/{total} PASS "
          f"(elapsed={data.get('elapsed_s', elapsed):.1f}s, VEH_FAULTS={data.get('veh_faults', -1)})")
    print("=" * 96)
    for c in checks:
        cid = c.get("id", 0)
        name = c.get("name", "")
        status = c.get("status", "FAIL")
        detail = c.get("detail", "")
        print(f" CHECK {cid} [{name:<21}] | {status:<4} | {detail}")
    print("=" * 96)

    if passed != total or total != 8:
        print_log_tail(crash_log, 30)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
