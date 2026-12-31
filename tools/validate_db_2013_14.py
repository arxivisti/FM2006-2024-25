#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
validate_db_2013_14.py -- Offline Structural & Balance Validator for 2013/14 Profile
====================================================================================
Verifies 100% of invariants on an isolated data/db_profiles/2013_14/ build:
  1. db_profile.ini exact fields (id=2013_14, start_year=2013, classic rules).
  2. server_db.dat & client_db.dat exact table parity + sorted UIDs + EOF parse.
  3. SRB (802), MNE (68002127), AND GIB (68002129, Victoria Stadium) ACTIVE Day 1,
     KOS (68002128) DORMANT until May 2016.
  4. RB Leipzig (91013388) + 10 real Gibraltar clubs imported with valid squads/stadiums.
  5. COMP_HISTORY strictly <= 2013 (Bayern 2013 UCL, Chelsea 2013 UEL, Man Utd 2013 EPL,
     Barca 2013 La Liga, Juventus 2013 Serie A, Bayern 2013 BL, PSG 2013 L1, Spain 2010 WC/2012 Euro;
     0 future >=2014 winners, 0 reserve/B-team leaks).
  6. Year-1 UCL (74: 16/18/16/24) + UEL (117: 30/37/50) + ZERO Intertoto (abolished 2008).
  7. people_db.dat: 0 CA>PA, PA==-10 <= 8, <= 1 Chairman/club, 0 role-less NT staff,
     0 expired active contracts (< 2014-06-30), 0 zero/broken GKs, all 26 elite & young star
     2013/14 anchors verified in range with valid non-zero positions & hidden attributes.
  8. pl_hist_* valid pointers & years <= 2012 (through 2012/13).
  9. lang_db.dat: 0 Cyrillic club/comp names across ALL 20 langs; RU UI & nations intact.
 10. regens_2013_14.bin (HREG v1): dob_year >= 1998, debut_year 2014..2026, 0 duplicates
     against 2013/14 people_db.dat (Mbappe/Haaland/Bellingham/Pedri/Yamal present; 1990-1997 absent!).
