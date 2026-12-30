#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
build_era_facepack.py -- Clean-Room CC0 Retro Facepack Merger, Safe Mover & Chunker
===================================================================================
CC0 1.0 Universal (Public Domain).

Merges multiple prioritized facepack directories (highest priority first) into
clean FM 2006 chunked subfolders of AT MOST `--max-per-folder` (default 1,000)
PNG files per folder (`part_001/`, `part_002/`, ...), each with its own valid
UTF-8 `config.xml` matching FM 2006's native schema:

    <?xml version="1.0" encoding="UTF-8"?>
    <record>
    \t<boolean id="preload" value="false"/>
    \t<boolean id="cache" value="false"/>
    \t<boolean id="amap" value="false"/>
    \t<list id="maps">
    \t\t<record from="<uid>" to="graphics/pictures/person/<uid>/portrait"/>
    \t</list>
    </record>

Key Safety Features:
  * Strict priority order: first source folder wins over later folders.
  * Valid PNG signature check (8-byte PNG header + IHDR chunk + non-zero size).
  * Cross-checks every numeric UID against the target era's `people_db.dat`
    and `historical_master.sqlite` (read-only).
  * SAFE MOVE (CUT) mode (`--move`): moves each winning PNG into `part_XXX/`,
    verifies destination exists + byte size + PNG header + `config.xml` written
    BEFORE deleting overwritten older duplicates or junk/unmatched leftovers.
  * Optional shared link (`--share-dir`) creates an NTFS directory junction
    (e.g. `data/graphics_eras/2008_09/faces` -> `data/graphics_eras/2005_06/faces`)
    so multiple classic eras reuse the exact same retro pack with 0 extra GB.
  * Built-in full offline verification (`--verify-only` or automatically post-run).
