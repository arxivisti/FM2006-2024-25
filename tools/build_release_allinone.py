#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
build_release_allinone.py -- Build 3 Self-Contained All-in-One OSFM Release ZIPs
================================================================================
Packages OldSchool FM (OSFM) into 3 single-archive "extract & play" editions:
  1. OSFM_v0.7.5.7_Full_AllInOne_CC0.zip        (main: DLL + INI pixel25d=1 + Pixel 2.5D v2.4 + 2024/25 DB + patcher)
  2. OSFM_base-0.5.7_Base_AllInOne_CC0.zip      (main: DLL + INI pixel25d=0 + 2024/25 DB + patcher, NO viewer)
  3. OSFM_MultiEra_era-0.2.5.7_AllInOne_CC0.zip (exp/multi-era: DLL + INI pixel25d=1/DynamicFormatEvolution=1/dynamic_era_graphics=1 +
                                                 Pixel 2.5D v2.4 + Dynamic Era Graphics pack + ALL 6 DBs + 6 pixel25d .bin + 6 era .bin + patcher)

Outputs all 3 ZIPs + SHA256SUMS.txt into --out-dir (outside git!).
100% CC0 1.0 Universal (stdlib only, zero hardcoded user paths).
"""

import argparse
import hashlib
import os
import re
import subprocess
import sys
import zipfile

CORE_DAT_FILES = (
    "server_db.dat",
    "client_db.dat",
    "lang_db.dat",
    "people_db.dat",
    "pl_hist_dt.dat",
    "pl_hist_id.dat",
    "pl_hist_index.dat",
)

PIXEL25D_BIN_FILES = (
    "pixel25d_leaders.bin",
    "pixel25d_player_traits.bin",
    "pixel25d_player_traits_1999.bin",
    "pixel25d_player_traits_2013.bin",
    "pixel25d_player_traits_retro.bin",
    "player_appearance.bin",
)

DB_EXTRA_ALLOW_EXTS = (".edt", ".ddt", ".ini", ".bin", ".lnc")
DB_JSON_ALLOW_PREFIX = ("regens_",)
FORBIDDEN_FRAGMENTS = (".bak", ".log", ".dmp", ".pdb", ".tmp", "__pycache__", ".git", "uid_face_map", "uid_remap")

README_FULL = """OldSchool FM (OSFM) v0.7.5.7 Full - All-in-One Edition (2024/25)
=================================================================
Everything is inside this single archive: engine DLL, Pixel 2.5D v2.4 viewer,
HD 2D++ renderer, full 2024/25 database, modern skin, and executable patcher.

3-STEP INSTALLATION
-------------------
1. Start with a clean, legal Football Manager 2006 v6.0.2 (build 72973) folder
   containing your original fm.exe.
2. Extract ALL contents of this archive directly into your FM 2006 folder,
   overwriting existing files when prompted.
3. Run create_fm2006_2024_exe.exe once (creates fm2006_2024.exe next to fm.exe),
   then launch fm2006_2024.exe and start a New Game!

HOTKEYS & TIPS
--------------
- Recommended setup: 5-10 nations, Top 1-2 divisions (great speed + realism).
- In-match: F9 toggles HD 2D++ / classic 2D; F10 launches Pixel 2.5D v2.4;
  F6 / Alt+F6 cycles Match Analytics overlays and sidebar.
- Season Speedup Suite (5 season_* switches) is enabled by default (up to 35%
  faster holidaying, eliminates 84s Dec 6 freeze, identical game/RNG results).
  To disable any switch individually, set it to =0 under [Speedup] in
  fm2006_speedup.ini. Experimental mt_match_sim=0 stays opt-in.
- Optional Graphics Megapack (faces/logos/kits): see the GitHub README link.
"""

README_BASE = """OldSchool FM (OSFM) base-0.5.7 Base - All-in-One Edition (2024/25)
===================================================================
Lightweight single-archive edition: modern engine DLL, Zero-Risk Speedup Suite,
HD 2D++ renderer, full 2024/25 database, modern skin, and executable patcher.
Does NOT include the Pixel 2.5D viewer (pixel25d=0 by default).

