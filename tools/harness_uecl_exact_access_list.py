#!/usr/bin/env python3
"""CC0 Offline Verification Harness: Exact 2024/25 UEFA Conference League Access List.

Verifies BOTH 2024/25 server_db.dat files (Downloads & Music) AND exact 4-round
qualifying bracket algebra (Russia suspended, 54 active UEFA associations):
  - 1QR: 50 teams (25 ties -> 25w)
  - 2QR: 98 teams (49 ties: 12 CP [UCL Q1l] + 86 MP [55 dir + 25 1QRw + 6 UEL Q1l] -> 49w)
  - 3QR: 60 teams (30 ties: 8 CP [6 2QR CPw + 2 UCL Q1l byes] + 52 MP [43 2QR MPw + 9 UEL Q2l] -> 30w)
  - PO:  48 teams (24 ties: 10 CP [4 3QR CPw + 6 UEL Q3 CPl] + 38 MP [5 Top-5 + 26 3QR MPw + 7 UEL Q3 MPl] -> 24w)
  - LP:  36 teams (24 POw + 12 UEL POl)
  - Exact 110/110 DB-tagged real clubs (0 Russian clubs, 0 duplicates, BUL/SVK 2QR,
    LTU FK TransINVEST 2QR, MKD GFK Tikves 1QR, LIE FC Vaduz 2QR, UKR Dnipro-1 2QR).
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


def audit_uecl_db(label, db_dir):
    errors = []
    raw = open(os.path.join(db_dir, "server_db.dat"), "rb").read()
    rs = ing.Reader(raw, 9)
    ing._skip_db_header(rs, True)
    tbls = {nm: ing._read_table_raw(rs, fn, True) for nm, fn in pwl.SHARED_SPEC}
    srv_team = ing._read_table_raw(rs, ing._skip_team_base, True, poly=True)

    comp_uid_to_rid = {u: rid for rid, u, _ in tbls["comp"]}
    club_rid_to_uid = {rid: u for rid, u, _ in tbls["club"]}

    uecl_rid = comp_uid_to_rid[1301398]
    ucl_rid = comp_uid_to_rid[1301394]
    uel_rid = comp_uid_to_rid[1301396]

    db_uecl = {}  # club_uid -> seed_byte (0=PO, 2=Q2, 3=Q1)
    db_ucl_uel = set()
    for trid, tuid, traw in srv_team:
        ttag, rep, div_r, ldiv_r, stad_r, mgr_r, owner_r = fdb.b08.extract_fm06_team_fields(traw)
        ttype = fdb.b08.extract_fm06_team_type(traw)
        if ttag != 10 or ttype != 0:
            continue
        cuid = club_rid_to_uid.get(owner_r, -1)
        cc_rid = int.from_bytes(traw[33:37], "little", signed=True)
        seed = traw[37]
        if cc_rid == uecl_rid:
            db_uecl[cuid] = seed
        elif cc_rid in (ucl_rid, uel_rid):
            db_ucl_uel.add(cuid)

    exp_po = set(fdb.UECL_2024_PO)
    exp_q2 = set(fdb.UECL_2024_Q2)
    exp_q1 = set(fdb.UECL_2024_Q1)
    exp_all = exp_po | exp_q2 | exp_q1

    if len(db_uecl) != 110:
        errors.append(f"{label}: expected 110 UECL-tagged clubs in DB, got {len(db_uecl)}")
    missing = exp_all - set(db_uecl.keys())
    extra = set(db_uecl.keys()) - exp_all
    if missing:
        errors.append(f"{label}: missing UECL club UIDs: {sorted(missing)[:10]}")
    if extra:
        errors.append(f"{label}: unexpected extra UECL club UIDs: {sorted(extra)[:10]}")

    overlap = exp_all & db_ucl_uel
    if overlap:
        errors.append(f"{label}: cross-tier overlap with UCL/UEL: {sorted(overlap)}")

    # Verify exact entry round seed bytes (0=PO, 2=2QR, 3=1QR)
    got_po = {u for u, s in db_uecl.items() if s == 0}
    got_q2 = {u for u, s in db_uecl.items() if s == 2}
    got_q1 = {u for u, s in db_uecl.items() if s == 3}
    if got_po != exp_po:
        errors.append(f"{label}: PO mismatch got={len(got_po)} exp=5")
    if got_q2 != exp_q2:
        errors.append(f"{label}: 2QR mismatch got={len(got_q2)} exp=55")
    if got_q1 != exp_q1:
        errors.append(f"{label}: 1QR mismatch got={len(got_q1)} exp=50")

    # Explicit QA spot checks
    spot = [
        (630, 0, "Chelsea PO"),
        (138156, 2, "Cherno More BUL 2QR"),
        (1822070174, 2, "CSKA 1948 BUL 2QR"),
        (1614, 2, "DAC 1904 SVK 2QR"),
        (1623, 2, "Spartak Trnava SVK 2QR"),
        (1900170241, 2, "FK TransINVEST LTU 2QR (D2 cup winner)"),
        (1218, 3, "FK Zalgiris LTU 1QR"),
        (130865, 3, "GFK Tikves MKD 1QR (cup winner)"),
        (138163, 3, "KF Shkendija MKD 1QR"),
        (5720002, 2, "FC Vaduz LIE 2QR"),
        (71100066, 2, "SC Dnipro-1 UKR 2QR"),
        (433, 2, "HNK Hajduk Split CRO 2QR"),
    ]
    for uid, exp_seed, desc in spot:
        if db_uecl.get(uid) != exp_seed:
            errors.append(f"{label}: spot check FAILED for {desc} ({uid}): got seed={db_uecl.get(uid)}, exp={exp_seed}")

    # Verify excluded non-participants are NOT tagged
    for bad_uid, desc in [(1847040647, "Kauno Zalgiris"), (1847045688, "FC Shkupi"), (1822069955, "CSKA-Sofia"), (1459, "Pogon")]:
        if bad_uid in db_uecl:
            errors.append(f"{label}: non-participant {desc} ({bad_uid}) leaked into UECL")

    return len(got_q1), len(got_q2), len(got_po), errors


def verify_bracket_algebra():
    q1 = 50
    assert q1 % 2 == 0
    q1_w = q1 // 2  # 25
    q2_cp = 12  # 12 UCL Q1 losers
    q2_mp = q1_w + 6 + 55  # 25 + 6 UEL Q1l + 55 direct = 86
    assert q2_cp == 12 and q2_mp == 86 and q2_cp + q2_mp == 98
    q2_cp_w, q2_mp_w = q2_cp // 2, q2_mp // 2  # 6, 43
    q3_cp = q2_cp_w + 2  # 6 + 2 UCL Q1l byes = 8
    q3_mp = q2_mp_w + 9  # 43 + 9 UEL Q2l = 52
    assert q3_cp == 8 and q3_mp == 52 and q3_cp + q3_mp == 60
    q3_cp_w, q3_mp_w = q3_cp // 2, q3_mp // 2  # 4, 26
    po_cp = q3_cp_w + 6  # 4 + 6 UEL Q3 CPl = 10
    po_mp = q3_mp_w + 5 + 7  # 26 + 5 Top-5 + 7 UEL Q3 MPl = 38
    assert po_cp == 10 and po_mp == 38 and po_cp + po_mp == 48
    po_w = (po_cp + po_mp) // 2  # 24
    lp = po_w + 12  # 24 + 12 UEL POl = 36
    assert lp == 36
    stage0_total = 50 + (18 + 55) + 11 + (5 + 13)
    assert stage0_total == 152


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--downloads", default=os.path.expanduser("~/Downloads/FM2006sg"))
    ap.add_argument("--music", default=os.path.expanduser("~/Music/Football Manager 2006/FM2006sg"))
    args = ap.parse_args()

    verify_bracket_algebra()
    print("=== harness_uecl_exact_access_list.py (Wikipedia 2024/25 UECL 110 Direct / 152 Stage 0) ===")
    print("  [PASS] Bracket algebra: 1QR=50(25w) -> 2QR=98(12CP+86MP) -> 3QR=60(8CP+52MP) -> PO=48(10CP+38MP) -> LP=36 | Stage0=152")

    all_errors = []
    for label, db_dir in [
        ("2024_25_dl", os.path.join(args.downloads, "data", "db")),
        ("2024_25_mu", os.path.join(args.music, "data", "db")),
    ]:
        nq1, nq2, npo, errs = audit_uecl_db(label, db_dir)
        all_errors.extend(errs)
        st = "PASS" if not errs else "FAIL"
        print(f"  [{st}] {label:10s}: 1QR={nq1}/50 | 2QR={nq2}/55 | PO={npo}/5 | total={nq1+nq2+npo}/110")

    if all_errors:
        for e in all_errors:
            print("  ERROR:", e)
        print(f"=== RESULT: FAIL ({len(all_errors)} errors) ===")
        return 1
    print("=== RESULT: PASS (Exact 110/110 Wikipedia 2024/25 UECL entrants & rounds verified!) ===")
    return 0


if __name__ == "__main__":
    sys.exit(main())
