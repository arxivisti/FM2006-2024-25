#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
build_patcher.py - 1-command reproducible CC0 1.0 build for create_fm2006_2024_exe.exe.
Zero external runtime DLL dependencies (imports ONLY Windows system DLLs).
"""
import hashlib
import os
import struct
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
SRC  = os.path.join(HERE, "create_fm2006_2024_exe.cpp")
HDR  = os.path.join(HERE, "fm2006_2024_patch_table.h")
OUT  = os.path.join(HERE, "create_fm2006_2024_exe.exe")


def list_pe_imports(exe_path: str) -> list:
    data = open(exe_path, "rb").read()
    e_lfanew = struct.unpack_from("<I", data, 0x3C)[0]
    assert data[e_lfanew:e_lfanew + 4] == b"PE\x00\x00"
    nsect = struct.unpack_from("<H", data, e_lfanew + 6)[0]
    opt_sz = struct.unpack_from("<H", data, e_lfanew + 20)[0]
    opt_off = e_lfanew + 24
    imp_rva, imp_sz = struct.unpack_from("<II", data, opt_off + 96 + 8)
    sect_off = opt_off + opt_sz
    sects = []
    for i in range(nsect):
        s = sect_off + i * 40
        vsz, va, rsz, roff = struct.unpack_from("<IIII", data, s + 8)
        sects.append((va, max(vsz, rsz), roff))

    def rva_to_off(rva: int) -> int:
        for va, span, roff in sects:
            if va <= rva < va + span:
                return roff + (rva - va)
        raise ValueError(f"Unmapped RVA 0x{rva:X}")

    dlls = []
    off = rva_to_off(imp_rva)
    while True:
        orig_thunk, ts, fwd, name_rva, first_thunk = struct.unpack_from("<IIIII", data, off)
        if orig_thunk == 0 and name_rva == 0 and first_thunk == 0:
            break
        noff = rva_to_off(name_rva)
        end = data.index(b"\x00", noff)
        dlls.append(data[noff:end].decode("ascii", errors="replace"))
        off += 20
    return dlls


def main() -> int:
    if not os.path.isfile(HDR):
        print(f"[ERROR] Missing {HDR}. Run gen_patch_table.py first.", file=sys.stderr)
        return 1

    cmd = [
        sys.executable, "-m", "ziglang", "c++",
        "-target", "x86-windows-gnu",
        "-std=c++17", "-Os", "-s",
        "-fno-exceptions", "-fno-rtti",
        "-municode",
        "-Wall", "-Wextra",
        SRC,
        "-lkernel32", "-luser32", "-lshell32",
        "-o", OUT,
    ]
    print("[BUILD]", " ".join(cmd))
    r = subprocess.run(cmd)
    if r.returncode != 0:
        return r.returncode

    sz = os.path.getsize(OUT)
    sha = hashlib.sha256(open(OUT, "rb").read()).hexdigest().upper()
    imps = list_pe_imports(OUT)
    allowed = {"kernel32.dll", "user32.dll", "shell32.dll", "msvcrt.dll", "advapi32.dll"}
    bad = [d for d in imps if d.lower() not in allowed and not d.lower().startswith("api-ms-win-crt-")]
    print(f"[OK] Built {OUT} ({sz:,} bytes) SHA-256={sha}")
    print(f"[OK] PE Imports: {imps}")
    if bad:
        print(f"[ERROR] Unexpected non-system DLL imports: {bad}", file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