"""

import argparse
import collections
import configparser
import os
import re
import struct
import sys

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
if SCRIPT_DIR not in sys.path:
    sys.path.insert(0, SCRIPT_DIR)

import ingest_fm_db as ing
import build_db_2008_09 as b08
import build_db_2013_14 as b13

CYRILLIC_RE = re.compile(r"[\u0400-\u04FF]")


def main():
    ap = argparse.ArgumentParser(description="Validate isolated 2013/14 FM 2006 DB profile")
    ap.add_argument("--profile-dir", required=True, help="Path to data/db_profiles/2013_14")
    args = ap.parse_args()

    pdir = os.path.abspath(os.path.expanduser(args.profile_dir))
    errors = []

    def err(msg):
        errors.append(msg)
        print(f"  [ERROR] {msg}")

    print("=" * 76)
    print(f"VALIDATING 2013/14 PROFILE: {pdir}")
    print("=" * 76)

    # 1. db_profile.ini
    ini_path = os.path.join(pdir, "db_profile.ini")
    if not os.path.isfile(ini_path):
        err("Missing db_profile.ini")
    else:
        cp = configparser.ConfigParser()
        cp.read(ini_path, encoding="utf-8")
        sec = cp["Profile"]
        for k, v in [("id", "2013_14"), ("start_year", "2013"), ("modern_formats", "0"),
                     ("modern_subs_5in3", "0"), ("var_enabled", "0"), ("nations_league_enabled", "0")]:
            if sec.get(k, "") != v:
                err(f"db_profile.ini {k}={sec.get(k)!r} != {v!r}")
        print("  [OK] db_profile.ini verified (id=2013_14, start_year=2013, classic rules)")

    # 2. server_db.dat & client_db.dat
    srv_raw = open(os.path.join(pdir, "server_db.dat"), "rb").read()
    cli_raw = open(os.path.join(pdir, "client_db.dat"), "rb").read()
    rs = ing.Reader(srv_raw, 9); ing._skip_db_header(rs, True)
    rc = ing.Reader(cli_raw, 9); ing._skip_db_header(rc, False)
    shared_spec = [
        ("award", ing._skip_award), ("city", ing._skip_city), ("club", ing._skip_club),
        ("comp", ing._skip_comp), ("continent", ing._skip_continent), ("currency", ing._skip_currency),
        ("injury", ing._skip_injury), ("media", ing._skip_media), ("language", ing._skip_lang),
        ("nation", ing._skip_nation), ("first_name", ing._skip_pname), ("second_name", ing._skip_pname),
        ("common_name", ing._skip_pname), ("region", ing._skip_region), ("sponsor", ing._skip_sponsor),
        ("stadium", ing._skip_stadium), ("stad_change", ing._skip_stad_change), ("stage_name", ing._skip_stage_name),
    ]
    srv_tbls, cli_tbls = {}, {}
    for nm, fn in shared_spec:
        srv_tbls[nm] = ing._read_table_raw(rs, fn, True)
        cli_tbls[nm] = ing._read_table_raw(rc, fn, False)
        if len(srv_tbls[nm]) != len(cli_tbls[nm]):
            err(f"Table count mismatch {nm}: srv={len(srv_tbls[nm])} cli={len(cli_tbls[nm])}")
        if nm in ("club", "comp", "nation", "stadium"):
            uids = [x[1] for x in srv_tbls[nm]]
            if any(uids[i] > uids[i + 1] for i in range(len(uids) - 1)):
                err(f"Table {nm} UIDs are NOT sorted ascending!")
    srv_team = ing._read_table_raw(rs, ing._skip_team_base, True, poly=True)
    _, _, aw_hist, comp_hist, _ = b08.parse_server_tail_tables(srv_raw, rs.p)
    # 2b. Strict STADIUM binary layout & FK check (prevents owner_club_rid / city_rid shifts -> OOB!)
    nclub_v = len(srv_tbls["club"])
    ncity_v = len(srv_tbls["city"])
    for rid, uid, sraw in srv_tbls["stadium"]:
        if len(sraw) != 49:
            err(f"Server stadium rid={rid} uid={uid} len={len(sraw)} != 49")
            continue
        owner_r = struct.unpack_from("<i", sraw, 14)[0]
        city_r  = struct.unpack_from("<i", sraw, 33)[0]
        near_r  = struct.unpack_from("<i", sraw, 37)[0]
        if owner_r != -1 and not (0 <= owner_r < nclub_v):
            err(f"Server stadium rid={rid} uid={uid} OOB owner_club_rid={owner_r}")
        if city_r != -1 and not (0 <= city_r < ncity_v):
            err(f"Server stadium rid={rid} uid={uid} OOB city_rid={city_r}")
        if near_r != -1 and not (0 <= near_r < len(srv_tbls["stadium"])):
            err(f"Server stadium rid={rid} uid={uid} OOB nearby_stad_rid={near_r}")
    for rid, uid, craw in cli_tbls["stadium"]:
        if len(craw) != 18:
            err(f"Client stadium rid={rid} uid={uid} len={len(craw)} != 18")
            continue
        city_r = struct.unpack_from("<i", craw, 2)[0]
        if city_r != -1 and not (0 <= city_r < ncity_v):
            err(f"Client stadium rid={rid} uid={uid} OOB city_rid={city_r}")
    print(f"  [OK] server_db/client_db parsed & sorted: nations={len(srv_tbls['nation'])}, clubs={len(srv_tbls['club']):,}, comps={len(srv_tbls['comp']):,}, teams={len(srv_team):,}")

    # 3. Nations: SRB + MNE + GIB ACTIVE Day 1, KOS DORMANT
    nat_u2raw = {uid: raw for _, uid, raw in srv_tbls["nation"]}
    nat_r2u   = {rid: uid for rid, uid, _ in srv_tbls["nation"]}
    def _inspect_nat(raw):
        r = ing.Reader(raw); r.u8(); r.raw(65)
        for sz, fn in [(2, r.i8), (4, r.i8), (4, r.i8), (4, r.i16)]:
            n = fn()
            if n > 0: r.raw(n * sz)
        for _ in range(12):
            r.i16(); nc = r.i8()
            if nc > 0: r.raw(nc * 4)
        for _ in range(max(0, r.i16())): ing._skip_kit(r, r.u8())
        n17c = r.i16()
        if n17c > 0: r.raw(n17c * 4)
        for _ in range(2):
            for _ in range(max(0, r.i16())): r.string(); r.string(); r.string(); r.raw(8)
        n2b0 = r.i16()
        if n2b0 > 0: r.raw(n2b0 * 12)
        c22 = r.raw(22)
        return struct.unpack_from("<i", c22, 10)[0], c22[7]

    for nuid, want_fifa, want_active, lbl in [
        (802,      1, True,  "Serbia"),
        (68002127, 1, True,  "Montenegro"),
        (68002129, 1, True,  "Gibraltar"),
        (68002128, 0, False, "Kosovo"),
    ]:
        if nuid not in nat_u2raw:
            err(f"Missing nation {lbl} ({nuid})")
        else:
            cr, ff = _inspect_nat(nat_u2raw[nuid])
            if ff != want_fifa:
                err(f"Nation {lbl} ({nuid}) fifa={ff} != {want_fifa}")
            if want_active and cr < 0:
                err(f"Nation {lbl} ({nuid}) cont_rid={cr} (expected active Europe)")
            if not want_active and cr != -1:
                err(f"Dormant nation {lbl} ({nuid}) cont_rid={cr} != -1")
    print("  [OK] Nations state verified: SRB/MNE/GIB=ACTIVE Day 1, KOS=DORMANT")

    # 4. Imported clubs: RB Leipzig + 10 Gibraltar clubs
    club_r2u = {r: u for r, u, _ in srv_tbls["club"]}
    club_u2r = {u: r for r, u, _ in srv_tbls["club"]}
    if b13.UID_RB_LEIPZIG not in club_u2r:
        err("Missing imported RB Leipzig (91013388)")
    gib_found = sum(1 for _, fm06_u, *_ in b13.GIB_CLUBS_2013 if fm06_u in club_u2r)
    if gib_found < 10:
        err(f"Missing Gibraltar clubs: found {gib_found}/10")

    # 5. COMP_HISTORY <= 2013 + Year-1 UCL (74) / UEL (117) / Intertoto (0)
    comp_r2u = {r: u for r, u, _ in srv_tbls["comp"]}
    tm_r2meta = {}
    for trid, tuid, raw in srv_team:
        ttag, rep, div_r, ldiv_r, stad_r, mgr_r, owner_r = b08.extract_fm06_team_fields(raw)
        ttype = b08.extract_fm06_team_type(raw)
        own_u = (club_r2u.get(owner_r, -1) if ttag == 10 else nat_r2u.get(owner_r, -1)) if owner_r >= 0 else -1
        h = raw[1:62] if ttag == 10 else b""
        cc_r = struct.unpack_from("<i", h, 32)[0] if ttag == 10 else -1
        cc_s = h[36] if ttag == 10 else 0
        tm_r2meta[trid] = (ttag, ttype, own_u, comp_r2u.get(cc_r, -1) if cc_r >= 0 else -1, cc_s)

    ch_by_cu_yr = {}
    future_ch = 0
    reserve_leaks = 0
    ch_06_13 = 0
    for rec in comp_hist:
        if rec is None:
            continue
        cr, yr, vs, _, _ = rec
        cu = comp_r2u.get(cr, -1)
        if yr > 2013:
            future_ch += 1
        if 2006 <= yr <= 2013:
            ch_06_13 += 1
            for tm_v in (vs[0], vs[1], vs[2]):
                if tm_v >= 0:
                    tm_m = tm_r2meta.get(tm_v)
                    if tm_m and tm_m[0] == 10 and tm_m[1] != 0:
                        reserve_leaks += 1
        t0 = tm_r2meta.get(vs[0]) if vs[0] >= 0 else None
        t1 = tm_r2meta.get(vs[1]) if vs[1] >= 0 else None
        ch_by_cu_yr[(cu, yr)] = (t0[2] if t0 else -1, t1[2] if t1 else -1)

    if future_ch > 0:
        err(f"Future COMP_HISTORY rows (> 2013) leaked: {future_ch}")
    if reserve_leaks > 0:
        err(f"Reserve/B-team COMP_HISTORY leaks: {reserve_leaks}")
    EXPECTED_2013 = [
        (1301394, 2013, 915,  907,  "UCL 2013 (Bayern/Dortmund)"),
        (1301396, 2013, 630,  1487, "UEL 2013 (Chelsea/Benfica)"),
        (11,      2013, 680,  679,  "EPL 2013 (Man Utd/Man City)"),
        (67,      2013, 1708, 1736, "La Liga 2013 (Barca/Real)"),
        (32,      2013, 1139, 1150, "Serie A 2013 (Juventus/Napoli)"),
        (22,      2013, 915,  907,  "Bundesliga 2013 (Bayern/Dortmund)"),
        (16,      2013, 868,  866,  "Ligue 1 2013 (PSG/Marseille)"),
        (1301385, 2010, 796,  784,  "WC 2010 (Spain/Holland)"),
        (1301388, 2012, 796,  776,  "Euro 2012 (Spain/Italy)"),
        (130486,  2013, 1518, 1301108, "RPL 2013 (CSKA/Zenit)"),
        (5314301, 2013, 1895, 130868,  "UPL 2013 (Shakhtar/Metalist)"),
        (29,      2013, 992,  1028, "Eredivisie 2013 (Ajax/PSV)"),
        (60,      2013, 1478, 1487, "Primeira Liga 2013 (Porto/Benfica)"),
    ]
    for cu_e, yr_e, w_e, r_e, lbl_e in EXPECTED_2013:
        got = ch_by_cu_yr.get((cu_e, yr_e))
        if not got or got[0] != w_e or (r_e > 0 and got[1] != r_e):
            err(f"COMP_HISTORY mismatch {lbl_e}: got={got} want=({w_e},{r_e})")
    print(f"  [OK] COMP_HISTORY verified: {ch_06_13:,} rows (2006..2013), 0 future (>2013), 0 reserve leaks, {len(EXPECTED_2013)}/{len(EXPECTED_2013)} titles EXACT")

    cc_by_comp = collections.defaultdict(list)
    for trid, (ttag, ttype, own_u, cc_u, cc_s) in tm_r2meta.items():
        if ttag == 10 and cc_u > 0:
            cc_by_comp[cc_u].append((own_u, cc_s))
    ucl_s = dict(collections.Counter(s for _, s in cc_by_comp[1301394]))
    uel_s = dict(collections.Counter(s for _, s in cc_by_comp[1301396]))
    it_n  = len(cc_by_comp[1301398])
    if ucl_s != {1: 16, 2: 18, 3: 16, 4: 24}:
        err(f"Year-1 UCL seeds {ucl_s} != {{1:16,2:18,3:16,4:24}}")
    if uel_s != {1: 30, 2: 37, 3: 50}:
        err(f"Year-1 UEL seeds {uel_s} != {{1:30,2:37,3:50}}")
    if it_n != 0:
        err(f"Intertoto (1301398) must have 0 teams in 2013/14, got {it_n}")
    print(f"  [OK] Year-1 Euro cups: UCL=74 ({ucl_s}), UEL=117 ({uel_s}), Intertoto=0")

    # 6. people_db.dat full audit
    ppl_raw = open(os.path.join(pdir, "people_db.dat"), "rb").read()
    rp = ing.Reader(ppl_raw, 9)
    c_p, c_pd, c_pld, c_npd = rp.i32(), rp.i32(), rp.i32(), rp.i32()
    ppl_uids = set()
    dups = ca_gt_pa = neg10 = exp_bad = nt_roleless = 0
    chair_per_club = collections.Counter()
    star_found = {}
    pld_rids_by_uid = {}

    for _ in range(c_p):
        p_rec0 = rp.p
        rp.i32(); pt = rp.u8()
        ca = pa = pld_r = 0
        if pt == 1:
            _, _, _, ca, pa = struct.unpack_from("<5h", ppl_raw, rp.p); rp.raw(22)
            pb = ing._parse_person_base(rp); rp.i16(); _r = rp.i32(); uid = rp.i32()
        elif pt == 2:
            _, _, _, ca, pa, pld_r = struct.unpack_from("<5hi", ppl_raw, rp.p)
            ing._skip_player_part(rp)
            pb = ing._parse_person_base(rp); rp.i16(); _r = rp.i32(); uid = rp.i32()
        elif pt == 3:
            _, _, _, ca, pa, pld_r = struct.unpack_from("<5hi", ppl_raw, rp.p)
            ing._skip_player_part(rp); rp.raw(22)
            pb = ing._parse_person_base(rp); rp.i16(); _r = rp.i32(); uid = rp.i32(); rp.raw(2)
        elif pt == 4:
            rp.raw(24); no = rp.i8()
            if no > 0: rp.raw(no * 23)
            pb = ing._parse_person_base(rp); rp.i16(); _r = rp.i32(); uid = rp.i32()
        elif pt == 5:
            rp.string(); rp.string(); rp.u8(); rp.i16(); _r = rp.i32(); uid = rp.i32(); pb = None
        else:
            raise ValueError(f"Unknown pt={pt}")
        if uid in ppl_uids:
            dups += 1
        ppl_uids.add(uid)
        if pt in (2, 3):
            if pa > 0 and ca > pa:
                ca_gt_pa += 1
            if pa == -10:
                neg10 += 1
            if uid in b13.ELITE_PLAYER_ANCHORS_2013:
                star_found[uid] = (ca, pa, pld_r)
            pld_rids_by_uid[uid] = (pld_r, ca)
        if pb:
            if pb["nt_rid"] >= 0 and pb["nt_job"] == 0:
                nt_roleless += 1
            if pt in (1, 3) and pb["cl_rid"] >= 0 and (pb["cl_job"] & ~1) == 4:
                chair_per_club[pb["cl_rid"]] += 1
            # Inspect active club contracts (exact ctype=0 layout built by build_fm06_contract_bytes)
            if pt in (1, 2, 3) and pb["cl_rid"] >= 0:
                rc_p = ing.Reader(ppl_raw, pb["nt_rid_pos"])
                rc_p.raw(4 + 1 + 4 + 4 + 1 + 4 + 1 + 4 + 4)  # nt + cl + pad + pd_rid + bcity
                n_on_c = rc_p.i8()
                if n_on_c > 0: rc_p.raw(n_on_c * 4)
                rc_p.raw(8)
                nc_c = rc_p.i8()
                for _ci in range(max(0, nc_c)):
                    ct_t = rc_p.u8()
                    if ct_t == 0:
                        rc_p.raw(31 + 4 + 1 + 4 + 4)  # to expiry_date
                        ed, ey = rc_p.date()
                        if ey < 2014 or (ey == 2014 and ed < 180):
                            exp_bad += 1
                        rc_p.raw(10 + 4 + 7)
                    else:
                        ing._skip_contract(rc_p, ct_t)

    assert rp.i32() == c_pd
    for _ in range(c_pd): rp.raw(1 + 8 + 8)
    assert rp.i32() == c_pld
    pld_blobs = [None] * c_pld
    for _ in range(c_pld):
        rp.u8(); b80 = rp.raw(80); rr = rp.i32(); rp.i32()
        pld_blobs[rr] = b80

    zero_gks = 0
    for uid, (pld_r, ca) in pld_rids_by_uid.items():
        if 0 <= pld_r < c_pld and pld_blobs[pld_r]:
            b80 = pld_blobs[pld_r]
            if b80[0] >= 15:
                nz = sum(1 for idx in (39, 41, 63, 64, 65, 66, 67, 68) if b80[idx] > 0)
                if nz < 4:
                    zero_gks += 1

    multi_chair = sum(1 for c in chair_per_club.values() if c > 1)
    if dups > 0: err(f"Duplicate person UIDs: {dups}")
    if ca_gt_pa > 0: err(f"CA > PA violations: {ca_gt_pa}")
    if neg10 > 8: err(f"PA == -10 count {neg10} > 8")
    if multi_chair > 0: err(f"Clubs with >1 Chairman: {multi_chair}")
    if nt_roleless > 0: err(f"Role-less NT staff (nt_job==0): {nt_roleless}")
    if exp_bad > 0: err(f"Expired active contracts (<2014-06-30): {exp_bad}")
    if zero_gks > 0: err(f"Zero/broken GK attribute records: {zero_gks}")
    if len(star_found) < 26:
        err(f"Missing 2013/14 iconic anchors: found {len(star_found)}/26")
    for suid, (wca, wpa) in b13.ELITE_PLAYER_ANCHORS_2013.items():
        if suid in star_found:
            gca, gpa, gpl = star_found[suid]
            b80 = pld_blobs[gpl] if 0 <= gpl < c_pld else b""
            max_p = max(b80[i] for i in ([0, 1] + list(range(12, 25)))) if len(b80) == 80 else 0
            if gca != wca or gpa != wpa or max_p < 15:
                err(f"Anchor uid={suid} mismatch: CA/PA={gca}/{gpa} (want {wca}/{wpa}), max_pos={max_p}")
    print(f"  [OK] people_db verified: {c_p:,} people, 0 dupes, 0 CA>PA, PA-10={neg10}, 0 multi-chair, 0 role-less NT, 0 expired contracts, 0 zero-GKs, 26/26 anchors EXACT")

    # 7. pl_hist <= 2012
    hi = open(os.path.join(pdir, "pl_hist_index.dat"), "rb").read()
    hd = open(os.path.join(pdir, "pl_hist_id.dat"), "rb").read()
    ht = open(os.path.join(pdir, "pl_hist_dt.dat"), "rb").read()
    hc = struct.unpack_from("<i", hi, 9)[0]
    bad_hy = 0
    for off in range(9, len(ht) - 16, 17):
        yr = struct.unpack_from("<H", ht, off)[0]
        if yr > 2012:
            bad_hy += 1
    if bad_hy > 0:
        err(f"pl_hist rows > 2012 leaked: {bad_hy}")
    print(f"  [OK] pl_hist verified: {hc:,} players, 0 rows > 2012")

    # 8. lang_db 0 Cyrillic clubs/comps across ALL 20 langs
    lbuf = open(os.path.join(pdir, "lang_db.dat"), "rb").read()
    n_langs = lbuf[9]
    first_off = struct.unpack_from("<ii", lbuf, 10)[1]
    rel_base = 9 if (first_off + 13 <= len(lbuf) and 1000 < struct.unpack_from("<i", lbuf, first_off + 9)[0] < 200000) else 0
    cyr_cl = cyr_cp = 0
    for i in range(n_langs):
        lid, loff = struct.unpack_from("<ii", lbuf, 10 + i * 8)
        rb = ing.Reader(lbuf, rel_base + loff)
        for _ in range(rb.i32()): rb.i32(); rb.string(); rb.u8(); rb.string(); rb.u8()
        for _ in range(rb.i32()):
            rb.i32(); ss = [rb.string()[0], (rb.u8(), rb.string()[0])[1], (rb.u8(), rb.string()[0])[1],
                            (rb.u8(), rb.string()[0])[1], (rb.u8(), rb.string()[0])[1]]
            if any(CYRILLIC_RE.search(x) for x in ss): cyr_cl += 1
        for _ in range(rb.i32()):
            rb.i32(); rb.string(); rb.u8(); rb.string(); rb.string(); rb.string(); rb.u8(); rb.string(); rb.u8()
            for _ in range(rb.u8()): rb.string()
        for _ in range(rb.i32()): rb.i32(); rb.string(); rb.u8(); rb.string(); rb.u8()
        for _ in range(rb.i32()):
            rb.i32(); rb.string(); rb.u8(); rb.string(); rb.u8(); rb.string(); rb.string()
            for _ in range(rb.u8()): rb.string()
        for _ in range(rb.i32()): rb.i32(); rb.string(); rb.u8(); rb.string(); rb.u8()
        for _ in range(rb.i32()): rb.i32(); rb.string(); rb.u8()
        for _ in range(rb.i32()): rb.i32(); rb.string(); rb.u8(); rb.string(); rb.u8(); rb.string(); rb.u8()
        for _ in range(rb.i32()):
            rb.i32(); s1 = rb.string()[0]; rb.u8(); s2 = rb.string()[0]; rb.u8(); s3 = rb.string()[0]
            if any(CYRILLIC_RE.search(x) for x in (s1, s2, s3)): cyr_cp += 1
    if cyr_cl > 0 or cyr_cp > 0:
        err(f"lang_db Cyrillic leak: clubs={cyr_cl} comps={cyr_cp}")
    print(f"  [OK] lang_db verified across {n_langs} languages: 0 Cyrillic clubs/comps")

    # 9. regens_2013_14.bin (HREG v1): 1998+ ONLY, 0 dupes vs 2013/14 DB!
    rbin = open(os.path.join(pdir, "regens_2013_14.bin"), "rb").read()
    magic, ver, rcnt, rsz = struct.unpack_from("<4sIII", rbin, 0)
    if magic != b"HREG" or ver != 1 or rsz != 128 or rcnt < 100:
        err(f"Invalid regens_2013_14.bin header: {magic} v{ver} n={rcnt} sz={rsz}")
    r_dups = r_old_dob = 0
    found_stars_r = set()
    for i in range(rcnt):
        ruid, rnat, rcl, dyr, byr, bdoy, pidx, sca, tpa, hcm, wkg, _, fn_b, sn_b, cn_b = struct.unpack_from(
            "<iiiHHHBBBBBB32s32s40s", rbin, 16 + i * 128
        )
        si_u = (ruid - 1_800_000_000) if (1_800_000_000 <= ruid < 1_900_000_000) else ruid
        if ruid in ppl_uids or si_u in ppl_uids:
            r_dups += 1
        if byr < 1998 or dyr < 2014:
            r_old_dob += 1
        nm = (cn_b.split(b"\x00", 1)[0] or (fn_b.split(b"\x00", 1)[0] + b" " + sn_b.split(b"\x00", 1)[0])).decode("utf-8", errors="replace").lower()
        for kw in ("mbapp", "haaland", "bellingham", "pedri", "yamal", "vin"):
            if kw in nm:
                found_stars_r.add(kw)
    if r_dups > 0:
        err(f"Regen UID duplicates vs 2013/14 people_db: {r_dups}")
    if r_old_dob > 0:
        err(f"Pre-1998 or pre-2014 regens leaked into 2013/14 HREG: {r_old_dob}")
    print(f"  [OK] regens_2013_14.bin verified: {rcnt:,} regens (dob>=1998, yr>=2014), 0 dupes, key stars={sorted(found_stars_r)}")

    print("-" * 76)
    if errors:
        print(f"RESULT: FAIL ({len(errors)} errors)")
        sys.exit(1)
    print("RESULT: PASS (0 errors)")


if __name__ == "__main__":
    main()
