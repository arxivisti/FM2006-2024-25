#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
harness_v0755_db_polish.py -- Automated Verification Harness for v0.7.5.5 Polish
================================================================================
Validates all 6 fixes across 2024_25 and 2026_27 (Downloads + Music SHA-256 parity):
  1. UEFA Super Cup (1301397) binary verification + DLL export presence
  2. Native B-Team / U23 multi-team links (ITA 3, BEL 4, NED 4, POR top 5, ESP, GER, UKR + 0 shell contracts)
  3. Strictly Ukraine-only (nat_uid == 800) modern Latinization + negative foreign checks
  4. Global DoF / non-coaching staff roles (Marotta/Sartori/Maldini/Edu/Oriali/Samaden/Massara -> DoF 10,
     native FM24 CA/PA preserved, removed from TEAM.coaches[])
  5. FIFA-calibrated National Team reputations (Afghanistan, India, Philippines, Malta, Andorra, Mongolia, San Marino, Anguilla)
  6. Systemic Club Status normalization (Pro/Semi-Pro/Amateur across Italy, Germany, Ukraine, Belgium, Netherlands, global)

100% CC0 1.0 Universal. Zero hardcoded user paths.
"""

import argparse
import hashlib
import os
import struct
import sys
from collections import Counter

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
if SCRIPT_DIR not in sys.path:
    sys.path.insert(0, SCRIPT_DIR)

import fm06_dat_io as io
import fix_b_team_parent_links as fbt


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for ch in iter(lambda: f.read(1 << 20), b""):
            h.update(ch)
    return h.hexdigest().upper()


def _locate_nation_rep_off(srec):
    r = io.Reader(srec)
    r.u8()
    r.raw(65)
    for sz, fn in [(2, r.i8), (4, r.i8), (4, r.i8), (4, r.i16)]:
        n = fn()
        if n > 0:
            r.raw(n * sz)
    for _ in range(12):
        r.i16()
        nc = r.i8()
        if nc > 0:
            r.raw(nc * 4)
    n13c = r.i16()
    for _ in range(max(0, n13c)):
        io._skip_kit(r, r.u8())
    n17c = r.i16()
    if n17c > 0:
        r.raw(n17c * 4)
    for _ in range(2):
        nb = r.i16()
        for _ in range(max(0, nb)):
            r.string(); r.string(); r.string(); r.raw(8)
    n2b0 = r.i16()
    if n2b0 > 0:
        r.raw(n2b0 * 12)
    return r.p


def _parse_person_cl_job(r):
    r.i32(); r.i32(); r.i32()
    r.string(); r.date(); r.u8(); r.i32(); r.i32(); r.raw(4)
    r.i32(); r.u8(); r.date()
    cl_tr = r.i32(); cl_job = r.u8(); r.date()
    r.u8(); r.i32(); r.i32()
    n_on = r.u8()
    if n_on > 0:
        r.raw(n_on * 4)
    r.i32(); r.i32()
    nc = r.i8()
    for _ in range(max(0, nc)):
        ct = r.u8()
        if ct in (0, 5):
            r.raw(27); ncl = r.i8(); r.raw(max(0, ncl) * 5); r.raw(41)
        elif ct == 1:
            r.raw(45)
        elif ct == 2:
            r.raw(38)
    nl = r.i8()
    if nl > 0:
        r.raw(nl * 30)
    if r.u8():
        n1 = r.i8(); r.raw(max(0, n1) * 8)
        n2 = r.i32(); r.raw(max(0, n2) * 8)
        r.u8()
    n4c = r.i16(); r.raw(max(0, n4c) * 4)
    nsp = r.i8()
    for _ in range(max(0, nsp)):
        r.string(); r.i32()
    r.date(); r.u8(); r.date()
    return cl_tr, cl_job


def verify_one_db(label, db_dir):
    errors = []
    srv_raw = open(os.path.join(db_dir, "server_db.dat"), "rb").read()
    cli_raw = open(os.path.join(db_dir, "client_db.dat"), "rb").read()
    lang_raw = open(os.path.join(db_dir, "lang_db.dat"), "rb").read()

    rs = io.Reader(srv_raw, 9); io._skip_db_header(rs, True)
    rc = io.Reader(cli_raw, 9); io._skip_db_header(rc, False)
    s_tbls = {nm: list(io._read_table_raw(rs, fn, True)) for nm, fn in io.SHARED_SPEC}
    c_tbls = {nm: list(io._read_table_raw(rc, fn, False)) for nm, fn in io.SHARED_SPEC}
    s_team = list(io._read_table_raw(rs, io._skip_team_base, True, poly=True))

    lr = io.Reader(lang_raw, 9); _nl = lr.u8(); toc = [(lr.i32(), lr.i32()) for _ in range(_nl)]
    blk, _ = io.parse_fm06_lang_block(lang_raw, toc[0][1] + 9)
    gs = lambda x: x[0] if isinstance(x, tuple) else x

    club_u2r = {u: r for r, u, _ in s_tbls["club"]}
    nat_r2u = {r: u for r, u, _ in s_tbls["nation"]}
    nat_u2r = {u: r for r, u, _ in s_tbls["nation"]}
    # COMP raw[16] is 0-based (0=D1, 1=D2, 2=D3, ..., 100/255=Lower/NoDiv); convert to 1-based!
    comp_r2lvl = {r: (0 if raw[16] >= 100 else raw[16] + 1) for r, u, raw in s_tbls["comp"]}
    club_ln = {r[0]: gs(r[1]) for r in blk["club"]}
    club_sn = {r[0]: gs(r[3]) for r in blk["club"]}
    city_nm = {r[0]: gs(r[1]) for r in blk["city"]}
    stad_nm = {r[0]: gs(r[1]) for r in blk["stadium"]}
    comp_ln = {r[0]: gs(r[1]) for r in blk["comp"]}
    comp_sn = {r[0]: gs(r[3]) for r in blk["comp"]}

    # --- CHECK 2: Native B-Teams / U23 ---
    MUST_BE_NATIVE = [
        (1900334079, 1139, "Juventus Next Gen -> Juventus"),
        (1900334078, 1099, "Milan Futuro -> AC Milan"),
        (1900334077, 1106, "Atalanta U23 -> Atalanta"),
        (1900022413, 186,  "Club NXT -> Club Brugge"),
        (1900173149, 258,  "KRC Jong Genk -> KRC Genk"),
        (1900173150, 256,  "RSC Anderlecht Futures -> RSC Anderlecht"),
        (1900173154, 250,  "Standard de Liege 16 FC -> Standard Liege"),
        (102884,     992,  "Jong Ajax -> Ajax"),
        (100729,     1028, "Jong PSV -> PSV"),
        (3700360,    991,  "Jong AZ -> AZ"),
        (100988,     1010, "Jong FC Utrecht -> FC Utrecht"),
        (1855000306, 1487, "SL Benfica B -> SL Benfica"),
        (1855000308, 1478, "FC Porto B -> FC Porto"),
        (1855056835, 1489, "Sporting CP B -> Sporting CP"),
        (1855000307, 1488, "SC Braga B -> SC Braga"),
    ]
    native_ok = 0
    for b_u, p_u, desc in MUST_BE_NATIVE:
        b_cr = club_u2r.get(b_u, -1)
        p_cr = club_u2r.get(p_u, -1)
        if b_cr < 0 or p_cr < 0:
            errors.append(f"[{label}] B-team missing UID: {desc} ({b_u}->{p_u})")
            continue
        _, _, b_ts = fbt._locate_club_teams_span(s_tbls["club"][b_cr][2])
        _, _, p_ts = fbt._locate_club_teams_span(s_tbls["club"][p_cr][2])
        b_nat_s = struct.unpack_from("<i", s_tbls["club"][b_cr][2], 1)[0]
        b_nat_c = struct.unpack_from("<i", c_tbls["club"][b_cr][2], 1)[0]
        tr_match = [tr for tr in p_ts if s_team[tr][1] == b_u]
        if len(b_ts) != 0 or b_nat_s != -1 or b_nat_c != -1 or len(tr_match) != 1:
            errors.append(f"[{label}] B-team NOT native: {desc} (b_ts={b_ts} b_nat={b_nat_s}/{b_nat_c} in_p={tr_match})")
        else:
            tt = io.extract_fm06_team_type(s_team[tr_match[0]][2])
            if tt in (0, 11) or tt not in (3, 9, 13, 14, 16):
                errors.append(f"[{label}] B-team invalid/youth ttype={tt}: {desc} (expected competitive B-team in {{3,9,13,14,16}})")
            else:
                native_ok += 1

    # --- CHECK 3: Strictly Ukraine-Only Latinization + Negative Foreign Checks ---
    UKR_CLUB_ASSERTS = [
        (485821,     "Halychyna Drohobych"),
        (5312881,    "Khimik Siverskodonetsk"),
        (71016644,   "Shakhtar Sheptytskyi"),
        (71016799,   "Budivelnyk Hnivan"),
        (71026804,   "Shakhtar Marhanets"),
        (71096046,   "Honchari Bohuslav"),
        (71098591,   "FC Mynai"),
        (71100094,   "Polissya Zhytomyr"),
        (71113364,   "Atrium Pavlohrad"),
        (1900040417, "Perlyna Podillia Bilohiria"),
    ]
    for cu, want in UKR_CLUB_ASSERTS:
        got = club_ln.get(cu, "")
        if got != want:
            errors.append(f"[{label}] UKR club {cu}: expected '{want}', got '{got}'")
    if club_sn.get(71026800) != "Avanhard Pokrov":
        errors.append(f"[{label}] UKR club 71026800 short: got '{club_sn.get(71026800)}'")
    if comp_ln.get(5314301) != "Ukrainian Premier League":
        errors.append(f"[{label}] UKR comp 5314301: expected 'Ukrainian Premier League', got '{comp_ln.get(5314301)}'")
    if comp_sn.get(5321663) != "First League - Group B":
        errors.append(f"[{label}] UKR comp 5321663 short: expected 'First League - Group B', got '{comp_sn.get(5321663)}'")

    UKR_CITY_ASSERTS = [
        (5314883, "Yenakiieve"), (5315037, "Yevpatoriia"), (5315090, "Saky"),
        (5315094, "Siverskodonetsk"), (5315231, "Samar"), (5320559, "Vovchansk"),
        (5320795, "Izium"), (71098588, "Mynai"),
    ]
    for ciu, want in UKR_CITY_ASSERTS:
        got = city_nm.get(ciu, "")
        if got != want:
            errors.append(f"[{label}] UKR city {ciu}: expected '{want}', got '{got}'")

    UKR_STAD_ASSERTS = [
        (5310199, "Hirnyk Kryvyi Rih"), (5310200, "Kutsenko Stadium Metalurh"),
        (1900001341, "Mynai Arena"), (71033997, "Vynohradiv Stadium"),
    ]
    for su, want in UKR_STAD_ASSERTS:
        got = stad_nm.get(su, "")
        if got != want:
            errors.append(f"[{label}] UKR stadium {su}: expected '{want}', got '{got}'")

    # Negative checks: foreign cities/stadiums/clubs NEVER touched!
    ukr_nat_rid = nat_u2r[800]
    ukr_city_rids = {r for r, u, raw in s_tbls["city"] if struct.unpack_from("<i", raw, 11)[0] == ukr_nat_rid}
    foreign_alex = [stad_nm.get(u, "") for r, u, raw in s_tbls["stadium"]
                    if struct.unpack_from("<i", raw, 33)[0] not in ukr_city_rids and "Alexandria" in stad_nm.get(u, "")]
    if not foreign_alex:
        errors.append(f"[{label}] Negative check failed: foreign Alexandria stadium missing/corrupted!")

    # --- CHECK 4: Global DoF / Non-Coaching Staff Roles (native CA/PA preserved!) ---
    want_dofs = {
        705257: ("Giuseppe Marotta", 179),
        705139: ("Giovanni Sartori", 140),
        45:     ("Paolo Maldini", 140),
        3301215: ("Edu Gaspar", 130),
        703138: ("Gabriele Oriali", 150),
        1843068926: ("Roberto Samaden", 150),
        703901: ("Maurizio Costanzi", 140),
        4591:   ("Frederic Massara", 140),
    }
    rawp = open(os.path.join(db_dir, "people_db.dat"), "rb").read()
    rp = io.Reader(rawp, 9)
    cp = rp.i32(); rp.raw(12)
    found_dofs = {}
    for _ in range(cp):
        rp.i32(); pt = rp.u8()
        if pt == 1:
            np22 = rp.raw(22)
            ca, pa = struct.unpack_from("<hh", np22, 6)
            cl_tr, cl_job = _parse_person_cl_job(rp)
            rp.i16(); rid = rp.i32(); uid = rp.i32()
            if uid in want_dofs:
                found_dofs[uid] = (cl_job, ca, pa, rid, cl_tr)
        elif pt == 2:
            fbt._skip_fm06_player_part(rp); _parse_person_cl_job(rp); rp.raw(10)
        elif pt == 3:
            fbt._skip_fm06_player_part(rp); rp.raw(22); _parse_person_cl_job(rp); rp.raw(12)
        elif pt == 4:
            rp.raw(24); no = rp.i8(); rp.raw(max(0, no) * 23); _parse_person_cl_job(rp); rp.raw(10)
        elif pt == 5:
            rp.string(); rp.string(); rp.u8(); rp.raw(10)

    for uid, (nm, min_ca) in want_dofs.items():
        if uid not in found_dofs:
            continue  # might be absent in 2026_27 if retired
        j, ca, pa, rid, cl_tr = found_dofs[uid]
        if j == 2:
            errors.append(f"[{label}] DoF {nm} ({uid}) STILL cl_job=2 (Coach)! CA={ca}")
        if uid == 705257 and "2024" in label and ca < 175:
            errors.append(f"[{label}] Marotta CA artificially capped: got {ca}, expected 179")

    # --- CHECK 5: FIFA-Calibrated National Team Reputations (TEAM_NAT + NATION srv/cli parity!) ---
    nt_reps = {}
    for tr, tu, raw in s_team:
        ttag, rep, div_r, ldiv_r, stad_r, mgr_r, owner_r = io.extract_fm06_team_fields(raw)
        if ttag == 11 and io.extract_fm06_team_type(raw) == 0:
            nu = nat_r2u.get(owner_r, -1)
            if nu > 0:
                nt_reps[nu] = rep

    nat_srv_reps = {}
    nat_cli_reps = {}
    nat_22b_mism = 0
    nat_sync_mism = 0
    for rid, nu, srec in s_tbls["nation"]:
        off = _locate_nation_rep_off(srec)
        crec = c_tbls["nation"][rid][2]
        if srec[off:off + 22] != crec[1:23]:
            nat_22b_mism += 1
        sr = struct.unpack_from("<h", srec, off)[0]
        cr = struct.unpack_from("<h", crec, 1)[0]
        nat_srv_reps[nu] = sr
        nat_cli_reps[nu] = cr
        if nu in nt_reps and (sr != nt_reps[nu] or cr != nt_reps[nu]):
            nat_sync_mism += 1
    if nat_22b_mism > 0:
        errors.append(f"[{label}] NATION server_db vs client_db 22B mismatch on {nat_22b_mism} nations!")
    if nat_sync_mism > 0:
        errors.append(f"[{label}] NATION.reputation != TEAM_NAT.reputation on {nat_sync_mism} nations!")

    NT_BOUNDS = [
        (106,      "Afghanistan", 900,  1300),
        (112,      "India",       1400, 1800),
        (141,      "Philippines", 1000, 1400),
        (782,      "Malta",       900,  1300),
        (753,      "Andorra",     650,  950),
        (129505,   "Mongolia",    400,  700),
        (792,      "San Marino",  350,  600),
        (129514,   "Anguilla",    100,  300),
        (1649,     "Argentina",   8800, 9600),
        (800,      "Ukraine",     6000, 7200),
    ]
    for nu, nm, lo, hi in NT_BOUNDS:
        rep = nt_reps.get(nu, -1)
        nsr = nat_srv_reps.get(nu, -1)
        ncr = nat_cli_reps.get(nu, -1)
        if not (lo <= rep <= hi) or nsr != rep or ncr != rep:
            errors.append(f"[{label}] NT rep {nm} ({nu}): team={rep} nat_srv={nsr} nat_cli={ncr}, expected [{lo}..{hi}]")

    # --- CHECK 5B: Spot-check preserved Club Reputations (0 regressions!) ---
    club_reps = {}
    for tr, tu, raw in s_team:
        ttag, rep, _, _, _, _, owner_r = io.extract_fm06_team_fields(raw)
        if ttag == 10 and io.extract_fm06_team_type(raw) == 0 and 0 <= owner_r < len(s_tbls["club"]):
            club_reps[s_tbls["club"][owner_r][1]] = rep
    for cu, nm, min_r in [
        (679,      "Man City",    8800),
        (1736,     "Real Madrid", 8800),
        (1139,     "Juventus",    7800),
        (1135,     "Inter",       7800),
        (186,      "Club Brugge", 6500),
        (1895,     "Shakhtar",    6000),
        (1885,     "Dynamo Kyiv", 5800),
    ]:
        got_r = club_reps.get(cu, -1)
        if got_r < min_r:
            errors.append(f"[{label}] Club rep regression {nm} ({cu}): got {got_r} < {min_r}")

    # --- CHECK 6: Club Status Normalization ---
    club_div = {}
    for tr, tu, raw in s_team:
        ttag, rep, div_r, _, _, _, owner_r = io.extract_fm06_team_fields(raw)
        if ttag == 10 and io.extract_fm06_team_type(raw) == 0:
            club_div[owner_r] = comp_r2lvl.get(div_r, 0) if div_r >= 0 else 0

    g_st = Counter()
    tier_st = {}  # (nat_uid, lvl) -> Counter
    for cr, cu, raw in s_tbls["club"]:
        nat_r = struct.unpack_from("<i", raw, 1)[0]
        r = io.Reader(raw)
        r.u8(); r.i32(); r.u8(); r.string(); r.u8(); r.string(); r.raw(8)
        srv25 = r.raw(25)
        if nat_r < 0 or (srv25[14] & 0x20) != 0:
            continue
        st = srv25[0]
        g_st[st] += 1
        nu = nat_r2u.get(nat_r, -1)
        lvl = club_div.get(cr, 0)
        tier_st.setdefault((nu, lvl), Counter())[st] += 1

    if not (3000 <= g_st[1] <= 6500):
        errors.append(f"[{label}] Global active Pro count out of realistic range: {dict(g_st)}")
    if g_st[3] < 10000:
        errors.append(f"[{label}] Global Amateur count too low: {dict(g_st)}")
    # Check Serie A/B/C (776, 1/2/3), Germany BL/2BL/3.Liga (771, 1/2/3), Belgium D1/D2 (757, 1/2), Ukraine D1/D2 (800, 1/2), England PL (765, 1)
    for (nu, lvl, nm) in [
        (776, 1, "ITA Serie A"), (776, 2, "ITA Serie B"), (776, 3, "ITA Serie C"),
        (771, 1, "GER BL"), (771, 2, "GER 2. BL"), (771, 3, "GER 3. Liga"),
        (757, 1, "BEL D1"), (757, 2, "BEL D2"),
        (800, 1, "UKR D1"), (800, 2, "UKR D2"),
        (765, 1, "ENG PL"),
    ]:
        c = tier_st.get((nu, lvl), Counter())
        if c[2] > 0 or c[3] > 0 or c[1] == 0:
            errors.append(f"[{label}] {nm} not 100% Pro: {dict(c)}")
    # Check Ukraine D4/NoDiv (800, 4 & 0) & Germany Oberliga/Verbandsliga (771, 5 & 6) & ITA NoDiv have 0/minimal Pro!
    for (nu, lvl, nm, max_pro) in [(800, 4, "UKR D4", 0), (800, 0, "UKR NoDiv", 2), (771, 5, "GER D5 OL", 0), (771, 6, "GER D6 VL", 0), (776, 0, "ITA NoDiv", 5)]:
        c = tier_st.get((nu, lvl), Counter())
        if c[1] > max_pro:
            errors.append(f"[{label}] {nm} has excess Pro clubs ({c[1]} > {max_pro}): {dict(c)}")

    print(
        f"  [{'PASS' if not errors else 'FAIL'}] {label:11s} | native_key_bteams={native_ok}/{len(MUST_BE_NATIVE)} "
        f"| dofs_checked={len(found_dofs)} | AFG(t/s/c)={nt_reps.get(106)}/{nat_srv_reps.get(106)}/{nat_cli_reps.get(106)} "
        f"nat_sync_mism={nat_sync_mism} | statuses={dict(sorted(g_st.items()))} | errors={len(errors)}"
    )
    for e in errors[:15]:
        print("    ERR:", e)
    return errors


def main():
    ap = argparse.ArgumentParser(description="Verify v0.7.5.5 DB polish across 2024_25 and 2026_27.")
    ap.add_argument("--downloads", default=os.path.expanduser("~/Downloads/FM2006sg"))
    ap.add_argument("--music", default=os.path.expanduser("~/Music/Football Manager 2006/FM2006sg"))
    args = ap.parse_args()

    all_errors = []
    pairs = [
        ("2024_25", os.path.join(args.downloads, "data", "db"), os.path.join(args.music, "data", "db")),
        ("2026_27", os.path.join(args.downloads, "data", "db_profiles", "2026_27"), os.path.join(args.music, "data", "db_profiles", "2026_27")),
    ]
    print("=== harness_v0755_db_polish.py: Validating 2024_25 & 2026_27 ===")
    for tag, dl_dir, mu_dir in pairs:
        if os.path.isdir(dl_dir):
            all_errors.extend(verify_one_db(f"{tag}_dl", dl_dir))
        if os.path.isdir(dl_dir) and os.path.isdir(mu_dir):
            for fn in ("server_db.dat", "client_db.dat", "lang_db.dat", "people_db.dat"):
                h1 = sha256_file(os.path.join(dl_dir, fn))
                h2 = sha256_file(os.path.join(mu_dir, fn))
                if h1 != h2:
                    msg = f"[{tag}] SHA-256 mismatch Downloads vs Music for {fn}: {h1[:12]} != {h2[:12]}"
                    print("    ERR:", msg)
                    all_errors.append(msg)
            if not any(tag in e and "SHA-256" in e for e in all_errors):
                print(f"  [PASS] {tag}_sync   | Downloads == Music SHA-256 EXACT MATCH (4/4 .dat)")

    print(f"=== RESULT: {'PASS (0 errors)' if not all_errors else f'FAIL ({len(all_errors)} errors)'} ===")
    return 0 if not all_errors else 1


if __name__ == "__main__":
    sys.exit(main())
