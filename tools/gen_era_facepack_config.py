#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gen_era_facepack_config.py -- CC0 Phase 3 Per-Season Delta Facepack Config Generator
====================================================================================
Scans an optional per-season graphics overlay folder:
    data/graphics_eras/<profile_id>/pictures/players/
and generates a clean FM 2006 config.xml mapping:
  - Standard PNGs named <uid>.png directly to graphics/pictures/person/<uid>/portrait
  - FM 27 high-UID PNGs (e.g. 2000381234.png) automatically remapped via uid_remap_2627.json
    to their exact FM 2006 safe UID (< 2,000,000,000), WITHOUT renaming the user's PNGs!

Usage:
    python tools/gen_era_facepack_config.py \
        --overlay-dir  <FM2006>/data/graphics_eras/2026_27/pictures/players \
        --remap-json   <FM2006>/data/db_profiles/2026_27/uid_remap_2627.json
"""

import argparse
import json
import os
import re


def generate_facepack_config(overlay_dir, remap_json_path=None):
    overlay_dir = os.path.abspath(overlay_dir)
    os.makedirs(overlay_dir, exist_ok=True)

    remap = {}
    if remap_json_path and os.path.isfile(remap_json_path):
        data = json.load(open(remap_json_path, "r", encoding="utf-8"))
        raw_map = data.get("fm27_to_fm06_uid", data)
        if isinstance(raw_map, dict):
            for k, v in raw_map.items():
                try:
                    remap[str(int(k))] = int(v)
                except (ValueError, TypeError):
                    pass

    entries = []
    direct_cnt = 0
    remapped_cnt = 0
    skipped_cnt = 0

    for fname in sorted(os.listdir(overlay_dir)):
        low = fname.lower()
        if not (low.endswith(".png") or low.endswith(".tga")):
            continue
        stem = os.path.splitext(fname)[0]
        m = re.match(r"^(?:r-)?(\d+)$", stem)
        if not m:
            skipped_cnt += 1
            continue
        raw_uid_str = m.group(1)
        raw_uid = int(raw_uid_str)
        if raw_uid_str in remap:
            target_uid = remap[raw_uid_str]
            remapped_cnt += 1
        elif 0 < raw_uid < 2_000_000_000:
            target_uid = raw_uid
            direct_cnt += 1
        else:
            skipped_cnt += 1
            continue
        entries.append((stem, target_uid))

    lines = [
        "<record>",
        "\t<boolean id=\"preload\" value=\"false\"/>",
        "\t<boolean id=\"amap\" value=\"false\"/>",
        "\t<list id=\"maps\">",
    ]
    for stem, target_uid in entries:
        lines.append(
            f"\t\t<record from=\"{stem}\" to=\"graphics/pictures/person/{target_uid}/portrait\"/>"
        )
    lines.extend([
        "\t</list>",
        "</record>",
        "",
    ])

    cfg_path = os.path.join(overlay_dir, "config.xml")
    with open(cfg_path, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))

    return {
        "config_path": cfg_path,
        "total_mapped": len(entries),
        "direct": direct_cnt,
        "remapped_2b": remapped_cnt,
        "skipped": skipped_cnt,
    }


def main():
    ap = argparse.ArgumentParser(description="Generate FM 2006 delta facepack config.xml with >=2B UID remap support")
    ap.add_argument("--overlay-dir", required=True, help="Target pictures/players overlay folder")
    ap.add_argument("--remap-json",  default="",  help="Path to uid_remap_2627.json")
    args = ap.parse_args()
    res = generate_facepack_config(args.overlay_dir, args.remap_json or None)
    print(f"[OK] Wrote {res['config_path']} "
          f"(total={res['total_mapped']}, direct={res['direct']}, remapped_2b={res['remapped_2b']}, skipped={res['skipped']})")


if __name__ == "__main__":
    main()