"""

import argparse
import collections
from concurrent.futures import ThreadPoolExecutor
import os
import re
import shutil
import sqlite3
import struct
import subprocess
import sys
import time
import xml.etree.ElementTree as ET

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
if SCRIPT_DIR not in sys.path:
    sys.path.insert(0, SCRIPT_DIR)

import ingest_fm_db as ing

PNG_MAGIC = b"\x89PNG\r\n\x1a\n"
UID_RE = re.compile(r"^[0-9]+$")


def is_valid_png(path, known_size=None):
    """Verify file exists, is non-empty, and starts with valid PNG magic + IHDR."""
    try:
        sz = known_size if known_size is not None else os.path.getsize(path)
        if sz < 33:
            return False, sz
        with open(path, "rb") as f:
            hdr = f.read(24)
        if len(hdr) < 24 or hdr[:8] != PNG_MAGIC or hdr[12:16] != b"IHDR":
            return False, sz
        w, h = struct.unpack_from(">II", hdr, 16)
        if w == 0 or h == 0 or w > 8192 or h > 8192:
            return False, sz
        return True, sz
    except OSError:
        return False, 0


def fast_scandir_recursive(root_dir):
    """Fast recursive os.scandir yielding (full_path, filename, size_bytes) sorted deterministically."""
    stack = [root_dir]
    out = []
    while stack:
        cur = stack.pop()
        sub_dirs = []
        cur_files = []
        with os.scandir(cur) as it:
            for e in it:
                if e.is_dir(follow_symlinks=False):
                    sub_dirs.append(e.path)
                elif e.is_file(follow_symlinks=False):
                    try:
                        sz = e.stat(follow_symlinks=False).st_size
                    except OSError:
                        sz = 0
                    cur_files.append((e.path, e.name, sz))
        sub_dirs.sort(reverse=True)
        stack.extend(sub_dirs)
        cur_files.sort(key=lambda x: x[1])
        out.extend(cur_files)
    return out


def load_fm06_people_uids(people_db_path):
    """Read-only fast scan of FM 2006 people_db.dat returning set of all person UIDs."""
    uids = set()
    if not people_db_path or not os.path.isfile(people_db_path):
        return uids
    raw = open(people_db_path, "rb").read()
    r = ing.Reader(raw, 9)
    c_p = r.i32()
    r.i32(); r.i32(); r.i32()
    for _ in range(c_p):
        r.i32()
        pt = r.u8()
        if pt == 1:
            r.raw(22)
            ing._parse_person_base(r)
            r.i16(); r.i32()
            u = r.i32()
        elif pt == 2:
            ing._skip_player_part(r)
            ing._parse_person_base(r)
            r.i16(); r.i32()
            u = r.i32()
        elif pt == 3:
            ing._skip_player_part(r)
            r.raw(22)
            ing._parse_person_base(r)
            r.i16(); r.i32()
            u = r.i32()
            r.raw(2)
        elif pt == 4:
            r.raw(24)
            no = r.i8()
            if no > 0:
                r.raw(no * 23)
            ing._parse_person_base(r)
            r.i16(); r.i32()
            u = r.i32()
        elif pt == 5:
            r.string(); r.string(); r.u8(); r.i16(); r.i32()
            u = r.i32()
        else:
            raise ValueError(f"Unknown ptype {pt}")
        if u > 0:
            uids.add(u)
    return uids


def load_sqlite_uids(sqlite_path):
    """Read-only load of all unique UIDs (plus normalized SI UIDs) & names from historical_master.sqlite."""
    uids = set()
    names = {}
    if not sqlite_path or not os.path.isfile(sqlite_path):
        return uids, names
    con = sqlite3.connect(f"file:{sqlite_path}?mode=ro", uri=True)
    for u, nm in con.execute("SELECT uid, full_name FROM persons"):
        if u is None or u <= 0:
            continue
        uids.add(u)
        if nm:
            names.setdefault(u, nm)
        if 1_800_000_000 <= u < 1_900_000_000:
            si_u = u - 1_800_000_000
            uids.add(si_u)
            if nm:
                names.setdefault(si_u, nm)
    con.close()
    return uids, names


def write_part_config_xml(part_dir, uids_sorted):
    """Write strictly valid UTF-8 FM 2006 config.xml matching 1-to-1 with part_dir PNGs."""
    lines = [
        '<?xml version="1.0" encoding="UTF-8"?>',
        "<record>",
        '\t<boolean id="preload" value="false"/>',
        '\t<boolean id="cache" value="false"/>',
        '\t<boolean id="amap" value="false"/>',
        '\t<list id="maps">',
    ]
    for u in uids_sorted:
        lines.append(f'\t\t<record from="{u}" to="graphics/pictures/person/{u}/portrait"/>')
    lines.append("\t</list>")
    lines.append("</record>")
    lines.append("")
    cfg_path = os.path.join(part_dir, "config.xml")
    with open(cfg_path, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))
    return cfg_path


def verify_output_pack(out_dir, max_per_folder=1000, spot_uids=None, names_map=None):
    """Comprehensive offline verifier: <= max_per_folder, valid XML, 1-to-1 match, 0 dupes, spot checks."""
    print("\n" + "=" * 78)
    print(f"VERIFYING CHUNKED RETRO FACEPACK: {out_dir}")
    print("=" * 78)
    errors = []
    if not os.path.isdir(out_dir):
        return [f"Output directory does not exist: {out_dir}"], {}

    parts = sorted(
        d for d in os.listdir(out_dir)
        if os.path.isdir(os.path.join(out_dir, d)) and d.startswith("part_")
    )
    if not parts:
        return [f"No part_XXX folders found in {out_dir}"], {}

    global_uids = set()
    dup_uids = 0
    total_pngs = 0
    total_bytes = 0
    max_cnt = 0
    min_cnt = 10**9
    xml_errors = 0
    mismatch_errors = 0
    bad_png_hdrs = 0

    for pdir_name in parts:
        pdir = os.path.join(out_dir, pdir_name)
        disk_entries = []
        with os.scandir(pdir) as it:
            for e in it:
                if e.is_file(follow_symlinks=False) and e.name.lower().endswith(".png"):
                    disk_entries.append((e.path, e.name, e.stat(follow_symlinks=False).st_size))
        disk_entries.sort(key=lambda x: x[1])
        cnt = len(disk_entries)
        total_pngs += cnt
        if cnt > max_cnt:
            max_cnt = cnt
        if cnt < min_cnt:
            min_cnt = cnt
        if cnt > max_per_folder:
            errors.append(f"{pdir_name}: {cnt} PNGs exceeds limit {max_per_folder}")
        if cnt == 0:
            errors.append(f"{pdir_name}: 0 PNGs (empty part folder)")

        disk_uids = set()
        valid_to_check = []
        for fp, fn, sz in disk_entries:
            stem = fn[:-4]
            if not UID_RE.match(stem):
                errors.append(f"{pdir_name}/{fn}: non-numeric filename")
                continue
            uid = int(stem)
            if uid in global_uids:
                dup_uids += 1
                errors.append(f"Duplicate UID {uid} across part folders ({pdir_name})")
            global_uids.add(uid)
            disk_uids.add(uid)
            valid_to_check.append((fp, fn, sz))
        with ThreadPoolExecutor(max_workers=16) as pool:
            for (fp, fn, _sz), (ok_png, sz_v) in zip(
                valid_to_check, pool.map(lambda t: is_valid_png(t[0], t[2]), valid_to_check)
            ):
                total_bytes += sz_v
                if not ok_png:
                    bad_png_hdrs += 1
                    errors.append(f"{pdir_name}/{fn}: invalid PNG header or size={sz_v}")

        cfg_path = os.path.join(pdir, "config.xml")
        if not os.path.isfile(cfg_path):
            xml_errors += 1
            errors.append(f"{pdir_name}: missing config.xml")
            continue
        try:
            tree = ET.parse(cfg_path)
            root = tree.getroot()
            maps = root.find("list[@id='maps']")
            if maps is None:
                xml_errors += 1
                errors.append(f"{pdir_name}/config.xml: missing <list id='maps'>")
                continue
            xml_uids = set()
            for rec in maps.findall("record"):
                fr = rec.attrib.get("from", "")
                to = rec.attrib.get("to", "")
                if not UID_RE.match(fr):
                    xml_errors += 1
                    errors.append(f"{pdir_name}/config.xml: non-numeric from={fr!r}")
                    continue
                u = int(fr)
                exp_to = f"graphics/pictures/person/{u}/portrait"
                if to != exp_to:
                    xml_errors += 1
                    errors.append(f"{pdir_name}/config.xml: bad to={to!r} != {exp_to!r}")
                if u in xml_uids:
                    xml_errors += 1
                    errors.append(f"{pdir_name}/config.xml: duplicate entry {u}")
                xml_uids.add(u)
            if xml_uids != disk_uids:
                mismatch_errors += 1
                only_disk = len(disk_uids - xml_uids)
                only_xml = len(xml_uids - disk_uids)
                errors.append(f"{pdir_name}: 1-to-1 mismatch (only_disk={only_disk}, only_xml={only_xml})")
        except ET.ParseError as e:
            xml_errors += 1
            errors.append(f"{pdir_name}/config.xml: XML parse error: {e}")

    print(f"  Part folders       : {len(parts)} ({parts[0]} .. {parts[-1]})")
    print(f"  PNGs per folder    : min={min_cnt}, max={max_cnt} (limit <= {max_per_folder})")
    print(f"  Total PNGs         : {total_pngs:,} ({total_bytes / (1024**3):.2f} GiB / {total_bytes / (1024**2):.1f} MiB)")
    print(f"  Duplicate UIDs     : {dup_uids}")
    print(f"  Invalid PNG headers: {bad_png_hdrs}")
    print(f"  XML parse/schema   : {xml_errors} errors | 1-to-1 mismatches: {mismatch_errors}")

    spot_hits = 0
    if spot_uids:
        print("  Spot-check iconic UIDs:")
        for u, lbl in spot_uids:
            present = u in global_uids
            if present:
                spot_hits += 1
            nm = (names_map or {}).get(u, lbl)
            print(f"    UID {u:<10d} ({lbl:<18s} / {nm:<22s}): {'FOUND' if present else 'MISSING'}")

    stats = {
        "parts": len(parts),
        "total_pngs": total_pngs,
        "max_per_folder": max_cnt,
        "min_per_folder": min_cnt,
        "total_bytes": total_bytes,
        "dup_uids": dup_uids,
        "bad_png_hdrs": bad_png_hdrs,
        "xml_errors": xml_errors,
        "mismatch_errors": mismatch_errors,
        "spot_hits": spot_hits,
    }
    if errors:
        print(f"  [FAILED] {len(errors)} error(s):")
        for e in errors[:20]:
            print(f"    - {e}")
    else:
        print("  [PASS] 0 errors across ALL part_XXX folders, config.xml files, PNG headers & UIDs!")
    return errors, stats


def create_shared_junction(link_dir, target_dir):
    """Create NTFS directory junction `link_dir` -> `target_dir` without duplicating bytes."""
    link_dir = os.path.abspath(link_dir)
    target_dir = os.path.abspath(target_dir)
    parent = os.path.dirname(link_dir)
    os.makedirs(parent, exist_ok=True)
    if os.path.lexists(link_dir):
        if os.path.islink(link_dir) or (os.path.isdir(link_dir) and len(os.listdir(link_dir)) == 0):
            try:
                os.rmdir(link_dir)
            except OSError:
                pass
        else:
            return False, f"Non-empty path already exists at {link_dir}"
    res = subprocess.run(
        ["cmd", "/c", "mklink", "/J", link_dir, target_dir],
        capture_output=True, text=True
    )
    if res.returncode != 0:
        return False, (res.stderr or res.stdout).strip()
    return True, f"{link_dir} -> {target_dir}"


def remove_empty_dirs_bottom_up(root_dir):
    """Remove empty subdirectories bottom-up (and root_dir itself if empty). Returns count removed."""
    removed = 0
    if not os.path.isdir(root_dir):
        return 0
    for cur, dirs, files in os.walk(root_dir, topdown=False):
        try:
            if not os.listdir(cur):
                os.rmdir(cur)
                removed += 1
        except OSError:
            pass
    return removed


def fmt_mb(n_bytes):
    return f"{n_bytes / (1024**2):,.1f} MiB ({n_bytes / (1024**3):.2f} GiB)"


def main():
    ap = argparse.ArgumentParser(description="Clean-room CC0 Retro Facepack Merger, Safe Mover & Chunker")
    ap.add_argument("--src", action="append", default=[],
                    help="Source directory (pass multiple times in HIGHEST -> LOWEST priority order)")
    ap.add_argument("--out-dir", required=True,
                    help="Destination root directory (e.g. data/graphics_eras/2005_06/faces)")
    ap.add_argument("--share-dir", action="append", default=[],
                    help="Optional NTFS junction path sharing --out-dir (e.g. data/graphics_eras/2008_09/faces)")
    ap.add_argument("--db-people", default="",
                    help="Read-only primary era people_db.dat for UID cross-check (e.g. 2005_06/people_db.dat)")
    ap.add_argument("--db-people-extra", action="append", default=[],
                    help="Optional extra read-only people_db.dat paths (e.g. 2008_09/people_db.dat)")
    ap.add_argument("--sqlite", default="",
                    help="Read-only historical_master.sqlite for multi-era UID cross-check")
    ap.add_argument("--max-per-folder", type=int, default=1000,
                    help="Maximum PNG files per part_XXX folder (default: 1000)")
    ap.add_argument("--unmatched-policy", choices=["keep", "drop"], default="drop",
                    help="How to handle valid PNGs whose UID matches neither target DB nor SQLite (default: drop)")
    ap.add_argument("--move", action="store_true",
                    help="SAFE MOVE (CUT) winning PNGs into --out-dir and clean up overwritten/leftover source files")
    ap.add_argument("--dry-run", action="store_true",
                    help="Audit only (STRICTLY READ-ONLY: zero moves, zero deletes, zero writes)")
    ap.add_argument("--verify-only", action="store_true",
                    help="Only run offline verification on existing --out-dir")
    args = ap.parse_args()

    out_dir = os.path.abspath(os.path.expanduser(args.out_dir))
    sqlite_uids, sqlite_names = load_sqlite_uids(args.sqlite)

    # 10 iconic 2005/06 & 2008/09 spot-check UIDs (exact verified SI UIDs)
    spot_uids = [
        (830573,  "Mirko Vucinic"),
        (821112,  "Fernando Torres"),
        (7458500, "Lionel Messi"),
        (735216,  "Cristiano Ronaldo"),
        (3301294, "Ronaldinho"),
        (9888,    "Thierry Henry"),
        (310625,  "Kaka"),
        (5108390, "Wayne Rooney"),
        (108658,  "Steven Gerrard"),
        (653054,  "Luka Modric"),
    ]

    if args.verify_only:
        errs, _ = verify_output_pack(out_dir, args.max_per_folder, spot_uids, sqlite_names)
        sys.exit(1 if errs else 0)

    if not args.src:
        ap.error("At least one --src directory is required unless --verify-only is specified.")

    t0 = time.time()
    print("=" * 78)
    print(f"RETRO FACEPACK MERGER ({'DRY-RUN AUDIT' if args.dry_run else ('SAFE MOVE/CUT' if args.move else 'COPY')})")
    print("=" * 78)

    # [1] Load read-only UID sets
    db_uids = load_fm06_people_uids(args.db_people)
    extra_db_uids = set()
    for ep in args.db_people_extra:
        extra_db_uids.update(load_fm06_people_uids(ep))
    print(f"[1/4] Reference UIDs loaded (READ-ONLY): target_db={len(db_uids):,} | extra_db={len(extra_db_uids):,} | sqlite={len(sqlite_uids):,}")

    # [2] Scan all source folders in STRICT HIGHEST -> LOWEST priority order
    print(f"[2/4] Scanning {len(args.src)} prioritized source folder(s)...")
    winners = {}          # uid -> (src_path, src_idx, size_bytes)
    overwritten_dups = [] # (src_path, src_idx, uid, size_bytes)
    skipped_invalid = []  # (src_path, src_idx, reason, size_bytes)
    per_src_stats = []

    for s_idx, s_raw in enumerate(args.src):
        s_dir = os.path.abspath(os.path.expanduser(s_raw))
        if not os.path.isdir(s_dir):
            raise FileNotFoundError(f"Source directory not found: {s_dir}")
        all_entries = fast_scandir_recursive(s_dir)
        scanned_files = len(all_entries)
        scanned_pngs = 0
        won_cnt = 0
        dup_cnt = 0
        bad_cnt = 0
        bytes_total = 0

        # Pre-filter candidate PNGs; ONLY validate PNG headers for UIDs not already won by higher priority!
        # (Overwritten older duplicates still get accounted accurately without wasted header reads.)
        candidates = []
        for fp, fn, sz_raw in all_entries:
            bytes_total += sz_raw
            if not fn.lower().endswith(".png"):
                bad_cnt += 1
                skipped_invalid.append((fp, s_idx, "non_png", sz_raw))
                continue
            scanned_pngs += 1
            stem = fn[:-4]
            if not UID_RE.match(stem):
                bad_cnt += 1
                skipped_invalid.append((fp, s_idx, "non_numeric_png", sz_raw))
                continue
            uid = int(stem)
            if uid <= 0 or uid > 2_147_483_647:
                bad_cnt += 1
                skipped_invalid.append((fp, s_idx, "uid_out_of_range", sz_raw))
                continue
            if uid in winners:
                dup_cnt += 1
                overwritten_dups.append((fp, s_idx, uid, sz_raw))
            else:
                candidates.append((fp, uid, sz_raw))

        # Parallel PNG header verification across 16 worker threads
        if candidates:
            with ThreadPoolExecutor(max_workers=16) as pool:
                results = list(pool.map(lambda c: is_valid_png(c[0], c[2]), candidates))
            for (fp, uid, _sz), (ok_png, sz_png) in zip(candidates, results):
                if not ok_png:
                    bad_cnt += 1
                    skipped_invalid.append((fp, s_idx, "corrupt_or_empty_png", sz_png))
                    continue
                if uid in winners:
                    dup_cnt += 1
                    overwritten_dups.append((fp, s_idx, uid, sz_png))
                else:
                    won_cnt += 1
                    winners[uid] = (fp, s_idx, sz_png)

        per_src_stats.append({
            "idx": s_idx,
            "name": os.path.basename(s_dir),
            "path": s_dir,
            "scanned_files": scanned_files,
            "scanned_pngs": scanned_pngs,
            "won": won_cnt,
            "overwritten_dups": dup_cnt,
            "skipped_invalid": bad_cnt,
            "bytes_total": bytes_total,
        })
        print(f"  P{s_idx+1} [{os.path.basename(s_dir)}]: files={scanned_files:,} pngs={scanned_pngs:,} | won={won_cnt:,} | overwritten_dups={dup_cnt:,} | skipped/invalid={bad_cnt:,} | {fmt_mb(bytes_total)}")

    # [3] Cross-check unique winning UIDs against 2005/06 DB, extra DBs, and historical_master.sqlite
    in_db = set()
    in_extra = set()
    in_sqlite = set()
    matched_uids = {}
    unmatched_uids = {}

    for uid, info in winners.items():
        m_db = uid in db_uids
        m_ex = uid in extra_db_uids
        m_sq = uid in sqlite_uids
        if m_db: in_db.add(uid)
        if m_ex: in_extra.add(uid)
        if m_sq: in_sqlite.add(uid)
        if m_db or m_ex or m_sq:
            matched_uids[uid] = info
        else:
            unmatched_uids[uid] = info

    selected = dict(winners) if args.unmatched_policy == "keep" else dict(matched_uids)
    dropped_unmatched = {} if args.unmatched_policy == "keep" else dict(unmatched_uids)

    sel_bytes = sum(v[2] for v in selected.values())
    dup_bytes = sum(x[3] for x in overwritten_dups)
    bad_bytes = sum(x[3] for x in skipped_invalid)
    unm_bytes = sum(v[2] for v in dropped_unmatched.values())

    print("\n[3/4] UID ALIGNMENT SUMMARY:")
    print(f"  Total unique valid PNG UIDs   : {len(winners):,}")
    print(f"  Matched in target DB (2005/06): {len(in_db):,}")
    if extra_db_uids:
        print(f"  Matched in extra DB (2008/09) : {len(in_extra):,}")
    print(f"  Matched in historical_master  : {len(in_sqlite):,}")
    print(f"  Matched in DB OR SQLite       : {len(matched_uids):,}")
    print(f"  Unmatched (not in DB/SQLite)  : {len(unmatched_uids):,} ({fmt_mb(sum(v[2] for v in unmatched_uids.values()))})")
    print(f"  Unmatched policy              : {args.unmatched_policy} -> selected={len(selected):,} ({fmt_mb(sel_bytes)})")
    print(f"  Overwritten duplicates        : {len(overwritten_dups):,} ({fmt_mb(dup_bytes)})")
    print(f"  Skipped/invalid/non-PNG       : {len(skipped_invalid):,} ({fmt_mb(bad_bytes)})")
    # Breakdown of skipped reasons
    rcnt = collections.Counter(x[2] for x in skipped_invalid)
    if rcnt:
        print(f"  Skipped breakdown             : {dict(rcnt)}")

    # Check iconic UIDs (plus check 82112 vs 821112 explicitly!)
    print("  Iconic UID audit (in selected set):")
    for u, lbl in spot_uids:
        present = u in selected
        src_lbl = f"P{selected[u][1]+1}" if present else "MISSING"
        print(f"    UID {u:<10d} ({lbl:<18s}): {src_lbl} | in_2005_db={u in db_uids} | in_sqlite={u in sqlite_uids}")
    if 82112 in winners:
        print(f"    Note: UID 82112 also exists in pack (name={sqlite_names.get(82112, '?')!r}); Fernando Torres is UID 821112.")

    n_parts_est = (len(selected) + args.max_per_folder - 1) // args.max_per_folder
    print(f"  Planned output layout         : {n_parts_est} part_XXX folders (<= {args.max_per_folder} PNGs each)")

    if args.dry_run:
        print(f"\n[DRY-RUN COMPLETE in {time.time() - t0:.1f}s] Zero files moved, modified, or deleted.")
        return

    # [4] Execute SAFE MOVE (CUT) or COPY into chunked part_XXX/ folders
    print(f"\n[4/4] Writing {len(selected):,} PNGs into {n_parts_est} chunked folders under {out_dir}...")
    os.makedirs(out_dir, exist_ok=True)
    # Refuse to merge into a dirty non-empty out_dir that already has part_* folders
    existing_parts = [d for d in os.listdir(out_dir) if d.startswith("part_")]
    if existing_parts:
        raise RuntimeError(f"Destination {out_dir} already contains {len(existing_parts)} part_* folders; clean first.")

    sorted_uids = sorted(selected.keys())
    moved_bytes = 0
    verified_count = 0
    part_num = 0

    with ThreadPoolExecutor(max_workers=16) as pool:
        for chunk_start in range(0, len(sorted_uids), args.max_per_folder):
            part_num += 1
            chunk = sorted_uids[chunk_start:chunk_start + args.max_per_folder]
            part_name = f"part_{part_num:03d}"
            part_dir = os.path.join(out_dir, part_name)
            os.makedirs(part_dir, exist_ok=True)

            def _move_and_verify(uid):
                src_fp, _sidx, exp_sz = selected[uid]
                dst_fp = os.path.join(part_dir, f"{uid}.png")
                if args.move:
                    try:
                        os.replace(src_fp, dst_fp)
                    except OSError:
                        shutil.move(src_fp, dst_fp)
                else:
                    shutil.copy2(src_fp, dst_fp)
                ok_dst, dst_sz = is_valid_png(dst_fp)
                if (not ok_dst) or (dst_sz != exp_sz):
                    raise IOError(f"Post-move verification failed for UID {uid}: ok={ok_dst} sz={dst_sz} != {exp_sz}")
                return dst_sz

            for dst_sz in pool.map(_move_and_verify, chunk):
                moved_bytes += dst_sz
                verified_count += 1

            cfg_path = write_part_config_xml(part_dir, chunk)
            ET.parse(cfg_path)  # Immediate XML integrity check per folder
            if part_num % 10 == 0 or part_num == n_parts_est:
                print(f"    ... {part_name} ({verified_count:,}/{len(sorted_uids):,} PNGs verified)")

    print(f"  Moved/written & verified: {verified_count:,} PNGs across {part_num} folders ({fmt_mb(moved_bytes)})")

    # SAFE CLEANUP (ONLY AFTER 100% of winning destination PNGs + config.xml are verified!)
    freed_dups = 0
    freed_unm = 0
    freed_bad = 0
    removed_dirs = 0
    if args.move:
        # 1. Remove overwritten older duplicates (winning UID verified in part_XXX OR dropped as unmatched)
        for fp, _sidx, uid, sz in overwritten_dups:
            if (uid in selected or uid in dropped_unmatched) and os.path.isfile(fp):
                os.remove(fp)
                freed_dups += sz
        # 2. Remove dropped unmatched files (if unmatched_policy == 'drop')
        for uid, (fp, _sidx, sz) in dropped_unmatched.items():
            if os.path.isfile(fp):
                os.remove(fp)
                freed_unm += sz
        # 3. Remove skipped/invalid/junk leftovers (config.xml / Thumbs.db / icon.png / corrupt PNGs)
        for fp, _sidx, _reason, sz in skipped_invalid:
            if os.path.isfile(fp):
                os.remove(fp)
                freed_bad += sz
        # 4. Clean up empty source folders bottom-up
        for st in per_src_stats:
            removed_dirs += remove_empty_dirs_bottom_up(st["path"])
        print(f"  Source cleanup freed    : dups={fmt_mb(freed_dups)} | unmatched={fmt_mb(freed_unm)} | junk/invalid={fmt_mb(freed_bad)} | empty_dirs_removed={removed_dirs}")

    # Optional shared NTFS junctions (e.g. 2008_09/faces -> 2005_06/faces, 0 duplicate bytes!)
    for sh_raw in args.share_dir:
        sh_path = os.path.abspath(os.path.expanduser(sh_raw))
        ok_j, msg_j = create_shared_junction(sh_path, out_dir)
        print(f"  Shared junction         : {'OK' if ok_j else 'FAIL'} ({msg_j})")
        if not ok_j:
            raise RuntimeError(f"Failed to create shared junction {sh_path}: {msg_j}")

    # Full post-run offline verification
    errs, vstats = verify_output_pack(out_dir, args.max_per_folder, spot_uids, sqlite_names)
    print(f"\nElapsed: {time.time() - t0:.1f}s")
    if errs:
        sys.exit(1)


if __name__ == "__main__":
    main()