3-STEP INSTALLATION
-------------------
1. Start with a clean, legal Football Manager 2006 v6.0.2 (build 72973) folder
   containing your original fm.exe.
2. Extract ALL contents of this archive directly into your FM 2006 folder,
   overwriting existing files when prompted.
3. Run create_fm2006_2024_exe.exe once (creates fm2006_2024.exe next to fm.exe),
   then launch fm2006_2024.exe and start a New Game!

HOTKEYS & TIPS
--------------
- Recommended setup: 5-10 nations, Top 1-2 divisions.
- In-match: F9 toggles HD 2D++ / classic 2D; F6 / Alt+F6 cycles Analytics.
- Season Speedup Suite (5 season_* switches) is enabled by default (set any
  switch to =0 under [Speedup] in fm2006_speedup.ini to disable).
- Want the Pixel 2.5D v2.4 match viewer? Download the Full or Multi-Era archive.
"""

README_MULTIEARA = """OldSchool FM (OSFM) Multi-Era Beta (era-0.2.5.7) - All-in-One Edition
=====================================================================
Single-archive Multi-Era edition with ALL 6 playable start eras built in:
  1999/00 | 2005/06 | 2008/09 | 2013/14 | 2024/25 | 2026/27
Includes engine DLL, Pixel 2.5D v2.4 viewer with era-accurate aesthetics,
Dynamic Era Graphics pack (data/graphics/era_overrides/ + era_graphics.ini),
dynamic tournament format evolution (DynamicFormatEvolution=1), emerging UEFA
nations (Montenegro/Gibraltar/Kosovo slots & live UEFA coefficients), historical
regens & events, full 6 databases, and executable patcher.

3-STEP INSTALLATION
-------------------
1. Start with a clean, legal Football Manager 2006 v6.0.2 (build 72973) folder
   containing your original fm.exe.
2. Extract ALL contents of this archive directly into your FM 2006 folder,
   overwriting existing files when prompted.
3. Run create_fm2006_2024_exe.exe once (creates fm2006_2024.exe next to fm.exe),
   then launch fm2006_2024.exe, pick your era on the Main Menu, and start a New Game!

NOTES & TIPS
------------
- Recommended setup: 5-10 nations, Top 1-2 divisions for fast multi-decade saves.
- Beta notice: Multi-Era (especially long 1999->2030+ dynamic format transitions)
  is actively tested; for the rock-solid 2024/25 experience, use v0.7.5.7 Full.
- Dynamic Era Graphics (dynamic_era_graphics=1) switches club/league crests,
  flags, and history-table badges automatically by era/year (edit [EraCutoffs]
  in data/graphics/era_overrides/era_graphics.ini, or set =0 to roll back).
- Season Speedup Suite (5 season_* switches) is enabled by default (set any
  switch to =0 under [Speedup] in fm2006_speedup.ini to disable).
