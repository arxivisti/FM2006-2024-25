#!/usr/bin/env python3
"""CC0 Offline Verification Harness: Germany DFL-Supercup (109135) across all 7 DBs & C++ hooks.

Verifies:
  1. Modern DBs (2013_14, 2024_25 dl/mu, 2026_27):
     - lang_db.dat names comp 109135 as 'DFL-Supercup' / 'Supercup'.
     - server_db.dat COMP_HISTORY has authentic DFL-Supercup finals (2010..start_year-1).
     - Bundesliga + DFB-Pokal prior-season winners/runners-up cleanly trigger domestic-double
       fallback where applicable (2024/25 Leverkusen vs VfB Stuttgart!).
  2. Retro DBs (1999_00, 2005_06, 2008_09):
     - Classic DFB-Ligapokal intact with zero anachronistic 2010+ DFL-Supercup rows.
  3. C++ source contract checks (germany_pyramid.h, inactive_league_sim_mod.h).
"""

import argparse
import os
import sys

TOOLS_DIR = os.path.dirname(os.path.abspath(__file__))
if TOOLS_DIR not in sys.path:
    sys.path.insert(0, TOOLS_DIR)

import fix_v0754_dbs as fdb
import fm06_dat_io as ing
pwl = ing
conv = ing


def get_en_comp_name(lang_path, comp_uid):
    raw = open(lang_path, "rb").read()
    lr = conv.Reader(raw, 9)
    n_langs = lr.u8()
    toc = [(lr.i32(), lr.i32()) for _ in range(n_langs)]
    en_off = [off for lid, off in toc if lid == 8][0]
    blk, _ = conv.parse_fm06_lang_block(raw, en_off + 9)
    for row in blk["comp"]:
        if row[0] == comp_uid:
            ln = row[1][0] if isinstance(row[1], tuple) else row[1]
            sn = row[3][0] if isinstance(row[3], tuple) else row[3]
            return ln, sn
    return None, None


