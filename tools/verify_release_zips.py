#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
verify_release_zips.py -- Automated All-in-One Release Packaging Harness
========================================================================
Extracts each of the 3 OldSchool FM All-in-One release ZIPs into an isolated
temporary directory and verifies:
  - Archive integrity (ZIP CRC testzip == None) + 100% MANIFEST_SHA256.txt match
  - Required core binaries/configs: fm2006_speedup.dll, fm2006_speedup.ini,
    create_fm2006_2024_exe.exe, README_INSTALL.txt, LICENSE.md (non-zero sizes)
  - Complete FM 2006 database files (server_db.dat, client_db.dat, lang_db.dat,
    people_db.dat, pl_hist_dt.dat, pl_hist_id.dat, pl_hist_index.dat) with valid
    non-zero headers for every bundled era (1 DB in Full/Base, 6 full DBs in Multi-Era)
  - Full & Multi-Era: fm2006_pixel25d_viewer.exe + 6 pixel25d/assets/*.bin + pixel25d=1
  - Base: NO fm2006_pixel25d_viewer.exe / NO pixel25d/ + pixel25d=0
  - Multi-Era: DynamicFormatEvolution=1, all 6 complete DBs, 6 pixel25d .bin tables,
    and 6 era profile .bin tables (regens_1999_00/2005_06/2008_09/2013_14 + scg_to_mne_uids x2)
  - Zero junk/dev/copyright files (.log, .dmp, .pdb, .git, __pycache__, .bak, .fm,
    fm.exe, fm2006_2024.exe, uid_face_map, uid_remap, before/, self_test/)
  - Generates/verifies SHA256SUMS.txt and prints final size + SHA-256 summary table.

100% CC0 1.0 Universal (stdlib only, zero hardcoded user paths).
"""

import argparse
import hashlib
import os
import re
import shutil
import sys
import tempfile
import zipfile

CORE_DATS = (
    "server_db.dat",
    "client_db.dat",
    "lang_db.dat",
    "people_db.dat",
    "pl_hist_dt.dat",
    "pl_hist_id.dat",
    "pl_hist_index.dat",
)

PIXEL25D_BINS = (
    "pixel25d/assets/pixel25d_leaders.bin",
    "pixel25d/assets/pixel25d_player_traits.bin",
    "pixel25d/assets/pixel25d_player_traits_1999.bin",
    "pixel25d/assets/pixel25d_player_traits_2013.bin",
    "pixel25d/assets/pixel25d_player_traits_retro.bin",
    "pixel25d/assets/player_appearance.bin",
)

ERA_PROFILE_BINS = (
    "data/db_profiles/1999_00/regens_1999_00.bin",
    "data/db_profiles/1999_00/scg_to_mne_uids.bin",
    "data/db_profiles/2005_06/regens_2005_06.bin",
    "data/db_profiles/2005_06/scg_to_mne_uids.bin",
    "data/db_profiles/2008_09/regens_2008_09.bin",
    "data/db_profiles/2013_14/regens_2013_14.bin",
)

JUNK_EXTS = (".log", ".dmp", ".pdb", ".bak", ".bak_cards", ".tmp", ".fm", ".pyc")
JUNK_PARTS = ("/.git/", ".git/", "__pycache__", "/before/", "/self_test/", "uid_face_map", "uid_remap")


def sha256_file(path: str) -> str:
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for ch in iter(lambda: f.read(1 << 20), b""):
            h.update(ch)
    return h.hexdigest().upper()


def read_ini_val(ini_path: str, section: str, key: str):
    in_sec = False
    sec_hdr = f"[{section}]".lower()
    rx = re.compile(rf"^\s*{re.escape(key)}\s*=\s*([^\r\n;]*)", re.I)
    with open(ini_path, "r", encoding="utf-8", errors="replace") as f:
        for ln in f:
            s = ln.strip()
            if s.startswith("[") and s.endswith("]"):
                in_sec = (s.lower() == sec_hdr)
            elif in_sec:
                m = rx.match(ln)
                if m:
                    return m.group(1).strip()
    return None


def verify_one_zip(zip_path: str, mode: str, expected_dll_sha: str = ""):
    """mode: 'full' | 'base' | 'multiera'"""
    errors = []
    if not os.path.isfile(zip_path):
        return False, 0, "", [f"Missing ZIP: {zip_path}"]

    sz = os.path.getsize(zip_path)
    zsha = sha256_file(zip_path)

    tmp_dir = tempfile.mkdtemp(prefix=f"osfm_verify_{mode}_")
    try:
        with zipfile.ZipFile(zip_path, "r") as zf:
            bad = zf.testzip()
            if bad is not None:
                errors.append(f"ZIP CRC error on member: {bad}")
            names = zf.namelist()
            # Junk & forbidden file scan
            for n in names:
                nl = n.replace("\\", "/").lower()
                base = os.path.basename(nl)
                if base in ("fm.exe", "fm2006_2024.exe", "installed.json"):
                    errors.append(f"Forbidden binary/file in ZIP: {n}")
                if any(nl.endswith(ext) for ext in JUNK_EXTS):
                    errors.append(f"Junk extension in ZIP: {n}")
                if any(p in ("/" + nl) for p in JUNK_PARTS):
                    errors.append(f"Junk path in ZIP: {n}")
            zf.extractall(tmp_dir)

        def req_file(rel, min_bytes=1):
            fp = os.path.join(tmp_dir, rel.replace("/", os.sep))
            if not os.path.isfile(fp):
                errors.append(f"Missing required file: {rel}")
                return None
            fsz = os.path.getsize(fp)
            if fsz < min_bytes:
                errors.append(f"File too small ({fsz} B < {min_bytes} B): {rel}")
            return fp

        # Core required files
        dll_fp = req_file("fm2006_speedup.dll", 1_000_000)
        if dll_fp and expected_dll_sha:
            got_dll_sha = sha256_file(dll_fp)
            if got_dll_sha != expected_dll_sha.upper():
                errors.append(f"DLL SHA-256 mismatch: got={got_dll_sha} exp={expected_dll_sha.upper()}")
        ini_fp = req_file("fm2006_speedup.ini", 1_000)
        req_file("create_fm2006_2024_exe.exe", 20_000)
        req_file("README_INSTALL.txt", 200)
        req_file("LICENSE.md", 200)
        req_file("data/panels/match team stats full.xml", 1_000)
        man_fp = req_file("MANIFEST_SHA256.txt", 100)

        # Verify MANIFEST_SHA256.txt (100% file hash match)
        if man_fp:
            man_lines = [ln.strip() for ln in open(man_fp, "r", encoding="utf-8") if ln.strip()]
            for ln in man_lines:
                exp_h, rel = ln.split("  ", 1)
                fp = os.path.join(tmp_dir, rel.replace("/", os.sep))
                if not os.path.isfile(fp):
                    errors.append(f"Manifest entry missing on disk: {rel}")
                else:
                    got_h = sha256_file(fp)
                    if got_h != exp_h.upper():
                        errors.append(f"Manifest SHA-256 mismatch for {rel}: got={got_h[:12]} exp={exp_h[:12]}")

        # Verify DB folders
        db_roots = ["data/db"]
        if mode == "multiera":
            db_roots.extend([
                "data/db_profiles/1999_00",
                "data/db_profiles/2005_06",
                "data/db_profiles/2008_09",
                "data/db_profiles/2013_14",
                "data/db_profiles/2026_27",
            ])

        for root in db_roots:
            for dat in CORE_DATS:
                min_b = 50_000 if dat in ("pl_hist_id.dat", "pl_hist_index.dat") else 500_000
                fp = req_file(f"{root}/{dat}", min_b)
                if fp and dat in ("server_db.dat", "client_db.dat"):
                    hdr = open(fp, "rb").read(9)
                    if len(hdr) < 9 or hdr[:2] != b"\x02\x01":
                        errors.append(f"Unexpected FM06 DB header magic in {root}/{dat}: {hdr[:4].hex()}")
            if root.startswith("data/db_profiles/"):
                req_file(f"{root}/db_profile.ini", 50)

        # Viewer & INI assertions
        viewer_rel = "pixel25d/fm2006_pixel25d_viewer.exe"
        viewer_exists = os.path.isfile(os.path.join(tmp_dir, viewer_rel.replace("/", os.sep)))
        p25d_val = read_ini_val(ini_fp, "Match3D", "pixel25d") if ini_fp else None

        if mode in ("full", "multiera"):
            req_file(viewer_rel, 500_000)
            for b in PIXEL25D_BINS:
                req_file(b, 100_000)
            if p25d_val != "1":
                errors.append(f"Expected [Match3D] pixel25d=1, got {p25d_val!r}")
        elif mode == "base":
            if viewer_exists or os.path.isdir(os.path.join(tmp_dir, "pixel25d")):
                errors.append("Base edition MUST NOT contain fm2006_pixel25d_viewer.exe or pixel25d/")
            if p25d_val != "0":
                errors.append(f"Expected [Match3D] pixel25d=0 in Base, got {p25d_val!r}")

        if mode == "multiera":
            dfe = read_ini_val(ini_fp, "MultiEra", "DynamicFormatEvolution") if ini_fp else None
            if dfe != "1":
                errors.append(f"Expected [MultiEra] DynamicFormatEvolution=1, got {dfe!r}")
            deg = read_ini_val(ini_fp, "MultiEra", "dynamic_era_graphics") if ini_fp else None
            if deg != "1":
                errors.append(f"Expected [MultiEra] dynamic_era_graphics=1, got {deg!r}")
            for eb in ERA_PROFILE_BINS:
                req_file(eb, 1_000)
            req_file("data/graphics/era_overrides/era_graphics.ini", 1_000)
            req_file("data/graphics/era_overrides/custom/clubs/small/1139_pre2017.png", 100)
            req_file("data/graphics/era_overrides/custom/clubs/small/1135_pre2021.png", 100)
            ov_count = sum(1 for n in names if n.startswith("data/graphics/era_overrides/"))
            if ov_count < 700:
                errors.append(f"Expected >=700 Dynamic Era Graphics files, got {ov_count}")

        # Verify Zero-Risk Speedup + Season Speedup Suite flags present in INI
        if ini_fp:
            for k in (
                "fast_match_geom_sse2", "fast_strcmp_ascii", "fast_mt19937_sse2",
                "fast_skin_asset_cache", "fast_ai_tail_opt",
                "season_squad_cache", "season_no_idle_wait", "season_comment_index",
                "season_staff_scan", "season_shortlist_filter",
            ):
                if read_ini_val(ini_fp, "Speedup", k) != "1":
                    errors.append(f"Expected [Speedup] {k}=1")
            if read_ini_val(ini_fp, "Speedup", "mt_match_sim") != "0":
                errors.append("Expected [Speedup] mt_match_sim=0 (opt-in)")

    finally:
        shutil.rmtree(tmp_dir, ignore_errors=True)

    return len(errors) == 0, sz, zsha, errors


def main():
    ap = argparse.ArgumentParser(description="Verify all 3 OSFM All-in-One release ZIPs by extracting to temp dirs.")
    ap.add_argument("--release-dir", required=True, help="Directory containing the 3 All-in-One ZIPs")
    ap.add_argument("--main-dll-sha", default="", help="Optional expected SHA-256 of main fm2006_speedup.dll")
    ap.add_argument("--era-dll-sha", default="", help="Optional expected SHA-256 of exp/multi-era fm2006_speedup.dll")
    args = ap.parse_args()

    specs = [
        ("Full (v0.7.5.7)",         "full",     "OSFM_v0.7.5.7_Full_AllInOne_CC0.zip",      args.main_dll_sha),
        ("Base (base-0.5.7)",       "base",     "OSFM_base-0.5.7_Base_AllInOne_CC0.zip",    args.main_dll_sha),
        ("Multi-Era (era-0.2.5.7)", "multiera", "OSFM_MultiEra_era-0.2.5.7_AllInOne_CC0.zip", args.era_dll_sha),
    ]

    print("=== verify_release_zips.py: Extracting & Verifying All 3 All-in-One ZIPs ===")
    all_ok = True
    rows = []
    for label, mode, zname, dll_sha in specs:
        zp = os.path.join(args.release_dir, zname)
        ok, sz, sha, errs = verify_one_zip(zp, mode, dll_sha)
        rows.append((label, zname, sz, sha, ok))
        st = "PASS" if ok else "FAIL"
        print(f"  [{st}] {zname:48s} {sz/(1024*1024):7.2f} MB  SHA256={sha}")
        for e in errs:
            print(f"         ERR: {e}")
        if not ok:
            all_ok = False

    # Write / verify SHA256SUMS.txt
    sums_path = os.path.join(args.release_dir, "SHA256SUMS.txt")
    expected_sums = "\n".join(f"{sha}  {zname}" for _, zname, _, sha, _ in rows) + "\n"
    if os.path.isfile(sums_path):
        got_sums = open(sums_path, "r", encoding="utf-8").read()
        if got_sums.strip() != expected_sums.strip():
            print("  [FAIL] SHA256SUMS.txt content mismatch!")
            all_ok = False
        else:
            print(f"  [PASS] SHA256SUMS.txt matches all 3 archives ({sums_path})")
    else:
        with open(sums_path, "w", encoding="utf-8", newline="\n") as f:
            f.write(expected_sums)
        print(f"  [GEN ] Generated {sums_path}")

    print("\n=== RELEASE ARCHIVE SUMMARY TABLE ===")
    print(f"{'Edition':<26} | {'Archive':<44} | {'Size (MB)':>9} | {'Status'}")
    print("-" * 96)
    for label, zname, sz, sha, ok in rows:
        print(f"{label:<26} | {zname:<44} | {sz/(1024*1024):9.2f} | {'PASS' if ok else 'FAIL'}")

    print(f"\nOVERALL PACKAGING HARNESS: {'3/3 PASS' if all_ok else 'FAILED'}")
    sys.exit(0 if all_ok else 1)


if __name__ == "__main__":
    main()
