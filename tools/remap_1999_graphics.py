#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
remap_1999_graphics.py -- Clean-Room CC0 1999/00 OldSchool Graphics Overlay Remapper
====================================================================================
Builds `data/graphics_eras/1999_00/` (`faces/`, `kits/`, `logos/`, `overlay_map.tsv`)
cleanly from strictly READ-ONLY `~/Documents/fm/1999/` (or `--src-dir`), with zero
extra GB on same-volume NTFS via hard links (`os.link`, falling back to `shutil.copy2`
on cross-volume copies):
  1. `faces/` (Strict Zero-Collision Priority):
     - Priority 1: Exact `fm20_uid` from `1999-00 Season.fmf` -> `~/Documents/fm/1999/faces/`
       (honoring `faces/config.xml` explicit `from -> to_uid` records + `<id>.png`).
     - Priority 2: Verified `2005_06` veterans (`source == "vet2005"`) -> `2005_06/faces/`.
     - Priority 3: Fallback from `2005_06/faces/` (then modern `data/graphics/pictures/faces/`)
       STRICTLY on exact `(normalized_name, exact_dob_y)` + DOB-day agreement verified against
       `historical_master.sqlite`. NEVER falls back by unvalidated bare numeric UID!
     - Wires `regens_1999_00.json` historical regens (`2005_06/faces/` -> modern fallback).
     - Emits <= 1,000-file chunks (`part_001/`, `part_002/`, ...) with valid UTF-8 `config.xml`.
  2. `kits/` & `logos/` + `overlay_map.tsv` (Strict Highest Priority over base `data/graphics/`):
     - Auto-flattens nested source directories (`logos/logos/` -> `logos/`, `kits/kits/` -> `kits/`).
     - Links/copies 1999/00 club/comp/nation logos, icons, flags & 2D kits with
       `FM20_TO_FM06_CLUB_REMAP` applied.
     - Writes flat O(1) runtime index `overlay_map.tsv` (`canonical_key<TAB>rel_no_ext`)
       consumed by `era_profile_mod.h` (`ERA_GFX_OVERLAY_INDEX`) BEFORE modern `data/graphics/`.
     - Strictly ZERO double `1999_00/1999_00/` prefixes in any `config.xml` or `overlay_map.tsv`.