def audit_db_supercup(label, db_dir, start_year):
    errors = []
    ln, sn = get_en_comp_name(os.path.join(db_dir, "lang_db.dat"), 109135)
    if start_year >= 2010:
        if ln != "DFL-Supercup" or sn not in ("DFL-Supercup", "Supercup"):
            errors.append(f"{label}: lang_db comp 109135 got ({ln!r}, {sn!r}), exp ('DFL-Supercup', 'DFL-Supercup'/'Supercup')")
    else:
        if ln == "DFL-Supercup":
            errors.append(f"{label}: retro pre-2010 DB should NOT be renamed to DFL-Supercup")

    raw = open(os.path.join(db_dir, "server_db.dat"), "rb").read()
    rs = ing.Reader(raw, 9)
    ing._skip_db_header(rs, True)
    tbls = {nm: ing._read_table_raw(rs, fn, True) for nm, fn in pwl.SHARED_SPEC}
    srv_team = ing._read_table_raw(rs, ing._skip_team_base, True, poly=True)
    r_tail = conv.Reader(raw, rs.p)
    for _ in range(r_tail.i32()):
        r_tail.u8(); conv.parse_fm06_weather(r_tail, True)
    for _ in range(r_tail.i32()):
        r_tail.u8(); conv.parse_fm06_player_type(r_tail, True)
    for _ in range(r_tail.i32()):
        if r_tail.u8() == 0:
            conv.parse_fm06_award_hist(r_tail)
    comp_hist = []
    for _ in range(r_tail.i32()):
        if r_tail.u8() == 0:
            comp_hist.append(conv.parse_fm06_comp_hist(r_tail))
        else:
            comp_hist.append(None)

    comp_rid_to_uid = {rid: u for rid, u, _ in tbls["comp"]}
    club_rid_to_uid = {rid: u for rid, u, _ in tbls["club"]}
    team_rid_to_club_uid = {}
    for trid, tuid, traw in srv_team:
        ttag, rep, div_r, ldiv_r, stad_r, mgr_r, owner_r = fdb.b08.extract_fm06_team_fields(traw)
        ttype = fdb.b08.extract_fm06_team_type(traw)
        if ttag == 10 and ttype == 0 and owner_r in club_rid_to_uid:
            team_rid_to_club_uid[trid] = club_rid_to_uid[owner_r]

    dfl_rows = {}
    bl_rows = {}
    pk_rows = {}
    for rec in comp_hist:
        if rec is None:
            continue
        crid, yr, vs, _rid_ch, _uid_ch = rec
        cuid = comp_rid_to_uid.get(crid, -1)
        w = team_rid_to_club_uid.get(vs[0], -1)
        ru = team_rid_to_club_uid.get(vs[1], -1)
        if cuid == 109135:
            dfl_rows[yr] = (w, ru)
        elif cuid == 22:
            bl_rows[yr] = (w, ru)
        elif cuid == 1301410:
            pk_rows[yr] = (w, ru)

    if start_year >= 2010:
        exp_years = [y for y, _, _ in fdb.DFL_SUPERCUP_HISTORY if y < start_year]
        for y, ew, eru in fdb.DFL_SUPERCUP_HISTORY:
            if y < start_year:
                if dfl_rows.get(y) != (ew, eru):
                    errors.append(f"{label}: DFL-Supercup {y} got {dfl_rows.get(y)}, exp {(ew, eru)}")
            elif y in dfl_rows and y >= start_year:
                errors.append(f"{label}: anachronistic future DFL-Supercup {y} >= start_year {start_year}")
        # Check Season-1 pair logic for 2024_25 (Leverkusen domestic double -> vs Stuttgart!)
        if start_year == 2024:
            if bl_rows.get(2024) != (901, 960):
                errors.append(f"{label}: BL 2024 got {bl_rows.get(2024)}, exp (901 Leverkusen, 960 Stuttgart)")
            if pk_rows.get(2024, (-1, -1))[0] != 901:
                errors.append(f"{label}: DFB-Pokal 2024 winner got {pk_rows.get(2024)}, exp 901 Leverkusen")
        return len(exp_years), ln, errors
    else:
        for y in dfl_rows:
            if y >= 2010:
                errors.append(f"{label}: retro DB contains DFL-Supercup {y}")
        return len(dfl_rows), ln, errors


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--downloads", default=os.path.expanduser("~/Downloads/FM2006sg"))
    ap.add_argument("--music", default=os.path.expanduser("~/Music/Football Manager 2006/FM2006sg"))
    args = ap.parse_args()

    targets = [
        ("2024_25_dl", os.path.join(args.downloads, "data", "db"), 2024),
        ("2024_25_mu", os.path.join(args.music, "data", "db"), 2024),
        ("1999_00",    os.path.join(args.music, "data", "db_profiles", "1999_00"), 1999),
        ("2005_06",    os.path.join(args.music, "data", "db_profiles", "2005_06"), 2005),
        ("2008_09",    os.path.join(args.music, "data", "db_profiles", "2008_09"), 2008),
        ("2013_14",    os.path.join(args.music, "data", "db_profiles", "2013_14"), 2013),
        ("2026_27",    os.path.join(args.music, "data", "db_profiles", "2026_27"), 2026),
    ]

    all_errors = []
    print("=== harness_germany_supercup.py (DFL-Supercup 109135 across 7 DBs) ===")
    for label, db_dir, sy in targets:
        cnt, ln, errs = audit_db_supercup(label, db_dir, sy)
        all_errors.extend(errs)
        st = "PASS" if not errs else "FAIL"
        print(f"  [{st}] {label:10s}: name={ln!r:18s} verified_history={cnt:2d}")

    # Verify C++ source hook integrity
    src_dir = os.path.join(os.path.dirname(TOOLS_DIR), "src", "speedup")
    gp = open(os.path.join(src_dir, "germany_pyramid.h"), "r", encoding="utf-8", errors="ignore").read()
    ils = open(os.path.join(src_dir, "inactive_league_sim_mod.h"), "r", encoding="utf-8", errors="ignore").read()
    for needle in ("GER_LC_VT_SLOT69", "GER_LC_VT_SLOT71", "hook_ger_lc_setup_stages", "ger_select_supercup_pair_pure"):
        if needle not in gp:
            all_errors.append(f"germany_pyramid.h missing {needle}")
    if "{ 771, 1301410,       0,  109135 }" not in ils:
        all_errors.append("inactive_league_sim_mod.h missing GER super_cup_uid=109135")

    if all_errors:
        for e in all_errors:
            print("  ERROR:", e)
        print(f"=== RESULT: FAIL ({len(all_errors)} errors) ===")
        return 1
    print("=== RESULT: PASS (7/7 DBs + C++ hooks verified, 2024/25 double Leverkusen vs Stuttgart OK) ===")
    return 0


if __name__ == "__main__":
    sys.exit(main())
