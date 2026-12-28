"""Builds fm2006_pixel25d_viewer.exe and the test programs.

    python -B build.py            viewer + tests
    python -B build.py viewer     only the viewer
    python -B build.py dev_sheet  only one target

Everything the compiler writes (its caches and temporary files included) stays in
build/ next to this script. Nothing outside the project folder is ever opened for
writing; the original telemetry header is only read, to prove that our copy of
the contract is still identical.
"""
import hashlib
import os
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.abspath(__file__))
BUILD = os.path.join(ROOT, "build")
CONTRACT = os.path.join(ROOT, "contracts_readonly", "fm2006_3d_shm.h")
ORIGINAL = os.path.normpath(os.path.join(ROOT, "..", "fm2006_mod_v04_beta", "speedup_src", "fm2006_3d_shm.h"))

COMMON = [
    "-std=c++20", "-O2", "-fno-ident",
    "-Wall", "-Wextra", "-Wshadow", "-Werror",
]
SYSTEM_LIBS = ["-ld3d11", "-ldxgi", "-ld3dcompiler_47", "-luser32", "-lgdi32", "-ldwmapi", "-lshell32", "-lwinmm", "-lpsapi"]

TARGETS = {
    "viewer": (["src/main.cpp"], "fm2006_pixel25d_viewer.exe", ["-s", "-Wl,--subsystem,windows"] + SYSTEM_LIBS),
    "tests": (["tests/test_main.cpp"], "build/pixel25d_tests.exe", SYSTEM_LIBS),
    "fake_fm": (["tests/fake_fm.cpp"], "build/fake_fm.exe", ["-lwinmm"]),
    "dev_sheet": (["tests/dev_sheet.cpp"], "build/dev_sheet.exe", []),
    # 32 bits, at the game's own base address, with room for the addresses the DLL looks at
    "stage": (["tests/stage.cpp"], "build/stage/stage.exe", ["-municode", "-Wl,--image-base,0x400000", "-Wl,--no-dynamicbase", "-luser32", "-lgdi32", "-ldwmapi", "-lwinmm"]),
}
TARGET_32 = {"stage"}
DEFAULT = ["viewer", "tests", "fake_fm", "stage"]


def sha256(path):
    with open(path, "rb") as f:
        return hashlib.sha256(f.read()).hexdigest().upper()


def check_contract():
    ours = sha256(CONTRACT)
    with open(os.path.join(ROOT, "contracts_readonly", "SHA256SUMS.txt"), encoding="ascii") as f:
        pinned = {name: digest for digest, name in (line.split() for line in f if not line.startswith("#"))}
    if ours != pinned["fm2006_3d_shm.h"]:
        sys.exit("contracts_readonly/fm2006_3d_shm.h was changed: it must stay an exact copy")
    if os.path.isfile(ORIGINAL):
        if sha256(ORIGINAL) != ours:
            sys.exit("the mod now ships a different fm2006_3d_shm.h: copy it again and review the parser")
        print("contract   identical to the mod's header")
    else:
        print("contract   pinned copy (the mod folder is not here)")


def build(name, env):
    sources, out, extra = TARGETS[name]
    target = "x86-windows-gnu" if name in TARGET_32 else "x86_64-windows-gnu"
    os.makedirs(os.path.dirname(os.path.join(ROOT, out)), exist_ok=True)
    cmd = [sys.executable, "-B", "-m", "ziglang", "c++", "-target", target, *COMMON, *(os.path.join(ROOT, s) for s in sources), *extra,
           "-o", os.path.join(ROOT, out)]
    t0 = time.perf_counter()
    # The release of the mod is tested on the same machine, so stay out of its way.
    res = subprocess.run(cmd, cwd=ROOT, env=env, capture_output=True, text=True, creationflags=subprocess.BELOW_NORMAL_PRIORITY_CLASS)
    text = (res.stdout + res.stderr).strip()
    if text:
        print(text)
    if res.returncode:
        print(f"{name}: build failed ({res.returncode})")
        return False
    print(f"{name:<10} {out}  {os.path.getsize(os.path.join(ROOT, out)):,} bytes  {time.perf_counter() - t0:.1f} s"
          + ("" if text else "  no warnings"))
    return True


def main():
    env = dict(os.environ)
    for key, folder in (("ZIG_GLOBAL_CACHE_DIR", "zig-global"), ("ZIG_LOCAL_CACHE_DIR", "zig-local"), ("TMP", "tmp"), ("TEMP", "tmp")):
        path = os.path.join(BUILD, folder)
        os.makedirs(path, exist_ok=True)
        env[key] = path
    check_contract()
    names = sys.argv[1:] or DEFAULT
    with ThreadPoolExecutor(len(names)) as pool:  # one compiler process per program
        if not all(list(pool.map(lambda n: build(n, env), names))):
            sys.exit(1)


if __name__ == "__main__":
    main()
