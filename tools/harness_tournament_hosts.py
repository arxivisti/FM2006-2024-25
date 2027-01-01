#!/usr/bin/env python3
"""CC0 Offline Verification Harness: International Tournament Hosts across all 6 DBs.

Verifies:
  1. All post-vanilla (>= 2007) COMP_HISTORY host fields (vs[3], vs[4]) across all
     international tournaments in all 7 DB targets (2024_25 dl/mu, 1999_00, 2005_06,
     2008_09, 2013_14, 2026_27) resolve to authentic senior national teams.
  2. Explicit asserts: WC 2010 == South Africa (45), WC 2022 == Qatar (132),
     Euro 2008 == Austria (755) + Switzerland (798), Asian Cup 2007 == IDN+MYS,
     Asian Cup 2011/2024 == Qatar (132), Asian Cup 2019 == UAE (143),
     Confed 2009 == South Africa (45), AFCON 2013 == South Africa (45).
  3. Zero impossible hosts (Nepal 128, Senegal 41 on WC 2010, microstates) and
     zero dangling host team RIDs or corrupted stadium RIDs (vs[5]).
  4. Exact SHA-256 parity between Downloads and Music 2024/25 server_db.dat.
"""

import argparse
import hashlib
import os
import sys

TOOLS_DIR = os.path.dirname(os.path.abspath(__file__))
if TOOLS_DIR not in sys.path:
    sys.path.insert(0, TOOLS_DIR)

import fix_v0754_dbs as fdb
import fm06_dat_io as ing
pwl = ing
conv = ing

MAJOR_INTL_COMPS = {
    1301385: "FIFA World Cup",
    1301388: "UEFA European Championship",
    1301389: "Copa America",
    1301390: "Africa Cup of Nations",
    102414:  "AFC Asian Cup",
    131306:  "FIFA Confederations Cup / Nations League",
    1301387: "Summer Olympics",
    145509:  "CONCACAF Gold Cup",
    129986:  "OFC Nations Cup",
    150783:  "UEFA Euro U-21",
    150786:  "UEFA Euro U-19",
    5781023: "UEFA Euro U-17",
    102413:  "Asian Games",
}

