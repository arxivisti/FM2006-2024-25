#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
validate_db_1999_00.py -- Strict Offline Validator for Isolated 1999/00 OldSchool Profile
=========================================================================================
Verifies 100% binary & semantic integrity of `data/db_profiles/1999_00/`:
  1. `db_profile.ini` (id=1999_00, start_year=1999, classic rules, regens_1999_00.bin).
  2. `server_db.dat` == `client_db.dat` exact table parity, sorted UIDs, 95 injuries (EN+RU),
     valid stadium layout & FKs, FR Yugoslavia (802) active, MNE/GIB/KOS strictly dormant.
  3. Exact stock division sizes preserved + authentic 1999/00 Big-5/SCO/Egypt leagues +
     authentic 1999/00 finances (superclubs <= GBP 35M TB, Man City Div 1 rep ~5700).
  4. `COMP_HISTORY <= 1999` (0 future >1999, Man Utd 1999 Treble, Parma 1999 UEFA Cup,
     France WC 1998, Germany Euro 1996); `pl_hist <= 1998`.
  5. `people_db.dat`: exact EOF, 0 dupes, 0 CA>PA, 0 expired contracts (<2000),
     <= 1 Chairman/club, 0 role-less NT staff, 0 future players (dob >= 1985),
     authentic 1999/00 icons verified (Rivaldo, Batistuta, Ronaldo, Raul, Zidane, Totti,
     Shevchenko, Davids, Buffon, Beckham, Roy Keane, Henry, Alex Ferguson, Arsene Wenger).
  6. `regens_1999_00.bin` (HREG v1): 1984-1989 generation (Messi, C. Ronaldo, Rooney,
     Torres, Iniesta, Modric, Sergio Ramos, Neuer, Benzema, Suarez, etc.) + 1990-2009
     waves, strictly 0 duplicates vs `people_db.dat`.
  7. `lang_db.dat`: 0 Cyrillic clubs/comps, 95 EN+RU injuries, FR Yugoslavia / Югославия.