"""

import argparse
import collections
import json
import os
import re
import shutil
import sqlite3
import sys
import time

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
if SCRIPT_DIR not in sys.path:
    sys.path.insert(0, SCRIPT_DIR)

import fm_source_paths as fmsp
from build_db_1999_00 import FM20_TO_FM06_CLUB_REMAP, norm_name

PNG_MAGIC = b"\x89PNG\r\n\x1a\n"
TO_ENTITY_RE = re.compile(r"(?:graphics/)?pictures/(club|comp|nation|continent|team|person)/(\d+)/(.+)$", re.IGNORECASE)
CFG_REC_RE = re.compile(r'<record\s+from="([^"]+)"\s+to="([^"]+)"\s*/?>', re.IGNORECASE)


def is_valid_png(path):
    try:
        if os.path.getsize(path) < 33:
            return False
        with open(path, "rb") as f:
            hdr = f.read(16)
        return len(hdr) == 16 and hdr[:8] == PNG_MAGIC and hdr[12:16] == b"IHDR"
    except OSError:
        return False


def link_or_copy(src, dst):
    if os.path.exists(dst):
        os.remove(dst)
    try:
        os.link(src, dst)
        return "hardlink"
    except OSError:
        shutil.copy2(src, dst)
        return "copy"


def write_fm06_config_xml(folder, records):
    """Write FM 2006 valid UTF-8 config.xml with relative `from` and clean `to` paths."""
    lines = [
        '<?xml version="1.0" encoding="UTF-8"?>',
        "<record>",
        '\t<boolean id="preload" value="false"/>',
        '\t<boolean id="cache" value="false"/>',
        '\t<boolean id="amap" value="false"/>',
        '\t<list id="maps">',
    ]
    for frm, to in records:
        assert "1999_00/1999_00" not in to and "1999_00\\1999_00" not in to, f"Double prefix: {to}"
        lines.append(f'\t\t<record from="{frm}" to="{to}"/>')
    lines.append("\t</list>")
    lines.append("</record>")
    with open(os.path.join(folder, "config.xml"), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")


def index_numeric_png_tree(root_dir):
    """Index numeric <uid>.png files across a graphics folder tree."""
    idx = {}
    if not root_dir or not os.path.isdir(root_dir):
        return idx
    for root, _, files in os.walk(root_dir):
        for fn in files:
            if fn.lower().endswith(".png"):
                stem = fn[:-4]
                if stem.isdigit():
                    idx.setdefault(int(stem), os.path.join(root, fn))
    return idx


def index_1999_source_faces(src_faces_dir):
    """Index ~/Documents/fm/1999/faces/ honoring config.xml overrides first, then <id>.png."""
    by_stem = {}
    if not src_faces_dir or not os.path.isdir(src_faces_dir):
        return {}
    with os.scandir(src_faces_dir) as it:
        for e in it:
            if e.is_file() and e.name.lower().endswith(".png"):
                by_stem[e.name[:-4].lower()] = e.path

    uid_to_png = {}
    cfg_path = os.path.join(src_faces_dir, "config.xml")
    if os.path.isfile(cfg_path):
        txt = open(cfg_path, "r", encoding="utf-8", errors="replace").read()
        for m in CFG_REC_RE.finditer(txt):
            frm, to = m.group(1).strip(), m.group(2).strip().replace("\\", "/")
            tm = TO_ENTITY_RE.search(to)
            if tm and tm.group(1).lower() == "person" and tm.group(3).lower() == "portrait":
                to_uid = int(tm.group(2))
                png_p = by_stem.get(frm.lower())
                if png_p:
                    uid_to_png[to_uid] = png_p

    for stem, png_p in by_stem.items():
        if stem.isdigit():
            uid_to_png.setdefault(int(stem), png_p)
    return uid_to_png


def load_verified_fallback_tables(sqlite_path, retro_05, modern_faces):
    """Build strict (norm_name, exact_dob_y) -> [(si_uid, dob_d, png_path)] fallback indices."""
    fb_05 = collections.defaultdict(list)
    fb_mod = collections.defaultdict(list)
    if not sqlite_path or not os.path.isfile(sqlite_path):
        return fb_05, fb_mod
    conn = sqlite3.connect(f"file:{sqlite_path}?mode=ro", uri=True)
    for uid, full_nm, cn, dob_y, dob_d in conn.execute(
        "SELECT uid, full_name, common_name, dob_year, dob_doy FROM persons"
    ):
        p05 = retro_05.get(uid)
        pmod = modern_faces.get(uid) if modern_faces else None
        if not p05 and not pmod:
            continue
        keys = set()
        nk = norm_name(full_nm)
        if nk:
            keys.add((nk, dob_y))
        nkc = norm_name(cn) if cn else ""
        if nkc:
            keys.add((nkc, dob_y))
        for k in keys:
            if p05:
                fb_05[k].append((uid, dob_d, p05))
            if pmod:
                fb_mod[k].append((uid, dob_d, pmod))
    conn.close()
    return fb_05, fb_mod


def pick_verified_name_dob_face(cands, target_uid, target_dob_d):
    """Return PNG path ONLY on exact verified (name, exact_dob_y, compatible dob_d) match."""
    if not cands:
        return None
    # Prefer exact SI UID + exact DOB match if present among same (name, dob_y)
    for cu, cd, cp in cands:
        if cu == target_uid and (abs(cd - target_dob_d) <= 2 or target_dob_d == 150 or cd == 0):
            return cp
    # Otherwise require unambiguous DOB-day agreement (<= 2 days) or single exact candidate
    close = [cp for cu, cd, cp in cands if abs(cd - target_dob_d) <= 2]
    if len(close) == 1:
        return close[0]
    if target_dob_d == 150 and len(cands) == 1:
        return cands[0][2]
    return None


def remap_faces(src_faces_dir, faces_2005_dir, modern_faces_dir, sqlite_path,
                profile_dir, dst_faces_dir, max_per_folder=1000):
    uid_map_path = os.path.join(profile_dir, "uid_face_map_1999.json")
    uid_map = json.load(open(uid_map_path, "r", encoding="utf-8"))
    regens_path = os.path.join(profile_dir, "regens_1999_00.json")
    regens = json.load(open(regens_path, "r", encoding="utf-8")).get("regens", []) if os.path.isfile(regens_path) else []

    src_99_pngs = index_1999_source_faces(src_faces_dir)
    retro_05 = index_numeric_png_tree(faces_2005_dir)
    modern_faces = index_numeric_png_tree(modern_faces_dir) if modern_faces_dir else {}
    fb_05_nd, fb_mod_nd = load_verified_fallback_tables(sqlite_path, retro_05, modern_faces)

    chosen = {}
    chosen_src_tag = {}
    n_from_99_exact = 0
    n_from_vet05 = 0
    n_from_05_nd = 0
    n_from_mod_nd = 0
    n_unmapped_blank = 0
    n_regens_05 = 0
    n_regens_mod = 0

    for uid_str, info in uid_map.items():
        uid = int(uid_str)
        src_kind = info.get("source", "fmf1999")
        fm20_u = info.get("fm20_uid")
        dob_y = int(info.get("dob_y") or 0)
        dob_d = int(info.get("dob_d") or 150)
        nk = norm_name(info.get("name", ""))

        src_p = None
        tag = None
        # Priority 1: Exact 0-drift FM 2020 runtime UID -> ~/Documents/fm/1999/faces/
        if src_kind == "fmf1999" and fm20_u is not None and fm20_u in src_99_pngs:
            src_p = src_99_pngs[fm20_u]
            tag = f"1999_exact:{os.path.basename(src_p)}"
            n_from_99_exact += 1
        # Priority 2: Verified 2005/06 veteran -> 2005_06/faces/<verified_2005_uid>.png
        elif src_kind == "vet2005":
            v_uid = int(info.get("verified_2005_uid") or uid)
            if v_uid in retro_05:
                src_p = retro_05[v_uid]
                tag = f"vet2005:{os.path.basename(src_p)}"
                n_from_vet05 += 1
            elif nk and dob_y > 0:
                src_p = pick_verified_name_dob_face(fb_05_nd.get((nk, dob_y)), v_uid, dob_d)
                if src_p:
                    tag = f"05_nd:{os.path.basename(src_p)}"
                    n_from_05_nd += 1
                else:
                    src_p = pick_verified_name_dob_face(fb_mod_nd.get((nk, dob_y)), v_uid, dob_d)
                    if src_p:
                        tag = f"mod_nd:{os.path.basename(src_p)}"
                        n_from_mod_nd += 1
        # Priority 3: Strict exact (normalized_name, exact_dob_y, dob_d) fallback -> 2005_06 -> modern
        elif nk and dob_y > 0:
            src_p = pick_verified_name_dob_face(fb_05_nd.get((nk, dob_y)), uid, dob_d)
            if src_p:
                tag = f"05_nd:{os.path.basename(src_p)}"
                n_from_05_nd += 1
            else:
                src_p = pick_verified_name_dob_face(fb_mod_nd.get((nk, dob_y)), uid, dob_d)
                if src_p:
                    tag = f"mod_nd:{os.path.basename(src_p)}"
                    n_from_mod_nd += 1

        if src_p:
            chosen[uid] = src_p
            chosen_src_tag[uid] = tag
        else:
            n_unmapped_blank += 1

    # Wire verified SI-UID historical regens (1984-2009 waves)
    for rg in regens:
        ru = int(rg["uid"])
        if ru in chosen:
            continue
        if ru in retro_05:
            chosen[ru] = retro_05[ru]
            n_regens_05 += 1
        elif ru in modern_faces:
            chosen[ru] = modern_faces[ru]
            n_regens_mod += 1

    # Spot-check 7 key players strictly before writing
    spot_names = {
        "robbie fowler", "zinedine zidane", "edgar davids", "alessandro del piero",
        "viktor budyansky", "serhiy kovalenko", "andriy husin",
    }
    spot_report = {}
    for uid_str, info in uid_map.items():
        if info.get("source") != "fmf1999":
            continue
        nk = norm_name(info.get("name", ""))
        if nk in spot_names:
            u = int(uid_str)
            spot_report[nk] = {
                "fm06_uid": u,
                "fm20_uid": info.get("fm20_uid"),
                "mapped": chosen_src_tag.get(u, "BLANK"),
            }

    if os.path.isdir(dst_faces_dir):
        shutil.rmtree(dst_faces_dir)
    os.makedirs(dst_faces_dir, exist_ok=True)

    sorted_items = sorted(chosen.items())
    part_idx = 0
    cur_recs = []
    cur_dir = None
    linked_cnt = 0
    invalid_cnt = 0

    for uid, src_p in sorted_items:
        if not is_valid_png(src_p):
            invalid_cnt += 1
            continue
        if cur_dir is None or len(cur_recs) >= max_per_folder:
            if cur_dir is not None:
                write_fm06_config_xml(cur_dir, cur_recs)
            part_idx += 1
            cur_dir = os.path.join(dst_faces_dir, f"part_{part_idx:03d}")
            os.makedirs(cur_dir, exist_ok=True)
            cur_recs = []
        dst_png = os.path.join(cur_dir, f"{uid}.png")
        link_or_copy(src_p, dst_png)
        cur_recs.append((str(uid), f"graphics/pictures/person/{uid}/portrait"))
        linked_cnt += 1

    if cur_dir is not None and cur_recs:
        write_fm06_config_xml(cur_dir, cur_recs)

    return {
        "total": linked_cnt,
        "chunks": part_idx,
        "from_99_exact": n_from_99_exact,
        "from_vet05": n_from_vet05,
        "from_05_name_dob": n_from_05_nd,
        "from_mod_name_dob": n_from_mod_nd,
        "left_blank_safe": n_unmapped_blank,
        "regens_from_05": n_regens_05,
        "regens_from_mod": n_regens_mod,
        "invalid_pngs": invalid_cnt,
        "spot_check": spot_report,
    }


def resolve_effective_subdir(src_root, expected_child_name):
    """Auto-flatten single-nested source folders like logos/logos/ -> logos/ and kits/kits/ -> kits/."""
    if not os.path.isdir(src_root):
        return src_root
    entries = [e for e in os.listdir(src_root) if not e.startswith(".")]
    if len(entries) == 1 and entries[0].lower() == expected_child_name.lower():
        inner = os.path.join(src_root, entries[0])
        if os.path.isdir(inner):
            return inner
    return src_root


def remap_xml_tree(src_root, dst_root, out_gfx_root, kind_label, overlay_map):
    """Mirror a FM graphics folder tree (kits or logos) via hardlinks, remapping club UIDs
    in config.xml and collecting canonical O(1) entries into overlay_map."""
    eff_src = resolve_effective_subdir(src_root, kind_label)
    if os.path.isdir(dst_root):
        shutil.rmtree(dst_root)
    os.makedirs(dst_root, exist_ok=True)

    png_cnt = 0
    xml_cnt = 0
    rec_cnt = 0
    remapped_cnt = 0

    for root, dirs, files in os.walk(eff_src):
        rel = os.path.relpath(root, eff_src)
        out_dir = dst_root if rel == "." else os.path.join(dst_root, rel)
        os.makedirs(out_dir, exist_ok=True)
        # Map lowercased stem -> actual filename stem (preserving exact disk case)
        png_stem_map = {}
        for fn in files:
            if fn.lower().endswith(".png"):
                link_or_copy(os.path.join(root, fn), os.path.join(out_dir, fn))
                png_stem_map[fn[:-4].lower()] = fn[:-4]
                png_cnt += 1
        if "config.xml" in files:
            cfg_p = os.path.join(root, "config.xml")
            try:
                txt = open(cfg_p, "r", encoding="utf-8", errors="replace").read()
            except OSError:
                continue
            new_recs = []
            dir_rel_from_gfx = os.path.relpath(out_dir, out_gfx_root).replace("\\", "/")
            for m in CFG_REC_RE.finditer(txt):
                frm, to = m.group(1).strip(), m.group(2).strip()
                to_clean = to.replace("\\", "/")
                tm = TO_ENTITY_RE.search(to_clean)
                ent = None; uid_i = None; suf = None
                if tm:
                    ent = tm.group(1).lower()
                    uid_i = int(tm.group(2))
                    suf = tm.group(3).lower().strip("/")
                    if ent in ("club", "team") and uid_i in FM20_TO_FM06_CLUB_REMAP:
                        uid_i = FM20_TO_FM06_CLUB_REMAP[uid_i]
                        to_clean = f"graphics/pictures/{ent}/{uid_i}/{suf}"
                        remapped_cnt += 1
                if "1999_00/1999_00" in to_clean:
                    continue
                new_recs.append((frm, to_clean))

                # Resolve relative disk path without ".png" for overlay_map.tsv
                frm_clean = frm.replace("\\", "/").lstrip("/")
                if frm_clean.lower().endswith(".png"):
                    frm_clean = frm_clean[:-4]
                disk_rel = None
                if "/" not in frm_clean:
                    actual_stem = png_stem_map.get(frm_clean.lower())
                    if actual_stem:
                        disk_rel = f"{dir_rel_from_gfx}/{actual_stem}"
                else:
                    cand_png = os.path.join(out_dir, frm_clean.replace("/", os.sep) + ".png")
                    if os.path.isfile(cand_png):
                        disk_rel = f"{dir_rel_from_gfx}/{frm_clean}"

                if disk_rel and ent and uid_i is not None and suf:
                    key = f"pictures/{ent}/{uid_i}/{suf}"
                    # Explicit entry always takes priority over auto-generated aliases
                    overlay_map[key] = (disk_rel, 1)
                    # Add FM 2006 compatibility aliases (priority=0, won't overwrite explicit entries)
                    if suf == "logo":
                        overlay_map.setdefault(f"pictures/{ent}/{uid_i}/logo/huge", (disk_rel, 0))
                        if ent == "nation":
                            overlay_map.setdefault(f"pictures/team/{uid_i}/logo", (disk_rel, 0))
                            overlay_map.setdefault(f"pictures/team/{uid_i}/logo/huge", (disk_rel, 0))
                    elif suf == "icon" and ent == "nation":
                        overlay_map.setdefault(f"pictures/nation/{uid_i}/fed_icon", (disk_rel, 0))
                        overlay_map.setdefault(f"pictures/team/{uid_i}/icon", (disk_rel, 0))
                    elif suf.startswith("kits/"):
                        if ent == "team":
                            overlay_map.setdefault(f"pictures/club/{uid_i}/{suf}", (disk_rel, 0))
                        elif ent == "club":
                            overlay_map.setdefault(f"pictures/team/{uid_i}/{suf}", (disk_rel, 0))

            if new_recs:
                write_fm06_config_xml(out_dir, new_recs)
                xml_cnt += 1
                rec_cnt += len(new_recs)

    return {"src_used": eff_src, "pngs": png_cnt, "xmls": xml_cnt, "records": rec_cnt, "remapped": remapped_cnt}


def main():
    t0 = time.time()
    ap = argparse.ArgumentParser(description="Clean-Room CC0 1999/00 Graphics Overlay Remapper")
    ap.add_argument("--src-1999-dir", default="", help="Read-only ~/Documents/fm/1999 folder")
    ap.add_argument("--music-dir", required=True, help="Music FM2006sg game folder")
    ap.add_argument("--sqlite", default="", help="Read-only historical_master.sqlite for strict name+DOB fallback")
    ap.add_argument("--max-per-folder", type=int, default=1000)
    args = ap.parse_args()

    src_dir = args.src_1999_dir or fmsp.default_fm_edition_dir("1999")
    profile_dir = os.path.join(args.music_dir, "data", "db_profiles", "1999_00")
    out_gfx = os.path.join(args.music_dir, "data", "graphics_eras", "1999_00")
    faces_05 = os.path.join(args.music_dir, "data", "graphics_eras", "2005_06", "faces")
    modern_faces = os.path.join(args.music_dir, "data", "graphics", "pictures", "faces")

    fmsp.assert_not_inside_readonly_source(out_gfx, src_dir)
    os.makedirs(out_gfx, exist_ok=True)

    print("=" * 78)
    print("REMAPPING 1999/00 GRAPHICS OVERLAY ->", out_gfx)
    print("=" * 78)

    f_stats = remap_faces(
        os.path.join(src_dir, "faces"), faces_05, modern_faces, args.sqlite,
        profile_dir, os.path.join(out_gfx, "faces"), max_per_folder=args.max_per_folder
    )
    spot = f_stats.pop("spot_check", {})
    print(f"  [faces] {f_stats}")
    print("  [faces spot-check]:")
    for k in sorted(spot):
        print(f"    - {k:22s}: {spot[k]}")

    overlay_map = {}
    k_stats = remap_xml_tree(os.path.join(src_dir, "kits"), os.path.join(out_gfx, "kits"), out_gfx, "kits", overlay_map)
    print(f"  [kits]  {k_stats}")

    l_stats = remap_xml_tree(os.path.join(src_dir, "logos"), os.path.join(out_gfx, "logos"), out_gfx, "logos", overlay_map)
    print(f"  [logos] {l_stats}")

    # Replace anachronistic 2008+ Ukrainian Premier League (UPL) logo on Vyshcha Liha (5314301)
    # with the authentic 1996-2008 PFL Ukraine crest (5314302) that governed Vyshcha Liha in 1999/00!
    pfl_norm_rel = "logos/Europe/Ukraine/Competitions/normal/5314302"
    pfl_sm_rel   = "logos/Europe/Ukraine/Competitions/small/5314302"
    pfl_norm_abs = os.path.join(out_gfx, pfl_norm_rel.replace("/", os.sep) + ".png")
    pfl_sm_abs   = os.path.join(out_gfx, pfl_sm_rel.replace("/", os.sep) + ".png")
    if os.path.isfile(pfl_norm_abs):
        for rel_dst, src_abs in (
            ("logos/Europe/Ukraine/Competitions/normal/5314301.png", pfl_norm_abs),
            ("logos/Europe/Ukraine/Competitions/normal/alt/5314301.png", pfl_norm_abs),
            ("logos/Europe/Ukraine/Competitions/small/5314301.png", pfl_sm_abs if os.path.isfile(pfl_sm_abs) else pfl_norm_abs),
            ("logos/Europe/Ukraine/Competitions/small/alt/5314301.png", pfl_sm_abs if os.path.isfile(pfl_sm_abs) else pfl_norm_abs),
        ):
            dst_abs = os.path.join(out_gfx, rel_dst.replace("/", os.sep))
            if os.path.isdir(os.path.dirname(dst_abs)):
                link_or_copy(src_abs, dst_abs)
        overlay_map["pictures/comp/5314301/logo"]      = (pfl_norm_rel, 2)
        overlay_map["pictures/comp/5314301/logo/huge"] = (pfl_norm_rel, 2)
        overlay_map["pictures/comp/5314301/icon"]      = (pfl_sm_rel if os.path.isfile(pfl_sm_abs) else pfl_norm_rel, 2)
        print("  [logos] Replaced anachronistic 2008+ UPL logo on Vyshcha Liha (5314301) with 1999 PFL Ukraine crest!")

    # Write flat O(1) runtime overlay index: data/graphics_eras/1999_00/overlay_map.tsv
    ov_tsv = os.path.join(out_gfx, "overlay_map.tsv")
    with open(ov_tsv, "w", encoding="utf-8", newline="\n") as f:
        for k in sorted(overlay_map):
            rel_path, _prio = overlay_map[k]
            assert "1999_00/1999_00" not in rel_path and "1999_00\\1999_00" not in rel_path
            f.write(f"{k}\t{rel_path}\n")
    print(f"  [overlay_map.tsv] wrote {len(overlay_map):,} canonical logo/kit/flag overrides -> {ov_tsv}")

    # Explicit retro logo & kit spot-check
    spot_keys = [
        ("Juventus logo",   "pictures/club/1139/logo"),
        ("Juventus icon",   "pictures/club/1139/icon"),
        ("Juventus kit H",  "pictures/team/1139/kits/home"),
        ("Arsenal logo",    "pictures/club/602/logo"),
        ("Chelsea logo",    "pictures/club/630/logo"),
        ("Man City logo",   "pictures/club/679/logo"),
        ("Liverpool logo",  "pictures/club/676/logo"),
        ("Man Utd logo",    "pictures/club/680/logo"),
        ("Premier Lg 11",   "pictures/comp/11/logo"),
        ("Serie A 32",      "pictures/comp/32/logo"),
        ("UCL 1301394",     "pictures/comp/1301394/logo"),
        ("UEFA Cup 1301396","pictures/comp/1301396/logo"),
    ]
    print("  [logos/kits spot-check]:")
    missing_spot = []
    for lbl, sk in spot_keys:
        v = overlay_map.get(sk)
        if v:
            disk_ok = os.path.isfile(os.path.join(out_gfx, v[0].replace("/", os.sep) + ".png"))
            print(f"    - {lbl:18s}: {sk} -> {v[0]} (disk_ok={disk_ok})")
            if not disk_ok:
                missing_spot.append(lbl)
        else:
            print(f"    - {lbl:18s}: MISSING ({sk})")
            missing_spot.append(lbl)
    assert not missing_spot, f"Missing expected retro 1999 assets: {missing_spot}"

    # Double-prefix audit across entire data/graphics_eras/1999_00/
    dbl_hits = 0
    for root, _, files in os.walk(out_gfx):
        if "config.xml" in files:
            txt = open(os.path.join(root, "config.xml"), "r", encoding="utf-8", errors="replace").read()
            if "1999_00/1999_00" in txt or "1999_00\\1999_00" in txt:
                dbl_hits += 1
    assert dbl_hits == 0, f"Found {dbl_hits} double-prefix config.xml files!"
    print(f"[DONE] 1999/00 graphics overlay built in {time.time() - t0:.1f}s (double_prefix_hits=0)")


if __name__ == "__main__":
    main()