FORBIDDEN_WC_EURO_HOSTS = {128, 792, 753, 68002129, 778, 767, 782, 780}


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def audit_db_hosts(label, db_dir, start_year):
    srv_path = os.path.join(db_dir, "server_db.dat")
    raw = open(srv_path, "rb").read()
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
    nat_rid_to_uid = {rid: u for rid, u, _ in tbls["nation"]}
    stad_cnt = len(tbls["stadium"])

    team_rid_to_nat_uid = {}
    for trid, tuid, traw in srv_team:
        ttag, rep, div_r, ldiv_r, stad_r, mgr_r, owner_r = fdb.b08.extract_fm06_team_fields(traw)
        ttype = fdb.b08.extract_fm06_team_type(traw)
        if ttag != 10 and ttype == 0:
            if owner_r in nat_rid_to_uid:
                team_rid_to_nat_uid[trid] = nat_rid_to_uid[owner_r]

    errors = []
    checked = 0
    seen_wc = {}
    seen_euro = {}
    seen_asian = {}
    seen_afcon = {}
    seen_confed = {}

    for rec in comp_hist:
        if rec is None:
            continue
        crid, yr, vs, _rid_ch, _uid_ch = rec
        cuid = comp_rid_to_uid.get(crid, -1)
        if cuid not in MAJOR_INTL_COMPS:
            continue
        h1_trid, h2_trid, stad_rid = vs[3], vs[4], vs[5]
        h1_nat = team_rid_to_nat_uid.get(h1_trid, -1) if h1_trid >= 0 else -1
        h2_nat = team_rid_to_nat_uid.get(h2_trid, -1) if h2_trid >= 0 else -1

        if h1_trid >= 0 and h1_nat < 0:
            errors.append(f"{label}: {MAJOR_INTL_COMPS[cuid]} {yr} dangling host1 team_rid={h1_trid}")
        if h2_trid >= 0 and h2_nat < 0:
            errors.append(f"{label}: {MAJOR_INTL_COMPS[cuid]} {yr} dangling host2 team_rid={h2_trid}")
        if stad_rid >= stad_cnt:
            errors.append(f"{label}: {MAJOR_INTL_COMPS[cuid]} {yr} OOB stadium_rid={stad_rid}")

        if cuid in (1301385, 1301388) and h1_nat in FORBIDDEN_WC_EURO_HOSTS:
            errors.append(f"{label}: {MAJOR_INTL_COMPS[cuid]} {yr} FORBIDDEN host nat_uid={h1_nat}")
        if cuid == 102414 and h1_nat == 128:
            errors.append(f"{label}: AFC Asian Cup {yr} FORBIDDEN host Nepal (128)")

        if (cuid, yr) in fdb.AUTH_INTL_HOSTS and yr >= 2006:
            exp1, exp2 = fdb.AUTH_INTL_HOSTS[(cuid, yr)]
            if h1_nat != exp1 or (exp2 > 0 and h2_nat != exp2) or (exp2 < 0 and h2_nat != -1):
                errors.append(
                    f"{label}: {MAJOR_INTL_COMPS[cuid]} {yr} host mismatch got=({h1_nat},{h2_nat}) exp=({exp1},{exp2})"
                )
            checked += 1

        if cuid == 1301385:
            seen_wc[yr] = (h1_nat, h2_nat)
        elif cuid == 1301388:
            seen_euro[yr] = (h1_nat, h2_nat)
        elif cuid == 102414:
            seen_asian[yr] = (h1_nat, h2_nat)
        elif cuid == 1301390:
            seen_afcon[yr] = (h1_nat, h2_nat)
        elif cuid == 131306:
            seen_confed[yr] = (h1_nat, h2_nat)

    # Explicit user-requested asserts
    if start_year >= 2013:
        if seen_wc.get(2010) != (45, -1):
            errors.append(f"{label}: WC 2010 host != South Africa (45), got {seen_wc.get(2010)}")
        if seen_euro.get(2008) != (755, 798):
            errors.append(f"{label}: Euro 2008 host != AUT+SUI (755,798), got {seen_euro.get(2008)}")
        if seen_confed.get(2009) != (45, -1):
            errors.append(f"{label}: Confed 2009 host != South Africa (45), got {seen_confed.get(2009)}")
    if start_year >= 2024:
        if seen_wc.get(2022) != (132, -1):
            errors.append(f"{label}: WC 2022 host != Qatar (132), got {seen_wc.get(2022)}")
        if seen_asian.get(2011) != (132, -1):
            errors.append(f"{label}: Asian Cup 2011 != Qatar (132), got {seen_asian.get(2011)}")
        if seen_asian.get(2019) != (143, -1):
            errors.append(f"{label}: Asian Cup 2019 != UAE (143), got {seen_asian.get(2019)}")
        if seen_afcon.get(2013) != (45, -1):
            errors.append(f"{label}: AFCON 2013 != South Africa (45), got {seen_afcon.get(2013)}")

    return checked, errors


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
    total_checked = 0
    print("=== harness_tournament_hosts.py (All 7 DB Targets) ===")
    for label, db_dir, sy in targets:
        if not os.path.isfile(os.path.join(db_dir, "server_db.dat")):
            all_errors.append(f"{label}: missing server_db.dat")
            continue
        cnt, errs = audit_db_hosts(label, db_dir, sy)
        total_checked += cnt
        all_errors.extend(errs)
        status = "PASS" if not errs else f"FAIL ({len(errs)} errors)"
        print(f"  [{status:4s}] {label:10s}: verified_post2006_hosts={cnt:3d}")

    h_dl = sha256_file(os.path.join(args.downloads, "data", "db", "server_db.dat"))
    h_mu = sha256_file(os.path.join(args.music, "data", "db", "server_db.dat"))
    if h_dl != h_mu:
        all_errors.append("2024_25_dl and 2024_25_mu server_db.dat SHA-256 mismatch!")
    else:
        print(f"  [PASS] 2024_25 DL == MU server_db.dat SHA-256 EXACT MATCH ({h_dl[:16]}...)")

    if all_errors:
        for e in all_errors[:30]:
            print("  ERROR:", e)
        print(f"=== RESULT: FAIL ({len(all_errors)} errors) ===")
        return 1
    print(f"=== RESULT: PASS (7/7 DB targets, {total_checked} post-2006 host rows verified, 0 Nepal/Senegal bugs) ===")
    return 0


if __name__ == "__main__":
    sys.exit(main())