- In-match: F9 toggles HD 2D++; F10 launches Pixel 2.5D v2.4; F6 / Alt+F6 Analytics.
"""


def sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest().upper()


def sha256_file(path: str) -> str:
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for ch in iter(lambda: f.read(1 << 20), b""):
            h.update(ch)
    return h.hexdigest().upper()


def git_read_file(repo_dir: str, ref: str, rel_path: str) -> bytes:
    res = subprocess.run(
        ["git", "-C", repo_dir, "show", f"{ref}:{rel_path}"],
        capture_output=True,
        check=True,
    )
    return res.stdout


def set_ini_key(ini_text: str, section: str, key: str, value: str) -> str:
    lines = ini_text.splitlines(keepends=True)
    in_sec = False
    replaced = False
    out = []
    sec_hdr = f"[{section}]".lower()
    key_rx = re.compile(rf"^(\s*{re.escape(key)}\s*=\s*)([^\r\n;]*)(.*)$", re.I)
    for ln in lines:
        s = ln.strip()
        if s.startswith("[") and s.endswith("]"):
            in_sec = (s.lower() == sec_hdr)
        elif in_sec:
            m = key_rx.match(ln)
            if m:
                eol = "\r\n" if ln.endswith("\r\n") else ("\n" if ln.endswith("\n") else "")
                ln = f"{m.group(1)}{value}{m.group(3).rstrip(chr(13)+chr(10))}{eol}"
                replaced = True
        out.append(ln)
    assert replaced, f"INI key [{section}] {key} not found!"
    return "".join(out)


def _is_forbidden(rel_path: str) -> bool:
    low = rel_path.replace("\\", "/").lower()
    if low.endswith(".fm") or low.endswith("fm.exe") or low.endswith("fm2006_2024.exe"):
        return True
    return any(frag in low for frag in FORBIDDEN_FRAGMENTS)


def collect_db_entries(db_dir: str, arc_prefix: str):
    """Return sorted list of (arc_name, src_path) for one clean FM 2006 DB folder."""
    entries = []
    for dat in CORE_DAT_FILES:
        fp = os.path.join(db_dir, dat)
        assert os.path.isfile(fp) and os.path.getsize(fp) > 0, f"Missing/empty core DB file: {fp}"
        entries.append((f"{arc_prefix}/{dat}", fp))

    for root, dirs, files in os.walk(db_dir):
        dirs[:] = sorted(d for d in dirs if not d.startswith(".") and d.lower() != "__pycache__")
        for fn in sorted(files):
            fp = os.path.join(root, fn)
            rel = os.path.relpath(fp, db_dir).replace("\\", "/")
            if rel in CORE_DAT_FILES:
                continue
            if _is_forbidden(rel):
                continue
            low = fn.lower()
            if low.endswith(DB_EXTRA_ALLOW_EXTS) or (low.endswith(".json") and low.startswith(DB_JSON_ALLOW_PREFIX)):
                entries.append((f"{arc_prefix}/{rel}", fp))
    return entries


def collect_common_ui_entries(game_dir: str, ref_zip_path: str, include_events: bool):
    """Collect modded UI XMLs, modern wide skin, and optional DoF/Owner event JSONs."""
    entries = {}  # arc_name -> src_path (or bytes)

    # Pull clean modded skin + intro/settings/panels from reference v0.7.5.3 zip, then override with live updated files!
    with zipfile.ZipFile(ref_zip_path, "r") as rzf:
        for name in rzf.namelist():
            if name.startswith("data/skins/") or name in (
                "data/panels/match notification.xml",
                "data/panels/team information.xml",
                "data/screens/intro.xml",
                "data/settings/settings.xml",
            ):
                live_fp = os.path.join(game_dir, name.replace("/", os.sep))
                if os.path.isfile(live_fp):
                    entries[name] = live_fp
                else:
                    entries[name] = rzf.read(name)

    # Always include our updated wider-column match team stats full.xml overrides
    for rel in (
        "data/panels/match team stats full.xml",
        "data/skins/cappuccino/panels/match team stats full.xml",
        "data/skins/fm2006_modern_wide/panels/match team stats full.xml",
    ):
        fp = os.path.join(game_dir, rel.replace("/", os.sep))
        if os.path.isfile(fp):
            entries[rel] = fp

    if include_events:
        for rel in ("data/dof_events.json", "data/owner_events.json"):
            fp = os.path.join(game_dir, rel.replace("/", os.sep))
            if os.path.isfile(fp):
                entries[rel] = fp
            else:
                with zipfile.ZipFile(ref_zip_path, "r") as rzf:
                    if rel in rzf.namelist():
                        entries[rel] = rzf.read(rel)
    return entries


def collect_pixel25d_entries(game_dir: str):
    entries = {}
    viewer = os.path.join(game_dir, "pixel25d", "fm2006_pixel25d_viewer.exe")
    assert os.path.isfile(viewer) and os.path.getsize(viewer) > 0, f"Missing viewer: {viewer}"
    entries["pixel25d/fm2006_pixel25d_viewer.exe"] = viewer
    for bfn in PIXEL25D_BIN_FILES:
        bfp = os.path.join(game_dir, "pixel25d", "assets", bfn)
        assert os.path.isfile(bfp) and os.path.getsize(bfp) > 0, f"Missing pixel25d asset: {bfp}"
        entries[f"pixel25d/assets/{bfn}"] = bfp
    return entries


def collect_era_overrides_entries(game_dir: str):
    """Collect the complete Dynamic Era Graphics pack (data/graphics/era_overrides/*)."""
    ov_dir = os.path.join(game_dir, "data", "graphics", "era_overrides")
    ini_fp = os.path.join(ov_dir, "era_graphics.ini")
    assert os.path.isdir(ov_dir) and os.path.isfile(ini_fp), f"Missing Dynamic Era Graphics pack: {ini_fp}"
    entries = {}
    for root, dirs, files in os.walk(ov_dir):
        dirs[:] = sorted(d for d in dirs if not d.startswith(".") and d.lower() != "__pycache__")
        for fn in sorted(files):
            fp = os.path.join(root, fn)
            rel = os.path.relpath(fp, ov_dir).replace("\\", "/")
            if _is_forbidden(rel):
                continue
            low = fn.lower()
            if low.endswith((".png", ".ini", ".xml", ".txt")):
                entries[f"data/graphics/era_overrides/{rel}"] = fp
    assert len(entries) >= 700, f"Expected full Dynamic Era Graphics pack (>=700 files), got {len(entries)}"
    return entries


def build_zip(out_zip: str, items: dict):
    """Write zip deterministically with MANIFEST_SHA256.txt; items maps arc_name -> filepath or bytes."""
    manifest_lines = []
    tmp_zip = out_zip + ".tmp"
    with zipfile.ZipFile(tmp_zip, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=6) as zf:
        for arc in sorted(items.keys()):
            assert not _is_forbidden(arc), f"Forbidden file attempted in archive: {arc}"
            val = items[arc]
            if isinstance(val, (bytes, bytearray)):
                b = bytes(val)
                zf.writestr(arc, b)
                h = sha256_bytes(b)
            else:
                zf.write(val, arcname=arc)
                h = sha256_file(val)
            manifest_lines.append(f"{h}  {arc}")
        manifest_bytes = ("\n".join(manifest_lines) + "\n").encode("utf-8")
        zf.writestr("MANIFEST_SHA256.txt", manifest_bytes)
    os.replace(tmp_zip, out_zip)
    sz = os.path.getsize(out_zip)
    zh = sha256_file(out_zip)
    print(f"  [BUILT] {os.path.basename(out_zip):48s} {sz/(1024*1024):7.2f} MB  files={len(items)+1:3d}  SHA256={zh}")
    return sz, zh


def main():
    ap = argparse.ArgumentParser(description="Build 3 OSFM v0.7.5.7 / base-0.5.7 / era-0.2.5.7 All-in-One ZIPs.")
    ap.add_argument("--repo", default=os.path.abspath(os.path.join(os.path.dirname(__file__), "..")))
    ap.add_argument("--downloads", default=os.path.expanduser("~/Downloads/FM2006sg"))
    ap.add_argument("--music", default=os.path.expanduser("~/Music/Football Manager 2006/FM2006sg"))
    ap.add_argument("--ref-zip", required=True, help="Path to previous OSFM_v0.7.5.6_Full_AllInOne_CC0.zip (for patcher & clean skin baseline)")
    ap.add_argument("--out-dir", required=True, help="Output directory (outside git, e.g. release_out/v0.7.5.7)")
    args = ap.parse_args()

    os.makedirs(args.out_dir, exist_ok=True)

    # Extract patcher + license from reference archive / repo
    with zipfile.ZipFile(args.ref_zip, "r") as rzf:
        patcher_bytes = rzf.read("create_fm2006_2024_exe.exe")
        license_bytes = rzf.read("LICENSE.md")
    assert len(patcher_bytes) > 10000

    # Read branch-accurate INI files straight from git commits!
    ini_main_full = git_read_file(args.repo, "main", "fm2006_speedup.ini").decode("utf-8")
    ini_main_full = set_ini_key(ini_main_full, "Match3D", "pixel25d", "1")
    ini_main_base = set_ini_key(ini_main_full, "Match3D", "pixel25d", "0")

    ini_era = git_read_file(args.repo, "exp/multi-era", "fm2006_speedup.ini").decode("utf-8")
    ini_era = set_ini_key(ini_era, "Match3D", "pixel25d", "1")
    ini_era = set_ini_key(ini_era, "MultiEra", "DynamicFormatEvolution", "1")
    ini_era = set_ini_key(ini_era, "MultiEra", "dynamic_era_graphics", "1")

    dl_dll = os.path.join(args.downloads, "fm2006_speedup.dll")
    mu_dll = os.path.join(args.music, "fm2006_speedup.dll")
    assert os.path.isfile(dl_dll) and os.path.isfile(mu_dll)

    sums = []

    print("=== Building 3 OSFM All-in-One Release Archives ===")

    # 1. FULL (v0.7.5.7) from main + Downloads
    full_items = collect_common_ui_entries(args.downloads, args.ref_zip, include_events=True)
    full_items.update(collect_pixel25d_entries(args.downloads))
    for arc, fp in collect_db_entries(os.path.join(args.downloads, "data", "db"), "data/db"):
        full_items[arc] = fp
    full_items["fm2006_speedup.dll"] = dl_dll
    full_items["fm2006_speedup.ini"] = ini_main_full.encode("utf-8")
    full_items["create_fm2006_2024_exe.exe"] = patcher_bytes
    full_items["LICENSE.md"] = license_bytes
    full_items["README_INSTALL.txt"] = README_FULL.encode("utf-8")
    full_name = "OSFM_v0.7.5.7_Full_AllInOne_CC0.zip"
    _, full_sha = build_zip(os.path.join(args.out_dir, full_name), full_items)
    sums.append((full_sha, full_name))

    # 2. BASE (base-0.5.7) from main + Downloads (NO pixel25d viewer, pixel25d=0)
    base_items = collect_common_ui_entries(args.downloads, args.ref_zip, include_events=False)
    for arc, fp in collect_db_entries(os.path.join(args.downloads, "data", "db"), "data/db"):
        base_items[arc] = fp
    base_items["fm2006_speedup.dll"] = dl_dll
    base_items["fm2006_speedup.ini"] = ini_main_base.encode("utf-8")
    base_items["create_fm2006_2024_exe.exe"] = patcher_bytes
    base_items["LICENSE.md"] = license_bytes
    base_items["README_INSTALL.txt"] = README_BASE.encode("utf-8")
    base_name = "OSFM_base-0.5.7_Base_AllInOne_CC0.zip"
    _, base_sha = build_zip(os.path.join(args.out_dir, base_name), base_items)
    sums.append((base_sha, base_name))

    # 3. MULTI-ERA BETA (era-0.2.5.7) from exp/multi-era + Music (ALL 6 DBs + 6 pixel25d .bin + 6 era .bin + Dynamic Era Graphics)
    era_items = collect_common_ui_entries(args.music, args.ref_zip, include_events=True)
    era_items.update(collect_pixel25d_entries(args.music))
    era_items.update(collect_era_overrides_entries(args.music))
    for arc, fp in collect_db_entries(os.path.join(args.music, "data", "db"), "data/db"):
        era_items[arc] = fp
    for prof in ("1999_00", "2005_06", "2008_09", "2013_14", "2026_27"):
        prof_dir = os.path.join(args.music, "data", "db_profiles", prof)
        for arc, fp in collect_db_entries(prof_dir, f"data/db_profiles/{prof}"):
            era_items[arc] = fp
    era_items["fm2006_speedup.dll"] = mu_dll
    era_items["fm2006_speedup.ini"] = ini_era.encode("utf-8")
    era_items["create_fm2006_2024_exe.exe"] = patcher_bytes
    era_items["LICENSE.md"] = license_bytes
    era_items["README_INSTALL.txt"] = README_MULTIEARA.encode("utf-8")
    era_name = "OSFM_MultiEra_era-0.2.5.7_AllInOne_CC0.zip"
    _, era_sha = build_zip(os.path.join(args.out_dir, era_name), era_items)
    sums.append((era_sha, era_name))

    # Write SHA256SUMS.txt
    sums_path = os.path.join(args.out_dir, "SHA256SUMS.txt")
    with open(sums_path, "w", encoding="utf-8", newline="\n") as f:
        for h, nm in sums:
            f.write(f"{h}  {nm}\n")
    print(f"  [SUMS ] Wrote {sums_path}")


if __name__ == "__main__":
    main()
