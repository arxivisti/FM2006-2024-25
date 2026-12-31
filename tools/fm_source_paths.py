#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
fm_source_paths.py -- Clean-Room CC0 Centralized Read-Only FM Source DB Resolver
================================================================================
Resolves external Football Manager raw source databases strictly READ-ONLY via
either an explicit CLI path or the portable centralized directory:
    os.path.expanduser("~/Documents/fm/<edition_year>")
(override root via environment variable FM_SOURCE_DB_ROOT).

Supported edition layouts (strictly READ-ONLY, zero hardcoded user paths):
  - ~/Documents/fm/2008/  -> e.g. 800/ or db/800/
  - ~/Documents/fm/2009/  -> e.g. db/900/ or 900/
  - ~/Documents/fm/2024/  -> e.g. db/2430/2430_fm/ (highest versioned *_fm subfolder)
  - ~/Documents/fm/2027/  -> e.g. db/2700/2700_fm/, 2700/2700_fm/, or 2700_fm/

Also enforces hard write-protection (`assert_not_inside_readonly_source`) so no
builder or ingester can ever write inside ~/Documents/fm/* or any source DB folder.
"""

import os
import re

DEFAULT_REQUIRED_FILES = ("server_db.dat", "people_db.dat")

# Preferred relative probe order per FM edition year (checked first before generic scan)
EDITION_SUBPATH_HINTS = {
    "2006": ("db", "data/db"),
    "2007": ("702", "701", "700", "db/702", "db/701", "db/700"),
    "2008": ("802", "801", "800", "db/802", "db/801", "db/800"),
    "2009": ("db/930", "db/920", "db/910", "db/900", "930", "920", "910", "900"),
    "2014": ("db/1400/fm", "1400/fm", "db/1430/1430_fm", "1430/1430_fm"),
    "2024": (
        "db/2430/2430_fm", "2430/2430_fm", "2430_fm",
        "db/2400/2400_fm", "2400/2400_fm", "2400_fm",
        "db/2340/2340_fm", "db/2330/2330_fm", "db/2300/2300_fm",
    ),
    "2027": (
        "db/2700/2700_fm", "2700/2700_fm", "2700_fm",
        "database/db/2700/2700_fm", "shared/data/database/db/2700/2700_fm",
        "db/2620/2620_fm", "2620/2620_fm", "2620_fm",
    ),
}


def default_fm_sources_root() -> str:
    """Return portable centralized READ-ONLY FM source DB root (~/Documents/fm)."""
    env_root = os.environ.get("FM_SOURCE_DB_ROOT", "").strip()
    if env_root:
        return os.path.abspath(os.path.expanduser(os.path.expandvars(env_root)))
    return os.path.abspath(os.path.expanduser(os.path.join("~", "Documents", "fm")))


def default_fm_edition_dir(edition_year) -> str:
    """Return portable ~/Documents/fm/<edition_year> path without hardcoding usernames."""
    return os.path.join(default_fm_sources_root(), str(edition_year).strip())


def _has_required_files(d: str, require_files) -> bool:
    if not d or not os.path.isdir(d):
        return False
    return all(os.path.isfile(os.path.join(d, fn)) for fn in require_files)


def _version_sort_key(path: str):
    nums = [int(x) for x in re.findall(r"\d+", os.path.basename(path))]
    parent_nums = [int(x) for x in re.findall(r"\d+", os.path.basename(os.path.dirname(path)))]
    return (max(nums) if nums else 0, max(parent_nums) if parent_nums else 0, path.lower())


def resolve_fm_source_db(
    edition_year=None,
    explicit_path: str = "",
    require_files=DEFAULT_REQUIRED_FILES,
    max_depth: int = 5,
) -> str:
    """
    Resolve a strictly READ-ONLY FM source database leaf folder containing `require_files`.

    Resolution priority:
      1. `explicit_path` if supplied (expands `~` and env vars; if it points to a parent
         directory like `~/Documents/fm/2008`, auto-descends to `800/`).
      2. Centralized default `~/Documents/fm/<edition_year>` when `explicit_path` is empty.
    """
    ed_str = str(edition_year).strip() if edition_year is not None else ""
    if explicit_path and explicit_path.strip():
        base = os.path.abspath(os.path.expanduser(os.path.expandvars(explicit_path.strip())))
    elif ed_str:
        base = default_fm_edition_dir(ed_str)
    else:
        raise ValueError("Provide either an explicit source DB path or an FM edition_year (e.g. 2008, 2009, 2024, 2027).")

    if _has_required_files(base, require_files):
        return base

    if not os.path.isdir(base):
        raise FileNotFoundError(
            f"Read-only FM source DB directory not found: {base}. "
            f"Place raw FM {ed_str or '<year>'} database files under ~/Documents/fm/{ed_str or '<year>'} "
            f"(or pass an explicit CLI path / set FM_SOURCE_DB_ROOT)."
        )

    # 1. Check edition-specific preferred subpaths first
    for rel in EDITION_SUBPATH_HINTS.get(ed_str, ()):
        cand = os.path.join(base, *rel.split("/"))
        if _has_required_files(cand, require_files):
            return os.path.abspath(cand)

    # 2. Generic bounded read-only walk, preferring highest versioned subfolder (e.g. 2700_fm > 2620_fm)
    matches = []
    base_depth = base.rstrip(os.sep).count(os.sep)
    for root, dirs, files in os.walk(base):
        depth = root.rstrip(os.sep).count(os.sep) - base_depth
        if all(fn in files for fn in require_files):
            matches.append(os.path.abspath(root))
            dirs[:] = []
            continue
        if depth >= max_depth:
            dirs[:] = []
            continue
        dirs.sort(reverse=True)

    if matches:
        matches.sort(key=_version_sort_key, reverse=True)
        return matches[0]

    req_list = ", ".join(require_files)
    raise FileNotFoundError(
        f"No FM database folder containing ({req_list}) found under read-only source directory: {base}. "
        f"Populate ~/Documents/fm/{ed_str or '<year>'} with the raw FM database folder or pass an explicit CLI path."
    )


def _is_same_or_subpath(target: str, parent: str) -> bool:
    if not target or not parent:
        return False
    t = os.path.normcase(os.path.abspath(target))
    p = os.path.normcase(os.path.abspath(parent))
    try:
        return os.path.commonpath([t, p]) == p
    except ValueError:
        return False


def assert_not_inside_readonly_source(output_path: str, *source_dirs: str) -> None:
    """Hard write-protection guard: refuses any write targeting ~/Documents/fm/* or any source DB."""
    out_abs = os.path.abspath(os.path.expanduser(os.path.expandvars(output_path)))
    fm_root = default_fm_sources_root()
    if _is_same_or_subpath(out_abs, fm_root):
        raise RuntimeError(
            f"REFUSING to write inside centralized read-only FM source root ({fm_root}): {out_abs}"
        )
    for src in source_dirs:
        if not src:
            continue
        src_abs = os.path.abspath(os.path.expanduser(os.path.expandvars(src)))
        if _is_same_or_subpath(out_abs, src_abs):
            raise RuntimeError(
                f"REFUSING to write inside read-only source DB directory ({src_abs}): {out_abs}"
            )