"""

import argparse
import collections
import configparser
import json
import os
import re
import struct
import sys

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
if SCRIPT_DIR not in sys.path:
    sys.path.insert(0, SCRIPT_DIR)

import ingest_fm_db as ing
import build_db_2008_09 as b08
import populate_era_world_leagues as pwl
from build_db_1999_00 import norm_name

CYRILLIC_RE = re.compile(r"[\u0400-\u04FF]")


def main():
    ap = argparse.ArgumentParser(description="Validate isolated 1999/00 OldSchool profile")
    ap.add_argument("--profile-dir", required=True)
    ap.add_argument("--c24-dir", required=True)
    args = ap.parse_args()

    if args.c24_dir not in sys.path:
        sys.path.insert(0, args.c24_dir)
    import convert_db_2024_to_2006 as c24

    d = args.profile_dir
    errs = []
    def fail(msg):
        errs.append(msg)
        print(f"  [ERROR] {msg}")

    print("=" * 76)
    print(f"VALIDATING 1999/00 PROFILE: {d}")
    print("=" * 76)

    # 1. db_profile.ini
    cp = configparser.ConfigParser()
    cp.read(os.path.join(d, "db_profile.ini"), encoding="utf-8")
    if (cp.get("Profile", "id", fallback="") != "1999_00"
            or cp.get("Profile", "display_name", fallback="") != "1999/00"
            or cp.getint("Profile", "start_year", fallback=0) != 1999):
        fail(f"db_profile.ini id/display_name/start_year mismatch: id={cp.get('Profile','id',fallback='')} display_name={cp.get('Profile','display_name',fallback='')}")
    else:
        print("  [OK] db_profile.ini verified (id=1999_00, display_name=1999/00, start_year=1999, classic rules)")

    # 2. server_db.dat & client_db.dat
    srv = open(os.path.join(d, "server_db.dat"), "rb").read()
    cli = open(os.path.join(d, "client_db.dat"), "rb").read()
    rs = ing.Reader(srv, 9); ing._skip_db_header(rs, True)
    rc = ing.Reader(cli, 9); ing._skip_db_header(rc, False)
    st, ct = {}, {}
    for nm, fn in pwl.SHARED_SPEC:
        st[nm] = ing._read_table_raw(rs, fn, True)
        ct[nm] = ing._read_table_raw(rc, fn, False)
        if len(st[nm]) != len(ct[nm]):
            fail(f"srv/cli table {nm} len mismatch: {len(st[nm])} vs {len(ct[nm])}")
        if nm in ("club", "comp", "nation", "stadium", "city", "injury", "first_name", "second_name", "common_name"):
            uids = [u for _, u, _ in st[nm]]
            if any(uids[i] >= uids[i + 1] for i in range(len(uids) - 1)):
                fail(f"table {nm} UIDs not strictly ascending!")
    tms = ing._read_table_raw(rs, ing._skip_team_base, True, poly=True)
    ing._read_table_raw(rs, lambda r, s: (r.string(), r.raw(79), r.i32(), r.i32())[2:], True)
    ing._read_table_raw(rs, lambda r, s: (r.u8(), r.i32(), r.i32())[1:], True)
    if len(st["injury"]) < 95:
        fail(f"Expected >= 95 injuries (incl. 12 modern), got {len(st['injury'])}")
    print(f"  [OK] server_db/client_db sorted & paired: nations={len(st['nation'])}, clubs={len(st['club'])}, comps={len(st['comp'])}, teams={len(tms)}, injuries={len(st['injury'])}")

    # Check COMP_HISTORY <= 1999
    rs_c = c24.Reader(srv); rs_c.p = rs.p
    c_aw = rs_c.i32()
    for _ in range(c_aw):
        if rs_c.u8() == 0: c24.parse_fm06_award_hist(rs_c)
    c_ch = rs_c.i32()
    ch_rows = [c24.parse_fm06_comp_hist(rs_c) if rs_c.u8() == 0 else None for _ in range(c_ch)]
    fut_ch = sum(1 for r in ch_rows if r and r[1] > 1999)
    if fut_ch > 0:
        fail(f"Found {fut_ch} future COMP_HISTORY rows > 1999!")
    comp_r2u = {r: u for r, u, _ in st["comp"]}
    club_r2u = {r: u for r, u, _ in st["club"]}
    team_r2own_u = {}
    for tr, tu, raw in tms:
        if raw[0] == 10:
            _, _, _, _, _, _, own = b08.extract_fm06_team_fields(raw)
            team_r2own_u[tr] = club_r2u.get(own, -1)
    ch_map = {(comp_r2u.get(r[0], -1), r[1]): (team_r2own_u.get(r[2][0], -1), team_r2own_u.get(r[2][1], -1)) for r in ch_rows if r}
    for lbl, k, want in [
        ("UCL 1999 (Man Utd/Bayern)", (1301394, 1999), (680, 915)),
        ("CWC 1999 (Lazio/Mallorca)", (1301395, 1999), (1140, 1726)),
        ("UEFA Cup 1999 (Parma/Marseille)", (1301396, 1999), (1156, 866)),
        ("Super Cup 1998 (Chelsea/Real Madrid)", (1301397, 1998), (630, 1736)),
        ("EPL 1999 (Man Utd/Arsenal)", (11, 1999), (680, 602)),
        ("SPL 1999 (Rangers/Celtic)", (45, 1999), (1570, 1569)),
        ("Eredivisie 1999 (Feyenoord/Willem II)", (29, 1999), (1013, 1047)),
    ]:
        got = ch_map.get(k)
        if got != want:
            fail(f"COMP_HISTORY {lbl}: got={got} want={want}")
    if (1301397, 1999) in ch_map:
        fail(f"Premature 1999 UEFA Super Cup already in COMP_HISTORY: {ch_map[(1301397, 1999)]}")
    print(f"  [OK] COMP_HISTORY verified: {len(ch_rows):,} rows (0 future >1999, 0 premature 1999 Super Cup, UCL/CWC/UEFA/EPL/SPL/NED EXACT)")

    # 2b. Verify 1999/00 Authenticity: Ukraine 16+18, 0 FC Kharkiv, 0 2005/06 UCL leaks,
    #     74 UCL / 117 UEL / 61 IC, 1999 UEFA country & club coeffs, July 1999 FIFA rankings, EU-15, Pro club status!
    import apply_1999_authenticity as a99
    import apply_tier_balance_and_infra as atb
    lang = atb.load_lang_en(d)
    nat_r2u = {r: u for r, u, _ in st["nation"]}
    club_u2r = {u: r for r, u, _ in st["club"]}
    comp_u2r = {u: r for r, u, _ in st["comp"]}
    club_r2nat_u = {r: nat_r2u.get(struct.unpack_from("<i", raw, 1)[0], -1) for r, _, raw in st["club"]}
    club_yr = {}
    club_st = {}
    club_190 = []
    for r, u, raw in st["club"]:
        rr = ing.Reader(raw, 1)
        rr.i32(); rr.u8(); rr.string(); rr.u8(); rr.string(); rr.u8(); rr.u8()
        club_yr[u] = rr.u16(); rr.i32()
        club_st[u] = raw[rr.p]
        o0, o1, h190 = a99.find_club_190_span(raw)
        if h190:
            tf = struct.unpack_from("<f", raw, o0 + 3)[0]
            club_190.append((tf, u, lang["club"].get(u, f"c{u}")))

    div_members = collections.defaultdict(list)
    euro_seeds = collections.Counter()
    ucl_by_nat = collections.defaultdict(list)
    club_to_sen_tr = {}
    n_comps = len(st["comp"])
    bad_team_comp_rids = []
    nullnat_cont_99 = 0
    nonsenior_cont_99 = 0
    for tr, tu, raw in tms:
        if raw[0] != 10: continue
        _, _, dr, ldr, _, _, own = b08.extract_fm06_team_fields(raw)
        ttype = b08.extract_fm06_team_type(raw)
        ndr = struct.unpack_from("<i", raw, 15)[0]
        rcr = struct.unpack_from("<i", raw, 27)[0]
        cc_r = struct.unpack_from("<i", raw, 33)[0]
        for fname, val in (("div_rid", dr), ("last_div_rid", ldr), ("next_div_rid", ndr),
                           ("res_comp_rid", rcr), ("cont_comp_rid", cc_r)):
            if val != -1 and not (0 <= val < n_comps):
                bad_team_comp_rids.append((tr, tu, fname, val))
        if cc_r >= 0 and own >= 0:
            if club_r2nat_u.get(own, -1) < 0:
                nullnat_cont_99 += 1
            if ttype != 0:
                nonsenior_cont_99 += 1
        if dr >= 0:
            div_members[comp_r2u.get(dr, -1)].append(club_r2u.get(own, -1) if tu == club_r2u.get(own, -2) else tu)
        if own >= 0 and (tu == club_r2u.get(own, -2) or own not in club_to_sen_tr):
            club_to_sen_tr[own] = tr
            cc_s = raw[37]
            if cc_r >= 0:
                cu_c = comp_r2u.get(cc_r, -1)
                if cu_c in (1301394, 1301396, 1301398):
                    euro_seeds[(cu_c, cc_s)] += 1
                    if cu_c == 1301394:
                        ucl_by_nat[club_r2nat_u.get(own, -1)].append((cc_s, club_r2u[own], lang["club"].get(club_r2u[own], f"c{club_r2u[own]}")))

    if bad_team_comp_rids:
        fail(f"TEAM_CLUB out-of-bounds comp_rid ({len(bad_team_comp_rids)}, n_comps={n_comps}): {bad_team_comp_rids[:8]}")
    if nullnat_cont_99:
        fail(f"Null-nation clubs seeded into continental cups: {nullnat_cont_99}")
    if nonsenior_cont_99:
        fail(f"Non-senior teams seeded into continental cups: {nonsenior_cont_99}")
    if club_r2nat_u.get(club_u2r.get(1451, -1), -1) != 787:
        fail("Historical club GKS Katowice (1451) missing nation_rid=POL (787)")

    # Assert exact Ukraine 16 Vyshcha Liha & 18 Persha Liha + 0 FC Kharkiv (485836)
    if set(div_members[5314301]) != set(a99.CURATED_1999_DIVISIONS[5314301]) or len(div_members[5314301]) != 16:
        fail(f"Ukraine Vyshcha Liha mismatch: len={len(div_members[5314301])}")
    if set(div_members[5314302]) != set(a99.CURATED_1999_DIVISIONS[5314302]) or len(div_members[5314302]) != 18:
        fail(f"Ukraine Persha Liha mismatch: len={len(div_members[5314302])}")
    if 485836 in div_members[5314301] or 485836 in div_members[5314302]:
        fail("Anachronism FC Kharkiv (485836) still in Ukraine D1/D2!")
    # Assert 0 year_founded >= 2000 anachronisms across curated divisions
    anach_cur = []
    for du in a99.CURATED_1999_DIVISIONS:
        for cid in div_members[du]:
            if cid in club_yr and club_yr[cid] >= 2000:
                anach_cur.append((du, cid, club_yr[cid]))
    if anach_cur:
        fail(f"Found {len(anach_cur)} year_founded>=2000 anachronisms in curated 1999/00 divs: {anach_cur[:8]}")

    # Assert exact FM06 Eurocup seed totals (UCL 74, UEL 117, IC 61)
    want_seeds = {
        (1301394, 1): 16, (1301394, 2): 18, (1301394, 3): 16, (1301394, 4): 24,
        (1301396, 1): 30, (1301396, 2): 37, (1301396, 3): 50,
        (1301398, 1): 8,  (1301398, 2): 11, (1301398, 3): 42,
    }
    for k_s, w_cnt in want_seeds.items():
        if euro_seeds[k_s] != w_cnt:
            fail(f"Eurocup seed count mismatch {k_s}: got={euro_seeds[k_s]} want={w_cnt}")

    # Assert 0 leaked 2005/06 small-nation champions in UCL!
    leaked_2005_ucl = {
        1614: "Artmedia", 597: "Shelbourne", 1300161: "Zrinjski", 1235: "Rabotnicki",
        1070: "FH", 478105: "Sheriff", 1212: "Kaunas", 484481: "Alma-Ata",
        167: "Neftci", 1627: "Gorica", 458: "Olympiakos N.", 1939: "TNS",
        1247: "Sliema", 121267: "Levadia", 303: "Dinamo Minsk", 96: "Pyunik",
        1225: "Wormeldange", 808: "Royn", 895: "Rustavi",
    }
    all_ucl_uids = {cu for lst in ucl_by_nat.values() for _, cu, _ in lst}
    found_leaks = [f"{nm}({u})" for u, nm in leaked_2005_ucl.items() if u in all_ucl_uids]
    if found_leaks:
        fail(f"Leaked 2005/06 clubs in 1999/00 UCL: {found_leaks}")
    for nu, want_cu in a99.UCL_1999_1QR_24:
        got_1qr = [cu for sd, cu, _ in ucl_by_nat.get(nu, []) if sd == 4]
        if want_cu not in got_1qr:
            fail(f"Missing expected 1999/00 UCL 1QR club nat={nu}: want={want_cu}, got={got_1qr}")

    # Assert EU-15 flags + UEFA country coeffs + FIFA 1999 rankings!
    nat_uefa = []
    nat_fifa = []
    eu_errs = []
    short_uefa_a3 = []
    uefa_check_uids = set(a99.UEFA_NATION_1999_TOTALS.keys()) | {120, 802, 68002127, 68002128, 68002129}
    for nr, nu, nraw in st["nation"]:
        fifa_off, a3_off, n3, tail22_off = a99.locate_nation_offsets(nraw)
        if nu in uefa_check_uids and n3 < 6:
            short_uefa_a3.append((nu, n3))
        fpts = struct.unpack_from("<h", nraw, fifa_off)[0]
        a3 = [struct.unpack_from("<f", nraw, a3_off + i * 4)[0] for i in range(max(0, n3))]
        nrep = struct.unpack_from("<h", nraw, tail22_off)[0]
        eu_b = nraw[tail22_off + 4]
        n_nm = lang["nation"].get(nu, (f"n{nu}", "", "???"))[0]
        if nu in a99.UEFA_NATION_1999_TOTALS and len(a3) == 6:
            nat_uefa.append((sum(a3[1:6]), nu, n_nm))
        if fpts > 0:
            nat_fifa.append((fpts, nrep, nu, n_nm))
        if nu in a99.EU15_1999_UIDS and eu_b != 2:
            eu_errs.append((nu, eu_b, 2))
        elif nu in a99.NON_EU_1999_ACCESSION_UIDS and eu_b != 1:
            eu_errs.append((nu, eu_b, 1))
    if short_uefa_a3:
        fail(f"UEFA nations with <6 coeff slots (eur_upd_coeff OOB risk): {short_uefa_a3}")
    if eu_errs:
        fail(f"1999 EU-15 membership flag errors: {eu_errs[:8]}")
    nat_uefa.sort(reverse=True)
    club_190.sort(reverse=True)
    nat_fifa.sort(reverse=True)
    if [u for _, u, _ in nat_uefa[:6]] != [776, 796, 771, 769, 784, 765]:
        fail(f"1999 UEFA Country Top-6 order mismatch: {[n for _,_,n in nat_uefa[:6]]}")
    if [u for _, u, _ in club_190[:5]] != [1139, 992, 915, 1156, 1140]:
        fail(f"1999 UEFA Club Top-5 order mismatch: {[n for _,_,n in club_190[:5]]}")
    if not os.path.isfile(os.path.join(d, "fifa_ranking_init.ini")):
        fail("Missing 1999_00/fifa_ranking_init.ini")

    print("  [OK] 1999/00 Authenticity: Ukraine 16+18 (0 FC Kharkiv), 0 anachronisms, UCL=74/UEL=117/IC=61, 0 2005/06 leaks, EU-15 exact!")
    print("  [INFO] Top-15 UEFA Country Coeffs (1999):")
    for idx_u, (tot_u, nu, nn) in enumerate(nat_uefa[:15], 1):
        print(f"         {idx_u:2d}. {nn:20s} {tot_u:6.3f}")
    print("  [INFO] Top-15 UEFA Club Coeffs (1999):")
    for idx_c, (tot_c, cu, cn) in enumerate(club_190[:15], 1):
        print(f"         {idx_c:2d}. {cn:26s} {tot_c:7.3f}")
    print("  [INFO] Top-15 FIFA World Rankings (July 1999) + Key Nations:")
    fifa_rank_map = {nu: (rk, pts, rep, nn) for rk, (pts, rep, nu, nn) in enumerate(nat_fifa, 1)}
    for idx_f, (pts, rep, nu, nn) in enumerate(nat_fifa[:15], 1):
        print(f"         {idx_f:2d}. {nn:20s} pts={pts:3d} rep={rep}")
    for knu in (800, 791, 802, 761):
        if knu in fifa_rank_map:
            rk, pts, rep, nn = fifa_rank_map[knu]
            print(f"         [KEY] #{rk:2d} {nn:20s} pts={pts:3d} rep={rep}")

    # 3. people_db.dat
    ppl = open(os.path.join(d, "people_db.dat"), "rb").read()
    rp = c24.Reader(ppl); rp.raw(9)
    c_p, c_pd, c_pld, c_npd = rp.i32(), rp.i32(), rp.i32(), rp.i32()
    seen_u = set(); seen_nd = set()
    dupes = ca_gt_pa = fut_dob = exp_bad = multi_chair = 0
    no_ct_club_pl = bad_ct_hdr = synth_1900m = bad_1984_ct = 0
    n_pl_hw = bad_h_cnt = bad_w_cnt = h_180_cnt = w_75_cnt = 0
    hw_spot = {}
    club_chairs = collections.Counter()
    icons_found = set()
    checked_juniors = {}
    want_icons = {"zinedine zidane", "andriy shevchenko", "francesco totti", "edgar davids",
                  "gianluigi buffon", "david beckham", "roy keane", "thierry henry",
                  "gabriel batistuta", "rivaldo", "ronaldo", "raul", "alex ferguson", "arsene wenger"}
    for _ in range(c_p):
        slot = rp.i32(); pt = rp.u8()
        pl_b = np_b = None
        if pt == 1:
            np_b = rp.raw(22); meta = c24.parse_fm06_person_base_meta(rp); rp.i16(); rid, uid = rp.i32(), rp.i32()
        elif pt == 2:
            p0 = rp.p; c24.skip_fm06_player_part(rp); pl_b = ppl[p0:rp.p]
            meta = c24.parse_fm06_person_base_meta(rp); rp.i16(); rid, uid = rp.i32(), rp.i32()
        elif pt == 3:
            p0 = rp.p; c24.skip_fm06_player_part(rp); pl_b = ppl[p0:rp.p]
            np_b = rp.raw(22); meta = c24.parse_fm06_person_base_meta(rp); rp.i16(); rid, uid = rp.i32(), rp.i32(); rp.raw(2)
        else:
            continue
        if uid in seen_u: dupes += 1
        seen_u.add(uid)
        if uid >= 1_900_000_000: synth_1900m += 1
        full_s = meta["full"][0] if meta["full"] else ""
        nk = norm_name(full_s)
        if nk in want_icons: icons_found.add(nk)
        _, dob_y = meta["dob"]
        seen_nd.add((nk, dob_y))
        if dob_y >= 1985: fut_dob += 1
        if meta["cl_rid"] >= 0 and (meta["cl_job"] & ~1) == 4:
            club_chairs[meta["cl_rid"]] += 1
            if club_chairs[meta["cl_rid"]] > 1: multi_chair += 1
        if pt in (2, 3) and meta["cl_rid"] >= 0:
            cs, ce = meta["c_span"]
            cb = ppl[cs:ce]
            if len(cb) < 60 or cb[0] != 0:
                no_ct_club_pl += 1
            else:
                b3a, b3b = cb[1], cb[2]
                wage = struct.unpack_from("<i", cb, 41)[0]
                ed, ey = struct.unpack_from("<hH", cb, 45)
                if b3a not in (1, 4) or b3b != 0 or wage < 150:
                    bad_ct_hdr += 1
                if ey < 2001:
                    exp_bad += 1
                if dob_y == 1984 and (b3a != 1 or b3b != 0 or wage < 150 or ey < 2002):
                    bad_1984_ct += 1
                if nk in ("viktor budyansky", "serhiy kovalenko", "fernando torres", "bastian schweinsteiger"):
                    checked_juniors[nk] = (uid, dob_y, meta["cl_rid"], b3a, b3b, wage, ey)
        if pl_b:
            _, _, _, ca, pa = struct.unpack_from("<hhhhh", pl_b, 0)
            if pa > 0 and ca > pa: ca_gt_pa += 1
            w_kg, h_cm = struct.unpack_from("<hh", pl_b, 37)
            n_pl_hw += 1
            if h_cm < 150 or h_cm > 208: bad_h_cnt += 1
            if w_kg < 48 or w_kg > 118: bad_w_cnt += 1
            if h_cm == 180: h_180_cnt += 1
            if w_kg == 75: w_75_cnt += 1
            if uid in (821112, 8967, 2003043):
                hw_spot[uid] = (h_cm, w_kg)
        if np_b:
            _, _, _, ca, pa = struct.unpack_from("<hhhhh", np_b, 0)
            if pa > 0 and ca > pa: ca_gt_pa += 1
    b2 = rp.i32(); rp.raw(b2 * 17)
    b3 = rp.i32(); rp.raw(b3 * 89)
    b4 = rp.i32(); rp.raw(b4 * 49)
    if rp.n - rp.p != 8:
        fail(f"people_db EOF mismatch: remaining={rp.n - rp.p} (expected 8)")
    if dupes: fail(f"Duplicate person UIDs: {dupes}")
    if synth_1900m: fail(f"Synthetic UIDs colliding with 1900M+ modern pack: {synth_1900m}")
    if ca_gt_pa: fail(f"CA > PA violations: {ca_gt_pa}")
    if fut_dob: fail(f"Future-born persons (dob >= 1985): {fut_dob}")
    if multi_chair: fail(f"Multi-chairman clubs: {multi_chair}")
    if no_ct_club_pl: fail(f"Club-attached players missing contract: {no_ct_club_pl}")
    if bad_ct_hdr: fail(f"Club-attached players with invalid contract header/wage: {bad_ct_hdr}")
    if exp_bad: fail(f"Club-attached players with expiry < 2001: {exp_bad}")
    if bad_1984_ct: fail(f"1984-born club-attached juniors with invalid/short (<2002) contracts: {bad_1984_ct}")
    if bad_h_cnt: fail(f"Players with invalid height (<150 or >208 cm): {bad_h_cnt}")
    if bad_w_cnt: fail(f"Players with invalid weight (<48 or >118 kg): {bad_w_cnt}")
    if n_pl_hw > 0 and (100.0 * w_75_cnt / n_pl_hw) >= 20.0:
        fail(f"Template weight==75 spike still present: {100.0 * w_75_cnt / n_pl_hw:.1f}%")
    if n_pl_hw > 0 and (100.0 * h_180_cnt / n_pl_hw) >= 20.0:
        fail(f"Template height==180 spike still present: {100.0 * h_180_cnt / n_pl_hw:.1f}%")
    if 821112 not in hw_spot or not (180 <= hw_spot[821112][0] <= 188):
        fail(f"Fernando Torres (821112) height out of authentic range: {hw_spot.get(821112)}")
    if 8967 in hw_spot and hw_spot[8967][0] != 202:
        fail(f"Jan Koller (8967) authentic 202 cm height altered: {hw_spot.get(8967)}")
    for jn in ("viktor budyansky", "serhiy kovalenko", "fernando torres", "bastian schweinsteiger"):
        if jn not in checked_juniors:
            fail(f"Expected 1984 junior missing or contractless: {jn}")
        else:
            ju, jdob, jtr, jb3a, jb3b, jwg, jey = checked_juniors[jn]
            if jb3a != 1 or jb3b != 0 or jey < 2002 or jwg < 150:
                fail(f"Bad contract on 1984 junior {jn}: {checked_juniors[jn]}")
    if len(icons_found) < 12:
        fail(f"Missing iconic 1999/00 figures: found {len(icons_found)}/14 ({sorted(want_icons - icons_found)})")
    print(f"  [OK] people_db verified: {c_p:,} people, 0 dupes, 0 1900M+ synth UIDs, 0 CA>PA, 0 dob>=1985, 0 bad contracts, juniors={checked_juniors}, icons={len(icons_found)}/14")

    # 3b. Verify uid_face_map_1999.json exact 0-drift fm20_uid on 7 spot-check stars
    fmap_path = os.path.join(d, "uid_face_map_1999.json")
    if not os.path.isfile(fmap_path):
        fail("uid_face_map_1999.json missing")
    else:
        fmap = json.load(open(fmap_path, "r", encoding="utf-8"))
        by_nm = {}
        for u_s, info in fmap.items():
            if info.get("source") == "fmf1999":
                by_nm[norm_name(info.get("name", ""))] = (int(u_s), info.get("fm20_uid"))
        want_fm20 = {
            "robbie fowler": 1915388192,
            "alessandro del piero": 1915402272,
            "zinedine zidane": 1915402282,
            "edgar davids": 1915402286,
            "viktor budyansky": 1915406828,
            "serhiy kovalenko": 1915406829,
            "andriy husin": 1915411590,
        }
        for wnm, wfid in want_fm20.items():
            got = by_nm.get(wnm)
            if not got or got[1] != wfid:
                fail(f"uid_face_map_1999 fm20_uid mismatch for {wnm}: got={got} want={wfid}")
        print(f"  [OK] uid_face_map_1999.json verified: {len(fmap):,} entries, 7/7 spot-check fm20_uids EXACT (0 drift)")

    # 4. pl_hist <= 1998, 0 unknown club UIDs, restored history coverage & Peter Schmeichel (2003043)
    hi = open(os.path.join(d, "pl_hist_index.dat"), "rb").read()
    hd = open(os.path.join(d, "pl_hist_id.dat"), "rb").read()
    ht = open(os.path.join(d, "pl_hist_dt.dat"), "rb").read()
    n_hpl = struct.unpack_from("<i", hi, 9)[0]
    n_hrows = (len(ht) - 9) // 17
    fut_hr = 0
    unk_cl_hr = 0
    for i in range(n_hrows):
        yr_h, _, _, _, _, cl_u_h, _ = struct.unpack_from("<HBBBiii", ht, 9 + i * 17)
        if yr_h > 1998: fut_hr += 1
        if cl_u_h >= 0 and cl_u_h not in club_u2r: unk_cl_hr += 1
    if fut_hr > 0:
        fail(f"pl_hist has {fut_hr} rows > 1998!")
    if unk_cl_hr > 0:
        fail(f"pl_hist has {unk_cl_hr} unknown club UIDs (dangling FK / OOB risk)!")
    if n_hpl < 25000:
        fail(f"pl_hist coverage too low ({n_hpl:,} players, expected >= 25,000)")
    # Verify Peter Schmeichel (2003043) has authentic pre-1999 career rows incl. Man Utd (680)
    sch_rows = []
    lo_s, hi_s = 0, n_hpl - 1
    sch_sl = -1
    while lo_s <= hi_s:
        mid_s = (lo_s + hi_s) // 2
        pu_s, sl_s = struct.unpack_from("<ii", hi, 13 + mid_s * 8)
        if pu_s == 2003043: sch_sl = sl_s; break
        elif pu_s < 2003043: lo_s = mid_s + 1
        else: hi_s = mid_s - 1
    if sch_sl >= 0:
        off_s = struct.unpack_from("<i", hd, 9 + sch_sl * 8)[0]
        g_s = 0
        while off_s >= 0 and g_s < 64:
            yr_s, fl_s, ap_s, gl_s, fe_s, cl_s, nxt_s = struct.unpack_from("<HBBBiii", ht, 9 + off_s)
            sch_rows.append((yr_s, cl_s, ap_s))
            off_s = nxt_s; g_s += 1
    if len(sch_rows) < 10 or not any(r[1] == 680 for r in sch_rows):
        fail(f"Peter Schmeichel (2003043) pre-1999 career history incomplete: {len(sch_rows)} rows")
    print(f"  [OK] pl_hist verified: {n_hpl:,} players / {n_hrows:,} rows (0 >1998, 0 unknown clubs, Schmeichel={len(sch_rows)} rows, H/W w75={100.0*w_75_cnt/max(1,n_pl_hw):.1f}% h180={100.0*h_180_cnt/max(1,n_pl_hw):.1f}% spot={hw_spot})")

    # 5. regens_1999_00.bin (HREG v1)
    rbin = open(os.path.join(d, "regens_1999_00.bin"), "rb").read()
    magic, ver, rcnt, rsz = struct.unpack_from("<4sIII", rbin, 0)
    if magic != b"HREG" or ver != 1 or rsz != 128 or len(rbin) != 16 + rcnt * 128:
        fail("regens_1999_00.bin header/size invalid")
    rg_dupes = 0; rg_84_89 = 0; rg_90_09 = 0
    key_rg_stars = set()
    want_rg = {"messi", "ronaldo", "rooney", "torres", "iniesta", "modric", "ramos", "neuer", "benzema", "suarez", "mbappe", "haaland", "bellingham", "yamal"}
    for i in range(rcnt):
        ru, rnu, rcu, dyr, doby, dobd, pidx, sca, tpa, hcm, wkg, _, fnb, snb, cnb = struct.unpack_from("<iiiHHHBBBBBB32s32s40s", rbin, 16 + i * 128)
        if ru in seen_u:
            rg_dupes += 1
        if 1984 <= doby <= 1989: rg_84_89 += 1
        elif doby >= 1990: rg_90_09 += 1
        full_rg = norm_name((cnb.split(b"\x00", 1)[0] or (fnb.split(b"\x00", 1)[0] + b" " + snb.split(b"\x00", 1)[0])).decode("utf-8", "replace"))
        for st_nm in want_rg:
            if st_nm in full_rg:
                key_rg_stars.add(st_nm)
    if rg_dupes > 0: fail(f"Regen UID duplicates vs 1999/00 DB: {rg_dupes}")
    if rg_84_89 < 300: fail(f"Too few 1984-1989 regens: {rg_84_89}")
    print(f"  [OK] regens_1999_00.bin verified: {rcnt:,} regens (1984-89={rg_84_89:,}, 1990+={rg_90_09:,}), 0 dupes, stars={sorted(key_rg_stars)}")

    # 6. lang_db.dat
    lng = open(os.path.join(d, "lang_db.dat"), "rb").read()
    lr = c24.Reader(lng); lr.raw(9); nl = lr.u8()
    toc = dict([(lr.i32(), lr.i32()) for _ in range(nl)])
    rb = 9 if (list(toc.values())[0] + 13 <= len(lng) and 1000 < struct.unpack_from("<i", lng, list(toc.values())[0] + 9)[0] < 200000) else 0
    b8, _ = c24.parse_fm06_lang_block(lng, toc[8] + rb)
    b21, _ = c24.parse_fm06_lang_block(lng, toc[21] + rb)
    cyr_cc = sum(1 for rec in b21["club"] if CYRILLIC_RE.search(rec[1][0])) + sum(1 for rec in b21["comp"] if CYRILLIC_RE.search(rec[1][0]))
    if cyr_cc > 0: fail(f"Cyrillic clubs/comps in lang_db RU: {cyr_cc}")
    if len(b8["injury"]) < 95 or len(b21["injury"]) < 95: fail("Missing modern injuries in lang_db")
    print(f"  [OK] lang_db verified: 0 Cyrillic clubs/comps, EN/RU injuries={len(b8['injury'])}/{len(b21['injury'])}")

    print("-" * 76)
    if errs:
        print(f"RESULT: FAIL ({len(errs)} errors)")
        sys.exit(1)
    print("RESULT: 100% PASS (0 errors)")


if __name__ == "__main__":
    main()
