#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
patch_v0419_italy_pyramid.py — v0.4.1.9 / v0.5.8 Italy 2024/25 Pyramid & Deepening
===================================================================================
Restructures and deepens the Italian playable pyramid following the proven safe
Germany D5/D6 pattern (ZERO UID/RID drift on all existing comps, clubs, teams, people!):

  Tier 1 (lvl=0): Serie A Enilive (32)       — 20 clubs (2024/25 exact)
  Tier 2 (lvl=1): Serie BKT (33)             — 20 clubs (2024/25 exact; Vicenza/Pescara -> Serie C)
  Tier 3 (lvl=2): Serie C (145429)           — 3 x 20 = 60 clubs (2024/25 exact)
                    34 Serie C Girone A (20, incl. Atalanta U23 1900334077)
                    35 Serie C Girone B (20, incl. Milan Futuro 1900334078)
                    36 Serie C Girone C (20, incl. Juventus Next Gen 1900334079)
                  Legacy C2 (145430, 37, 38) cleanly retired (0 teams).
  Tier 4 (lvl=3): Serie D (831597)           — 9 x 18 = 162 clubs (Girone A..I: 1400400..1400408)
  Tier 5 (lvl=4): Eccellenza (1400399)       — 9 x 18 = 162 clubs (1970000076..1970000084)
  Tier 6 (lvl=5): Promozione Pool (1970000085) — inactive feeder pool (250+ clubs)

Key guarantees:
  - Appends 10 new competitions strictly after max comp UID 1970000075 (1970000076..1970000085).
  - Appends 3 real 2024/25 U23 clubs + teams strictly after max club/team UID 1900334076
    (1900334077 Atalanta U23, 1900334078 Milan Futuro, 1900334079 Juventus Next Gen),
    populated by moving 22 real U23 players each from their parent clubs' 100+ squads
    (synchronizing BOTH people_db.dat AND TEAM_BASE.squad_rids!).
  - Sets 3-tier CLUB+0x184 regional lists [(3, Serie C), (4, Serie D), (5, Eccellenza)]
    on ALL active Italian clubs so regional sorting works across every season rollover.
  - Guarantees >= 16 real players on EVERY club in Serie C, Serie D, and Eccellenza
    (first assigning unemployed Italian FAs, then clean synthesized Italian amateurs
    inserted at the end of the Italy nat_r run with UIDs >= 1904000001 < 2B).
"""

import argparse
import os
import struct
import sys
import time
from collections import Counter, defaultdict

MOD_V04_DIR  = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MOD_2024_DIR = os.environ.get("FM2006_MOD_2024_DIR", os.path.join(os.path.dirname(MOD_V04_DIR), "fm2006_mod_2024"))
for p in (MOD_2024_DIR, MOD_V04_DIR):
    if p not in sys.path:
        sys.path.insert(0, p)

import apply_tier_balance_and_infra as atb
import convert_db_2024_to_2006 as conv
import fix_db_leagues_and_ghosts as fixdb
import tools.apply_block1_fixes as ab1

ITA_NAT = 776

COMP_SERIE_A      = 32
COMP_SERIE_B      = 33
COMP_SERIE_C_PAR  = 145429
COMP_SERIE_CA     = 34
COMP_SERIE_CB     = 35
COMP_SERIE_CC     = 36
COMP_OLD_C2_PAR   = 145430
COMP_OLD_C2B      = 37
COMP_OLD_C2C      = 38
COMP_SERIE_D_PAR  = 831597
SERIE_D_UIDS      = tuple(range(1400400, 1400409))  # 9 groups: Girone A..I
COMP_ECC_PAR      = 1400399                         # promoted from Italian Lower Division
COMP_PROM_POOL    = 1970000085                      # inactive Tier 6 Promozione pool

# 9 Eccellenza regional macro-groups (mapped 1-to-1 to Serie D Girone A..I and Serie C A/B/C)
# (uid, serie_d_uid, serie_c_uid, target_size, long_name, short_name, code3)
ECC_9_SPEC = [
    (1970000076, 1400400, 34, 18, "Eccellenza Nord-Ovest",           "Ecc. Nord-Ovest",   "ENO"),
    (1970000077, 1400401, 34, 18, "Eccellenza Lombardia",            "Ecc. Lombardia",    "ELB"),
    (1970000078, 1400402, 34, 18, "Eccellenza Triveneto",            "Ecc. Triveneto",    "ETV"),
    (1970000079, 1400403, 35, 18, "Eccellenza Emilia-Romagna",       "Ecc. Emilia-Rom.",  "EER"),
    (1970000080, 1400404, 35, 18, "Eccellenza Toscana-Umbria",       "Ecc. Tosc.-Umbria", "ETU"),
    (1970000081, 1400405, 35, 18, "Eccellenza Marche-Abruzzo",       "Ecc. Marche-Abr.",  "EMA"),
    (1970000082, 1400406, 36, 18, "Eccellenza Lazio-Sardegna",       "Ecc. Lazio-Sard.",  "ELS"),
    (1970000083, 1400407, 36, 18, "Eccellenza Campania-Puglia",      "Ecc. Camp.-Puglia", "ECP"),
    (1970000084, 1400408, 36, 18, "Eccellenza Calabria-Sicilia",     "Ecc. Cal.-Sicilia", "ECS"),
]
ECC_UIDS = tuple(x[0] for x in ECC_9_SPEC)
SERIE_D_TO_C = {sd: sc for _, sd, sc, _, _, _, _ in ECC_9_SPEC}
ECC_TO_D     = {eu: sd for eu, sd, _, _, _, _, _ in ECC_9_SPEC}
ECC_TO_C     = {eu: sc for eu, _, sc, _, _, _, _ in ECC_9_SPEC}

REGION_TYPE_SC  = 3
REGION_TYPE_SD  = 4
REGION_TYPE_ECC = 5

# 3 Real 2024/25 Serie C U23 B-teams appended strictly after max club/team UID 1900334076
# (new_uid, parent_club_uid, target_div_uid, rep, long_name, short_name, code6)
U23_NEW_CLUBS = [
    (1900334077, 1106, COMP_SERIE_CA, 4450, "Atalanta U23",      "Atalanta U23",      "ATAU23"),
    (1900334078, 1099, COMP_SERIE_CB, 4650, "Milan Futuro",      "Milan Futuro",      "MILFUT"),
    (1900334079, 1139, COMP_SERIE_CC, 4700, "Juventus Next Gen", "Juventus Next Gen", "JUVNG"),
]
U23_UID_SET = {x[0] for x in U23_NEW_CLUBS}

# Exact 2024/25 Serie C 60-club roster (3 x 20)
SERIE_C_2024_25 = {
    COMP_SERIE_CA: [
        1142, 1843106513, 831195, 1900334077, 1843092861,
        1843058693, 7983711, 2205, 1145, 1153,
        1154, 1843124315, 2217, 2218, 1413274,
        700059, 2229, 1843092865, 1181, 1843006436,
    ],
    COMP_SERIE_CB: [
        2185, 1105, 1843204869, 1115, 108985,
        831197, 1144, 1900334078, 1157, 1158,
        1843076616, 1843007150, 2216, 2219, 1413262,
        2220, 2227, 2222, 1843036943, 2231,
    ],
    COMP_SERIE_CC: [
        1843018336, 1108, 2188, 2191, 2193,
        707648, 707654, 1131, 108986, 1900334079,
        700060, 700206, 7983734, 1843065074, 1843204872,
        831366, 2224, 2184, 1175, 1177,
    ],
}

RENAME_COMPS = {
    COMP_SERIE_C_PAR: ("Serie C",          "Serie C",      "SRC"),
    COMP_SERIE_CA:    ("Serie C Girone A", "Serie C Gr.A", "SCA"),
    COMP_SERIE_CB:    ("Serie C Girone B", "Serie C Gr.B", "SCB"),
    COMP_SERIE_CC:    ("Serie C Girone C", "Serie C Gr.C", "SCC"),
    COMP_SERIE_D_PAR: ("Serie D",          "Serie D",      "SRD"),
    COMP_ECC_PAR:     ("Eccellenza",       "Eccellenza",   "ECC"),
    1400400:          ("Serie D Girone A", "Serie D Gr.A", "D/A"),
    1400401:          ("Serie D Girone B", "Serie D Gr.B", "D/B"),
    1400402:          ("Serie D Girone C", "Serie D Gr.C", "D/C"),
    1400403:          ("Serie D Girone D", "Serie D Gr.D", "D/D"),
    1400404:          ("Serie D Girone E", "Serie D Gr.E", "D/E"),
    1400405:          ("Serie D Girone F", "Serie D Gr.F", "D/F"),
    1400406:          ("Serie D Girone G", "Serie D Gr.G", "D/G"),
    1400407:          ("Serie D Girone H", "Serie D Gr.H", "D/H"),
    1400408:          ("Serie D Girone I", "Serie D Gr.I", "D/I"),
}

MIN_SQUAD_PLAYABLE = 16
GEN_UID_START      = 1904000001
U23_TARGET_SQUAD   = 22

# Balanced 16-player position templates (same proven layout as apply_germany_d6_verbandsliga.py)
SQUAD16_POSITIONS = [
    (0, None), (0, None),
    (12, 23), (13, None), (13, 15), (13, None), (14, 24),
    (15, 17), (17, 15), (17, 20), (16, 19), (18, 21),
    (20, 17), (22, 19), (22, None), (22, 21),
]


def det_hash(a, b):
    x = ((a * 2654435761) ^ (b * 2246822519)) & 0xFFFFFFFF
    x = ((x ^ (x >> 16)) * 0x45D9F3B) & 0xFFFFFFFF
    return x ^ (x >> 16)


def club_region_list_span(raw):
    r = conv.Reader(raw); r.u8()
    r.i32(); r.u8(); r.string(); r.u8(); r.string(); r.raw(8); r.raw(25)
    for _ in range(2):
        n = r.i8()
        if n > 0: r.raw(n * 4)
    ft = r.i8()
    if ft == 0: r.raw(13)
    elif ft == 1:
        r.raw(22 * 4 + 2 + 8 * 4 + 4 * 96 + 28 + 4)
        n = r.i8()
        if n > 0: r.raw(n * 96)
        n = r.i8()
        if n > 0: r.raw(n * 20)
        r.raw(17)
    if r.i32() != 0: r.raw(13)
    n = r.i16()
    if n > 0: r.raw(n * 4)
    n = r.i16()
    for _ in range(max(0, n)): conv.skip_fm06_kit_record(r, r.u8())
    n = r.i8()
    if n > 0: r.raw(n * 6)
    r.raw(18)
    n = r.i16()
    if n > 0: r.raw(n * 4)
    n = r.i8()
    if n > 0: r.raw(n * 5)
    p = r.p
    n = r.i8()
    return p, 1 + max(0, n) * 5


def extract_team_squad_rids(raw):
    r = conv.Reader(raw)
    tag = r.u8()
    if tag == 11:
        r.raw(13)
        n158 = r.i8()
        if n158 > 0: r.raw(n158 * 9)
    r.raw(61)
    n74 = r.i8()
    if n74 > 0: r.raw(n74 * 4)
    n80 = r.i16()
    return [r.i32() for _ in range(max(0, n80))]


def build_synth_pldata(uid, ca, dob_y, pos_pair, new_pld_rid):
    b80 = bytearray(80)
    p1, p2 = pos_pair
    b80[p1] = 20
    if p2 is not None:
        b80[p2] = 14
    dl, dc, dr, dm, ml, mc, mr, aml, amc, amr, st, wbl, wbr = b80[12:25]
    b80[2]  = max(dl, dc, dr)
    b80[3]  = dm
    b80[4]  = max(ml, mc, mr)
    b80[5]  = max(aml, amc, amr)
    b80[6]  = st
    b80[7]  = max(wbl, wbr)
    b80[8]  = 10 if max(aml, amc, amr, st) >= 15 else 1
    b80[9]  = max(dr, mr, amr, wbr)
    b80[10] = max(dl, ml, aml, wbl)
    b80[11] = max(dc, dm, mc, amc, st)
    h = det_hash(uid, 0xF007)
    if (h % 5) == 0:
        b80[0x31] = 20; b80[0x32] = 7 + (h % 7)
    else:
        b80[0x32] = 20; b80[0x31] = 7 + (h % 7)
    _, filled = ab1.fill_zero_playing_data(b80, uid, ca, dob_y)
    return b"\x00" + bytes(filled) + struct.pack("<ii", new_pld_rid, uid)


def build_synth_pdata(uid, new_pd_rid):
    h = det_hash(uid, 0xA11A)
    pers = bytes(7 + ((h >> (i * 3)) & 7) for i in range(8))
    return b"\x00" + pers + struct.pack("<ii", new_pd_rid, uid)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--db", required=True)
    ap.add_argument("--dry-run", action="store_true")
    ap.add_argument("--apply", action="store_true")
    args = ap.parse_args()
    if not args.dry_run and not args.apply:
        ap.error("Specify --dry-run or --apply")

    t0 = time.time()
    mode = "APPLY" if args.apply else "DRY-RUN"
    print("=" * 78)
    print(f"patch_v0419_italy_pyramid.py [{mode}] -> {args.db}")
    print("=" * 78)

    # Sanity verify Serie C 60-club list
    sc_all = [u for lst in SERIE_C_2024_25.values() for u in lst]
    assert len(sc_all) == 60 and len(set(sc_all)) == 60, "Serie C list must have 60 unique clubs!"

    spec, srv_hdr, cli_hdr, S, C, T, srv_tail, cli_tail = fixdb.load_fm06_server_client(args.db)
    nat_u2r = {r[1]: r[0] for r in S["nation"]}
    ita_r = nat_u2r[ITA_NAT]
    comp_u2r = {r[1]: r[0] for r in S["comp"]}
    club_u2r = {r[1]: r[0] for r in S["club"]}

    # 1. Append 9 Eccellenza comps (1970000076..84) + 1 Promozione pool (1970000085) strictly after max comp UID
    added_comps = []
    for eu, sd, sc, sz, ln, sn, c3 in ECC_9_SPEC:
        if eu not in comp_u2r:
            assert eu > S["comp"][-1][1], f"Comp UID {eu} <= max {S['comp'][-1][1]}"
            tr = comp_u2r[1400400]  # clean Serie D group template
            new_rid = len(S["comp"])
            assert len(C["comp"]) == new_rid
            bs = conv.rewrite_fm06_comp(S["comp"][tr][3], True,  nat_rid=ita_r, lvl=4, rep=2000, rep_20=4, new_rid=new_rid, new_uid=eu)
            bc = conv.rewrite_fm06_comp(C["comp"][tr][3], False, nat_rid=ita_r, lvl=4, rep=2000, rep_20=4, new_rid=new_rid, new_uid=eu)
            S["comp"].append([new_rid, eu, S["comp"][tr][2], bytearray(bs)])
            C["comp"].append([new_rid, eu, C["comp"][tr][2], bytearray(bc)])
            comp_u2r[eu] = new_rid
            added_comps.append(eu)
    if COMP_PROM_POOL not in comp_u2r:
        assert COMP_PROM_POOL > S["comp"][-1][1]
        tr = comp_u2r[COMP_ECC_PAR]
        new_rid = len(S["comp"])
        assert len(C["comp"]) == new_rid
        bs = conv.rewrite_fm06_comp(S["comp"][tr][3], True,  nat_rid=ita_r, lvl=5, rep=1100, rep_20=2, new_rid=new_rid, new_uid=COMP_PROM_POOL)
        bc = conv.rewrite_fm06_comp(C["comp"][tr][3], False, nat_rid=ita_r, lvl=5, rep=1100, rep_20=2, new_rid=new_rid, new_uid=COMP_PROM_POOL)
        S["comp"].append([new_rid, COMP_PROM_POOL, S["comp"][tr][2], bytearray(bs)])
        C["comp"].append([new_rid, COMP_PROM_POOL, C["comp"][tr][2], bytearray(bc)])
        comp_u2r[COMP_PROM_POOL] = new_rid
        added_comps.append(COMP_PROM_POOL)

    # Set exact pyramid levels & reputations on all Italian competitions
    comp_lvl_rep = {
        COMP_SERIE_C_PAR: (2, 4600, 9),
        COMP_SERIE_CA:    (2, 4500, 9),
        COMP_SERIE_CB:    (2, 4500, 9),
        COMP_SERIE_CC:    (2, 4500, 9),
        COMP_OLD_C2_PAR:  (6, 500,  1),
        COMP_OLD_C2B:     (6, 500,  1),
        COMP_OLD_C2C:     (6, 500,  1),
        COMP_SERIE_D_PAR: (3, 3100, 6),
        COMP_ECC_PAR:     (4, 2100, 4),
        COMP_PROM_POOL:   (5, 1100, 2),
    }
    for sd in SERIE_D_UIDS:
        comp_lvl_rep[sd] = (3, 3000, 6)
    for eu in ECC_UIDS:
        comp_lvl_rep[eu] = (4, 2000, 4)
    for cu, (lvl, rep, r20) in comp_lvl_rep.items():
        rr = comp_u2r[cu]
        for tbl, srv in ((S, True), (C, False)):
            tbl["comp"][rr][3] = bytearray(conv.rewrite_fm06_comp(
                tbl["comp"][rr][3], srv, lvl=lvl, rep=rep, rep_20=r20))
    print(f"[1/6] Comps added={len(added_comps)} (total={len(S['comp'])}, max_uid={S['comp'][-1][1]})")

    # 2. Append 3 real 2024/25 U23 clubs + teams strictly after max club/team UID (idempotent!)
    euro_comp_rids = {comp_u2r[u] for u in (1301394, 1301396, 1301398, 1301395) if u in comp_u2r}
    # Index parent club primary team RIDs before adding
    team_by_owner = {}
    for rec in T:
        if rec[2] == 10:
            _, _, _, _, _, _, orid = conv.extract_fm06_team_fields(rec[3])
            team_by_owner.setdefault(orid, rec[0])

    added_u23 = []
    u23_info = {}  # u23_uid -> (new_crid, new_trid, parent_uid, parent_crid, parent_trid, target_div_u)
    for u_uid, p_uid, div_u, rep, ln, sn, c6 in U23_NEW_CLUBS:
        p_crid = club_u2r[p_uid]
        p_trid = team_by_owner[p_crid]
        if u_uid in club_u2r:
            u_crid = club_u2r[u_uid]
            u_trid = team_by_owner[u_crid]
            u23_info[u_uid] = (u_crid, u_trid, p_uid, p_crid, p_trid, div_u)
            continue
        assert u_uid > S["club"][-1][1], f"U23 club UID {u_uid} <= max {S['club'][-1][1]}"
        assert u_uid > max(r[1] for r in T), f"U23 team UID {u_uid} <= max team UID"
        new_crid = len(S["club"])
        assert len(C["club"]) == new_crid
        new_trid = len(T)

        # Clone server & client club cleanly from parent club (inherits stadium, city, colors, kits, facilities!)
        srv_cl = conv.rewrite_fm06_club(
            S["club"][p_crid][3], True,
            nation_rid=ita_r, long_name=ln, short_name=sn,
            balance=2_000_000, transfer_budget=500_000,
            teams_override=[new_trid],
            chairman_rid=-1, clear_captain=True,
            directors_override=[], scouts_override=[],
            clear_kt5=True, n70_override=[], clear_nicks=True,
            clear_n184=True, clear_extinct=True,
            year_founded=2023 if u_uid != 1900334079 else 2018,
            new_rid=new_crid, new_uid=u_uid,
        )
        cli_cl = conv.rewrite_fm06_club(
            C["club"][p_crid][3], False,
            nation_rid=ita_r, long_name=ln, short_name=sn,
            clear_nicks=True, year_founded=2023 if u_uid != 1900334079 else 2018,
            new_rid=new_crid, new_uid=u_uid,
        )
        S["club"].append([new_crid, u_uid, S["club"][p_crid][2], bytearray(srv_cl)])
        C["club"].append([new_crid, u_uid, C["club"][p_crid][2], bytearray(cli_cl)])
        club_u2r[u_uid] = new_crid

        # Clone TEAM_BASE cleanly from parent team (empty staff/squad/eurocups; mid-table Serie C rep)
        div_r = comp_u2r[div_u]
        t_raw = bytearray(conv.rewrite_fm06_team_base(
            T[p_trid][3],
            rep=rep, div_rid=div_r, last_div_rid=div_r,
            manager_rid=-1, squad_rids=[],
            clear_staff_lists=True, owner_rid=new_crid,
            new_rid=new_trid, new_uid=u_uid,
            clear_continental_cup_rids=euro_comp_rids,
        ))
        # Set clean neutral last_pos = 10 at hdr61+1 (byte offset 2 in tag-10 record)
        t_raw[2] = 10
        T.append([new_trid, u_uid, 10, t_raw])
        team_by_owner[new_crid] = new_trid
        u23_info[u_uid] = (new_crid, new_trid, p_uid, p_crid, p_trid, div_u)
        added_u23.append((u_uid, new_crid, new_trid, ln))

    print(f"[2/6] U23 clubs added={len(added_u23)}: {added_u23} (total clubs={len(S['club'])}, teams={len(T)})")

    # 3. Map all active Italian clubs, coordinates, and current player counts
    comp_r2u = {r[0]: r[1] for r in S["comp"]}
    club_r2u = {r[0]: r[1] for r in S["club"]}
    city_xy = {rid: struct.unpack_from("<ff", raw, 2) for rid, uid, _, raw in S["city"]}
    stad_city = {rid: struct.unpack_from("<i", raw, 1 + 31 + 1)[0] for rid, uid, _, raw in S["stadium"]}

    ita_active_club_rids = set()
    for rid, uid, _, raw in S["club"]:
        if struct.unpack_from("<i", raw, 1)[0] != ita_r:
            continue
        # Check is_extinct flag at srv25[14]
        ci = atb.inspect_club_offsets(bytes(raw), 0, len(raw), True, atb.load_fm06_parsers()[0])
        if ci["ec"] & 0x20:
            continue
        ita_active_club_rids.add(rid)

    team_meta = {}  # trid -> (tuid, cur_div_r, rep, stad_r, owner_r)
    club_main_tr = {}
    for rec in T:
        if rec[2] == 10:
            _, _, dr, _, sr, _, orid = conv.extract_fm06_team_fields(rec[3])
            rep = struct.unpack_from("<h", rec[3], 3)[0]
            team_meta[rec[0]] = (rec[1], dr, rep, sr, orid)
            if orid not in club_main_tr:
                club_main_tr[orid] = rec[0]

    def team_xy(trid):
        sr = team_meta[trid][3]
        xy = city_xy.get(stad_city.get(sr, -1))
        return xy if (xy and xy != (0.0, 0.0)) else None

    # Scan people_db.dat ONCE to count squad sizes, collect parent U23 candidates, Italian FAs, and compact template
    ns_s, ns_p = atb.load_fm06_parsers()
    sdat_cur, _, s_tbls_cur, _, _ = atb.parse_fm06_server_or_client(os.path.join(args.db, "server_db.dat"), True, ns_s)
    ita_fn_rids, ita_sn_rids = [], []
    for nt_k, out_l in (("first_name", ita_fn_rids), ("second_name", ita_sn_rids)):
        for rs, re_, rid, uid, s in s_tbls_cur[nt_k][2]:
            if rid is None: continue
            rr = conv.Reader(sdat_cur, rs + 1)
            s_chk = rr.string()[0]; rr.i16(); nr = rr.i32()
            if nr == ita_r and s_chk and len(s_chk) >= 2:
                out_l.append(rid)
    assert len(ita_fn_rids) >= 300 and len(ita_sn_rids) >= 500

    ppl_path = os.path.join(args.db, "people_db.dat")
    pdat = open(ppl_path, "rb").read()
    pr = conv.Reader(pdat)
    hdr9 = pr.raw(9)
    c_ppl, c_pd, c_pld, c_npd = pr.i32(), pr.i32(), pr.i32(), pr.i32()

    # Locate pldata block for reading primary positions of parent players (GK vs DEF/MID/FWD balance)
    # First pass through Block 1
    parent_tr_to_u23 = {info[4]: u_uid for u_uid, info in u23_info.items()}
    team_pl_cnt = Counter()
    parent_u23_cands = defaultdict(list)  # u23_uid -> list of dicts
    ita_fa_pool = []
    compact_tmpl = None
    ita_run_end = None
    seen_ita_run = False
    max_p_uid = 0

    existing_sd_rids = {comp_u2r[u] for u in SERIE_D_UIDS}
    for _ in range(c_ppl):
        rs = pr.p
        slot = pr.i32(); pt = pr.u8()
        pl_off = pr.p if pt in (2, 3) else None
        if pt == 1: ns_p["skip_non_player_part"](pr)
        elif pt == 2: ns_p["skip_player_part"](pr)
        elif pt == 3: ns_p["skip_player_part"](pr); ns_p["skip_non_player_part"](pr)
        elif pt == 4:
            pr.raw(24); no = pr.i8()
            if no > 0: pr.raw(no * 23)
        elif pt == 5: pr.string(); pr.string(); pr.u8()
        pb_off = pr.p
        meta = conv.parse_fm06_person_base_meta(pr) if pt in (1, 2, 3, 4) else None
        tail_off = pr.p
        pr.i16(); rid = pr.i32(); uid = pr.i32()
        if pt == 3: pr.raw(2)
        re_ = pr.p
        if uid > max_p_uid: max_p_uid = uid

        if meta is not None:
            if meta["nat"] == ita_r:
                seen_ita_run = True
                ita_run_end = re_
            elif seen_ita_run and ita_run_end is None:
                ita_run_end = rs

        if pt in (2, 3) and meta is not None and pl_off is not None:
            ct = meta["cl_rid"]
            ca, pa, pld_rid = struct.unpack_from("<hhi", pdat, pl_off + 6)
            dob_y = meta["dob"][1]
            if ct >= 0:
                team_pl_cnt[ct] += 1
                # Capture compact Italian lower-league player template (280B clean pt==2, 1 clean 70B contract, nat==ita_r)
                if compact_tmpl is None and pt == 2 and meta["nat"] == ita_r and (re_ - rs) == 280 and meta["full"] == ("", None):
                    c0, c1 = meta["c_span"]
                    if c1 - c0 == 70 and pdat[c0] == 0 and meta["nt_rid"] < 0 and 15 <= ca <= 75:
                        compact_tmpl = (
                            bytes(pdat[rs:re_]),
                            pl_off - rs, pb_off - rs, meta["a8_club_off"] - rs,
                            meta["pd_rid_off"] - rs, c0 - rs, tail_off - rs, meta["cl_job"]
                        )
                # Collect candidate U23 players from Milan/Juve/Atalanta (born 2001..2006, CA 45..112, pt==2, 1 normal contract)
                if ct in parent_tr_to_u23 and pt == 2 and 2001 <= dob_y <= 2006 and 45 <= ca <= 112:
                    c0, c1 = meta["c_span"]
                    if c1 - c0 == 70 and pdat[c0] == 0:
                        u23_u = parent_tr_to_u23[ct]
                        parent_u23_cands[u23_u].append({
                            "rs": rs, "re": re_, "rid": rid, "uid": uid,
                            "ca": ca, "pa": pa, "dob_y": dob_y, "pld_rid": pld_rid,
                            "a8_off": meta["a8_club_off"], "c0": c0, "cl_job": meta["cl_job"],
                        })
            elif pt == 2 and meta["nat"] == ita_r and meta["nt_rid"] < 0 and meta["c_span"][0] == meta["c_span"][1]:
                if 1994 <= dob_y <= 2006 and 25 <= ca <= 78:
                    ita_fa_pool.append((ca, dob_y, rs, re_, meta["a8_club_off"], meta["c_span"][0], rid, uid))

    b2_off = pr.p
    b2c = pr.i32(); pr.p += b2c * 17
    b3_off = pr.p
    b3c = pr.i32(); pld_start = pr.p; pr.p += b3c * 89
    b4_off = pr.p
    assert compact_tmpl is not None, "Could not find compact Italian Serie D player template!"
    assert ita_run_end is not None, "Could not locate Italy nation run end in people_db.dat!"
    ita_fa_pool.sort(key=lambda x: (-x[0], -x[1], x[7]))

    # Choose 22 balanced U23 players (3 GK + 19 best outfield CA 55..112, prefer 2001..2005 over 2006) for each U23 club
    u23_moves = {}  # rs -> (new_trid, new_crid, re_, a8_off, c0, parent_trid, p_rid)
    u23_squad_adds = defaultdict(list)
    parent_squad_rems = defaultdict(set)
    for u_uid, (u_crid, u_trid, p_uid, p_crid, p_trid, div_u) in u23_info.items():
        if team_pl_cnt[u_trid] >= 16:
            continue  # already populated on re-run
        cands = parent_u23_cands[u_uid]
        gks, outs = [], []
        for c in cands:
            b80 = pdat[pld_start + c["pld_rid"] * 89 + 1 : pld_start + c["pld_rid"] * 89 + 81]
            # Prefer real U23 age band (2001..2005) and higher CA (up to 112)
            age_bonus = 15 if 2001 <= c["dob_y"] <= 2005 else 0
            score = -(c["ca"] + age_bonus)
            if b80[0] >= 15:
                gks.append((score, c))
            else:
                outs.append((score, c))
        gks.sort(key=lambda x: (x[0], x[1]["uid"]))
        outs.sort(key=lambda x: (x[0], x[1]["uid"]))
        picked = [c for _, c in gks[:3]] + [c for _, c in outs[:(U23_TARGET_SQUAD - min(3, len(gks)))]]
        assert len(picked) >= 18, f"Not enough U23 players for {u_uid}: {len(picked)}"
        for c in picked:
            u23_moves[c["rs"]] = (u_trid, u_crid, c["re"], c["a8_off"], c["c0"], p_trid, c["rid"])
            u23_squad_adds[u_trid].append(c["rid"])
            parent_squad_rems[p_trid].add(c["rid"])
            team_pl_cnt[u_trid] += 1
            team_pl_cnt[p_trid] -= 1

    # 4. Compute exact division assignments for ALL active Italian clubs across Tiers 1..6!
    serie_a_r = comp_u2r[COMP_SERIE_A]
    serie_b_r = comp_u2r[COMP_SERIE_B]
    old_c_all_r = {comp_u2r[u] for u in (COMP_SERIE_CA, COMP_SERIE_CB, COMP_SERIE_CC, COMP_OLD_C2B, COMP_OLD_C2C, COMP_SERIE_C_PAR, COMP_OLD_C2_PAR)}
    sd_r_set    = {comp_u2r[u] for u in SERIE_D_UIDS}
    ecc_r_set   = {comp_u2r[u] for u in ECC_UIDS}

    new_div = {}  # trid -> target comp_rid
    assigned_tr = set()

    # Keep Serie A (20 clubs) untouched
    sa_trs = [tr for tr, m in team_meta.items() if m[1] == serie_a_r and m[4] in ita_active_club_rids]
    assert len(sa_trs) == 20, f"Expected 20 Serie A clubs, got {len(sa_trs)}"
    for tr in sa_trs:
        new_div[tr] = serie_a_r; assigned_tr.add(tr)

    # Serie C (exact 60 clubs across 34, 35, 36)
    sc_club_uid_set = set(sc_all)
    for sc_u, cu_list in SERIE_C_2024_25.items():
        sc_r = comp_u2r[sc_u]
        for cu in cu_list:
            cr = club_u2r[cu]
            tr = club_main_tr[cr]
            assert tr not in assigned_tr, f"Duplicate placement for club {cu}"
            new_div[tr] = sc_r; assigned_tr.add(tr)

    # Serie B (exact 20 clubs = existing 22 minus Vicenza 1181 & Pescara 1158 now in Serie C)
    sb_trs = [tr for tr, m in team_meta.items() if m[1] == serie_b_r and m[4] in ita_active_club_rids and tr not in assigned_tr]
    assert len(sb_trs) == 20, f"Expected 20 Serie B clubs, got {len(sb_trs)}"
    for tr in sb_trs:
        new_div[tr] = serie_b_r; assigned_tr.add(tr)

    # Compute geographic centroids for each Serie D group (from existing clubs still available in that group)
    sd_keep = defaultdict(list)
    for tr, (tuid, dr, rep, sr, orid) in team_meta.items():
        if orid not in ita_active_club_rids or tr in assigned_tr:
            continue
        du = comp_r2u.get(dr, -1)
        if du in SERIE_D_UIDS:
            sd_keep[du].append(tr)

    sd_centroids = {}
    for sd_u in SERIE_D_UIDS:
        pts = [team_xy(tr) for tr in sd_keep[sd_u] if team_xy(tr) is not None]
        sd_centroids[sd_u] = (sum(p[0] for p in pts) / len(pts), sum(p[1] for p in pts) / len(pts))

    # Serie D (9 x 18 = 162): keep up to 18 best/closest existing clubs per group; collect displaced clubs into lower pool
    sd_want = defaultdict(list)
    overflow_for_sd_or_ecc = []
    for sd_u in SERIE_D_UIDS:
        clat, clon = sd_centroids[sd_u]
        cands = sd_keep[sd_u]
        # Sort by (has_players, rep, proximity) so best 18 stay in Serie D
        cands.sort(key=lambda tr: (
            0 if team_pl_cnt[tr] >= 8 else 1,
            -team_meta[tr][2],
            ((team_xy(tr)[0] - clat) ** 2 + ((team_xy(tr)[1] - clon) * 0.72) ** 2) if team_xy(tr) else 50.0,
            tr,
        ))
        for tr in cands[:18]:
            sd_want[sd_u].append(tr)
            new_div[tr] = comp_u2r[sd_u]
            assigned_tr.add(tr)
        for tr in cands[18:]:
            overflow_for_sd_or_ecc.append(tr)

    # Build pool of unassigned Italian lower clubs (displaced from old C1/C2 + old Lower 1400399 + overflow Serie D + div=-1)
    lower_pool = []
    for tr, (tuid, dr, rep, sr, orid) in team_meta.items():
        if orid not in ita_active_club_rids or tr in assigned_tr:
            continue
        du = comp_r2u.get(dr, -1)
        # Priority tier: 0 = displaced old C1/C2 or Serie D overflow, 1 = old Lower 1400399/Ecc/Prom, 2 = unassigned div=-1
        if dr in old_c_all_r or tr in overflow_for_sd_or_ecc:
            prio = 0
        elif du in (COMP_ECC_PAR, COMP_PROM_POOL) or du in ECC_UIDS:
            prio = 1
        elif dr < 0:
            prio = 2
        else:
            continue
        lower_pool.append((prio, tr, tuid, rep, team_pl_cnt[tr], team_xy(tr)))

    # Top up Serie D groups with < 18 teams using geographically closest highest-priority lower_pool clubs
    for sd_u in SERIE_D_UIDS:
        need = 18 - len(sd_want[sd_u])
        if need <= 0: continue
        clat, clon = sd_centroids[sd_u]
        scored = []
        for prio, tr, tuid, rep, pc, xy in lower_pool:
            if tr in assigned_tr: continue
            d2 = ((xy[0] - clat) ** 2 + ((xy[1] - clon) * 0.72) ** 2) if xy else 99.0
            scored.append((prio, d2 - min(pc, 16) * 0.03 - rep * 0.0002, -rep, tr))
        scored.sort()
        for _, _, _, tr in scored[:need]:
            sd_want[sd_u].append(tr)
            new_div[tr] = comp_u2r[sd_u]
            assigned_tr.add(tr)
        assert len(sd_want[sd_u]) == 18, f"Serie D {sd_u} got {len(sd_want[sd_u])} != 18"

    # Populate Eccellenza (9 x 18 = 162) geographically matched to each macro-region's Serie D centroid!
    ecc_want = defaultdict(list)
    for eu, sd_u, sc_u, sz, ln, sn, c3 in ECC_9_SPEC:
        clat, clon = sd_centroids[sd_u]
        scored = []
        for prio, tr, tuid, rep, pc, xy in lower_pool:
            if tr in assigned_tr: continue
            d2 = ((xy[0] - clat) ** 2 + ((xy[1] - clon) * 0.72) ** 2) if xy else 99.0
            # Strongly favor geographic accuracy + existing players + club reputation
            scored.append((0 if prio <= 1 else 1, d2 - min(pc, 16) * 0.04 - rep * 0.00015, -rep, tr))
        scored.sort()
        for _, _, _, tr in scored[:sz]:
            ecc_want[eu].append(tr)
            new_div[tr] = comp_u2r[eu]
            assigned_tr.add(tr)
        assert len(ecc_want[eu]) == sz, f"Eccellenza {eu} got {len(ecc_want[eu])} != {sz}"

    # Populate Promozione Pool (1970000085): ALL remaining old C1/C2/1400399/Prom clubs + top 220 unassigned div=-1 clubs (with players/rep)
    prom_r = comp_u2r[COMP_PROM_POOL]
    prom_trs = []
    unassigned_extra = []
    for prio, tr, tuid, rep, pc, xy in lower_pool:
        if tr in assigned_tr: continue
        if prio <= 1:
            new_div[tr] = prom_r; assigned_tr.add(tr); prom_trs.append(tr)
        else:
            unassigned_extra.append((-pc, -rep, tr))
    unassigned_extra.sort()
    target_prom = max(260, len(prom_trs))
    for _, _, tr in unassigned_extra[:max(0, target_prom - len(prom_trs))]:
        new_div[tr] = prom_r; assigned_tr.add(tr); prom_trs.append(tr)

    # Verify ZERO teams remain in retired C2 (145430, 37, 38) or parent 1400399 / 831597 / 145429
    retired_r = {comp_u2r[u] for u in (COMP_OLD_C2_PAR, COMP_OLD_C2B, COMP_OLD_C2C, COMP_ECC_PAR, COMP_SERIE_D_PAR, COMP_SERIE_C_PAR)}
    for tr, (tuid, dr, rep, sr, orid) in team_meta.items():
        if tr not in new_div:
            if dr in retired_r:
                new_div[tr] = prom_r; prom_trs.append(tr)
            else:
                new_div[tr] = dr

    print(f"[3/6] Pyramid placed: A=20 | B=20 | C=3x20(60) | D=9x18(162) | Ecc=9x18(162) | PromPool={len(prom_trs)}")

    # 5. Set 3-tier CLUB+0x184 regional lists [(3, Serie C), (4, Serie D), (5, Eccellenza)] on ALL active Italian clubs!
    sd_to_ecc = {sd: eu for eu, sd, _, _, _, _, _ in ECC_9_SPEC}
    sd_pts = [(sd_centroids[sd], sd) for sd in SERIE_D_UIDS]

    def nearest_sd(xy):
        best, bd = SERIE_D_UIDS[0], 1e18
        for (la, lo), sd in sd_pts:
            d = (la - xy[0]) ** 2 + ((lo - xy[1]) * 0.72) ** 2
            if d < bd:
                bd, best = d, sd
        return best

    reg_ok = 0
    for crid in ita_active_club_rids:
        tr = club_main_tr.get(crid)
        if tr is None: continue
        du = comp_r2u.get(new_div.get(tr, team_meta[tr][1]), -1)
        xy = team_xy(tr)
        if du in SERIE_D_UIDS:
            sd_u = du
            sc_u = SERIE_D_TO_C[sd_u]
            ec_u = sd_to_ecc[sd_u]
        elif du in ECC_TO_D:
            ec_u = du
            sd_u = ECC_TO_D[ec_u]
            sc_u = ECC_TO_C[ec_u]
        elif du in (COMP_SERIE_CA, COMP_SERIE_CB, COMP_SERIE_CC):
            sc_u = du
            # pick nearest Serie D group belonging to this Serie C group if xy known
            cands = [(sd_centroids[s], s) for s in SERIE_D_UIDS if SERIE_D_TO_C[s] == sc_u]
            if xy:
                sd_u = min(cands, key=lambda p: (p[0][0] - xy[0]) ** 2 + ((p[0][1] - xy[1]) * 0.72) ** 2)[1]
            else:
                sd_u = cands[0][1]
            ec_u = sd_to_ecc[sd_u]
        else:
            sd_u = nearest_sd(xy) if xy else SERIE_D_UIDS[0]
            sc_u = SERIE_D_TO_C[sd_u]
            ec_u = sd_to_ecc[sd_u]

        raw = S["club"][crid][3]
        p, ln = club_region_list_span(raw)
        new_blk = (struct.pack("<b", 3) +
                   struct.pack("<Bi", REGION_TYPE_SC,  sc_u) +
                   struct.pack("<Bi", REGION_TYPE_SD,  sd_u) +
                   struct.pack("<Bi", REGION_TYPE_ECC, ec_u))
        S["club"][crid][3] = bytearray(raw[:p] + new_blk + raw[p + ln:])
        reg_ok += 1
    print(f"[4/6] Updated CLUB+0x184 3-tier regional lists (Serie C + Serie D + Eccellenza) on {reg_ok} Italian clubs")

    # 6. Ensure >= 16 real players on EVERY club in Serie C (60), Serie D (162), and Eccellenza (162)!
    playable_tiers = set(SERIE_C_2024_25.keys()) | set(SERIE_D_UIDS) | set(ECC_UIDS)
    deficits = []
    for tr, dr in sorted(new_div.items()):
        du = comp_r2u.get(dr, -1)
        if du not in playable_tiers: continue
        tuid, _, rep, _, orid = team_meta[tr]
        cc = team_pl_cnt[tr]
        if cc < MIN_SQUAD_PLAYABLE:
            deficits.append((tr, orid, tuid, du, cc, MIN_SQUAD_PLAYABLE - cc))

    fa_assign = {}  # rs -> (tr, orid, re_, a8_off, c0, p_rid)
    team_squad_adds = defaultdict(list)
    fa_idx = 0
    synth_jobs = []
    for tr, orid, tuid, du, cc, need in deficits:
        got_fa = 0
        # Give up to 2 real Italian FAs per deficit club, rest clean synthesized young Italian amateurs
        for _ in range(min(need, 2)):
            if fa_idx < len(ita_fa_pool):
                ca, dob_y, rs, re_, a8_off, c0, p_rid, p_uid = ita_fa_pool[fa_idx]
                fa_idx += 1
                fa_assign[rs] = (tr, orid, re_, a8_off, c0, p_rid)
                team_squad_adds[tr].append(p_rid)
                got_fa += 1
        for k in range(need - got_fa):
            synth_jobs.append((tr, orid, du, (cc + got_fa + k) % len(SQUAD16_POSITIONS)))

    n_synth = len(synth_jobs)
    next_uid_start = max(GEN_UID_START, max_p_uid + 1000)
    assert next_uid_start + n_synth < 2_000_000_000, "Synth person UID overflow!"
    for k, (tr, orid, du, pos_slot) in enumerate(synth_jobs):
        team_squad_adds[tr].append(c_ppl + k)

    print(f"[5/6] Squad fill: U23_moves={len(u23_moves)} | deficit_clubs={len(deficits)} | FAs={len(fa_assign)} | synth={n_synth} (UIDs {next_uid_start}..{next_uid_start+max(0,n_synth-1)})")

    # Strict table sort verification before writing
    for tname in ("comp", "club"):
        su = [r[1] for r in S[tname]]
        cu = [r[1] for r in C[tname]]
        assert su == sorted(su) and len(set(su)) == len(su) and su == cu and su[-1] < 2_000_000_000, f"{tname} UID invariant failed!"
    tu = [r[1] for r in T]
    assert tu == sorted(tu) and len(set(tu)) == len(tu) and tu[-1] < 2_000_000_000, "team UID invariant failed!"

    if not args.apply:
        print(f"[DRY-RUN] ALL Italy 2024/25 checks PASS in {time.time() - t0:.2f}s (zero files modified)")
        return

    # Apply division updates + squad_rids updates on T
    for rec in T:
        if rec[2] != 10: continue
        tr = rec[0]
        div_changed = (tr in new_div and new_div[tr] != team_meta[tr][1])
        sq_changed  = (tr in u23_squad_adds or tr in parent_squad_rems or tr in team_squad_adds)
        if not (div_changed or sq_changed):
            continue
        kwargs = {}
        if div_changed:
            kwargs["div_rid"] = new_div[tr]
            kwargs["last_div_rid"] = new_div[tr]
        if sq_changed:
            cur_sq = extract_team_squad_rids(rec[3])
            rem_set = parent_squad_rems.get(tr, set())
            new_sq = [p for p in cur_sq if p not in rem_set]
            seen_sq = set(new_sq)
            for p in u23_squad_adds.get(tr, []) + team_squad_adds.get(tr, []):
                if p not in seen_sq:
                    new_sq.append(p); seen_sq.add(p)
            kwargs["squad_rids"] = new_sq
        rec[3] = bytearray(conv.rewrite_fm06_team_base(rec[3], **kwargs))

    # Write server_db.dat & client_db.dat atomically
    cli = bytearray(cli_hdr)
    for name, _ in spec:
        cli += struct.pack("<i", len(C[name]))
        for r in C[name]: cli += r[3]
    cli += cli_tail

    srv = bytearray(srv_hdr)
    for name, _ in spec:
        srv += struct.pack("<i", len(S[name]))
        for r in S[name]: srv += r[3]
    srv += struct.pack("<i", len(T))
    for r in T: srv += r[3]
    srv += srv_tail

    for fname, buf in (("server_db.dat", srv), ("client_db.dat", cli)):
        dst = os.path.join(args.db, fname)
        with open(dst + ".tmp", "wb") as f: f.write(buf)
        os.replace(dst + ".tmp", dst)

    # Update lang_db.dat across ALL language blocks (comp names + 3 new U23 clubs)
    lang_path = os.path.join(args.db, "lang_db.dat")
    lraw = open(lang_path, "rb").read()
    rl = conv.Reader(lraw); lhdr = rl.raw(9); nblk = rl.u8()
    toc = [(rl.i32(), rl.i32()) for _ in range(nblk)]
    blocks = []
    for lid, rel in toc:
        blk, _ = conv.parse_fm06_lang_block(lraw, rel + 9)
        by_cu = {row[0]: row for row in blk["comp"]}
        for cu, (ln, sn, l3) in RENAME_COMPS.items():
            if cu in by_cu:
                by_cu[cu][1] = (ln, 0); by_cu[cu][3] = (sn, 0); by_cu[cu][5] = (l3, 0)
            else:
                blk["comp"].append([cu, (ln, 0), 0, (sn, 0), 0, (l3, 0)])
        for eu, sd, sc, sz, ln, sn, c3 in ECC_9_SPEC:
            if eu in by_cu:
                by_cu[eu][1] = (ln, 0); by_cu[eu][3] = (sn, 0); by_cu[eu][5] = (c3, 0)
            else:
                blk["comp"].append([eu, (ln, 0), 0, (sn, 0), 0, (c3, 0)])
        if COMP_PROM_POOL not in by_cu:
            blk["comp"].append([COMP_PROM_POOL, ("Promozione", 0), 0, ("Promozione", 0), 0, ("PRM", 0)])
        blk["comp"].sort(key=lambda row: row[0])

        by_clu = {row[0]: row for row in blk["club"]}
        for u_uid, _, _, _, ln, sn, c6 in U23_NEW_CLUBS:
            row_val = [u_uid, (ln, 0), 0, (sn, 0), 0, (c6, 0), 0, ("", None), 0, ("", None)]
            if u_uid in by_clu:
                by_clu[u_uid][:] = row_val
            else:
                blk["club"].append(row_val)
        blk["club"].sort(key=lambda row: row[0])
        blocks.append((lid, conv.write_fm06_lang_block(blk)))

    lout = bytearray(lhdr); lout.append(len(blocks)); cur = 1 + len(blocks) * 8
    for lid, b in blocks:
        lout += struct.pack("<ii", lid, cur); cur += len(b)
    for _, b in blocks: lout += b
    with open(lang_path + ".tmp", "wb") as f: f.write(lout)
    os.replace(lang_path + ".tmp", lang_path)

    # Update people_db.dat (in-place U23 reassignments + FA assignments + clean synthesized amateurs at ita_run_end)
    tmpl_raw, pl_rel, pb_rel, a8_rel, pd_rel, c0_rel, tail_rel, cl_job = compact_tmpl
    ct_tmpl = tmpl_raw[c0_rel : c0_rel + 70]
    t_a_tmpl = struct.unpack_from("<h", tmpl_raw, tail_rel)[0]

    synth_b1, synth_b2, synth_b3 = bytearray(), bytearray(), bytearray()
    n_fn, n_sn = len(ita_fn_rids), len(ita_sn_rids)
    for k, (tr, orid, du, pos_slot) in enumerate(synth_jobs):
        new_rid     = c_ppl + k
        new_pd_rid  = c_pd + k
        new_pld_rid = c_pld + k
        new_uid     = next_uid_start + k

        h = det_hash(new_uid, tr ^ du)
        dob_y = 1998 + (h % 9)
        dob_d = 1 + ((h >> 4) % 360)
        ca    = (38 if du in SERIE_D_UIDS else 22) + ((h >> 12) % 30)
        pa    = min(88, ca + 10 + ((h >> 18) % 16))
        rep   = ca * 26
        fn_r  = ita_fn_rids[det_hash(new_uid, 0x1111) % n_fn]
        sn_r  = ita_sn_rids[det_hash(new_uid, 0x2222) % n_sn]

        rec_b = bytearray(tmpl_raw)
        struct.pack_into("<i", rec_b, 0, new_rid)
        struct.pack_into("<hhhhhi", rec_b, pl_rel, rep, rep, 0, ca, pa, new_pld_rid)
        struct.pack_into("<iiiihH", rec_b, pb_rel, fn_r, sn_r, -1, 0, dob_d, dob_y)
        struct.pack_into("<i", rec_b, a8_rel, -1)
        struct.pack_into("<iBhH", rec_b, a8_rel + 8, -1, 0, 0, 1900)
        struct.pack_into("<iBhH", rec_b, a8_rel + 17, tr, cl_job, 181, 2024)
        struct.pack_into("<ii", rec_b, pd_rel, new_pd_rid, -1)
        cb = c0_rel + 70 - 38
        struct.pack_into("<i",  rec_b, cb + 5,  orid)
        struct.pack_into("<i",  rec_b, cb + 9,  0)
        struct.pack_into("<hH", rec_b, cb + 13, 180, 2026)
        struct.pack_into("<hH", rec_b, cb + 27, 181, 2024)
        struct.pack_into("<hii", rec_b, tail_rel, t_a_tmpl, new_rid, new_uid)

        synth_b1.extend(rec_b)
        synth_b2.extend(build_synth_pdata(new_uid, new_pd_rid))
        synth_b3.extend(build_synth_pldata(new_uid, ca, dob_y, SQUAD16_POSITIONS[pos_slot], new_pld_rid))

    # Merge u23_moves + fa_assign sorted by rs
    all_mods = {}
    for rs, v in u23_moves.items():
        all_mods[rs] = ("u23", v)
    for rs, v in fa_assign.items():
        all_mods[rs] = ("fa", v)

    out_chunks = [hdr9 + struct.pack("<iiii", c_ppl + n_synth, c_pd + n_synth, c_pld + n_synth, c_npd)]
    cursor = 25
    inserted_synth = False
    for rs in sorted(all_mods.keys()):
        if not inserted_synth and rs >= ita_run_end:
            out_chunks.append(pdat[cursor:ita_run_end])
            out_chunks.append(synth_b1)
            cursor = ita_run_end
            inserted_synth = True
        kind, v = all_mods[rs]
        if kind == "u23":
            new_tr, new_cr, re_, a8_off, c0, _, _ = v
            out_chunks.append(pdat[cursor:rs])
            rec_b = bytearray(pdat[rs:re_])
            rel_a8 = a8_off - rs
            rel_c0 = c0 - rs
            struct.pack_into("<i", rec_b, rel_a8 + 17, new_tr)
            cb = rel_c0 + 70 - 38
            struct.pack_into("<i", rec_b, cb + 5, new_cr)
            out_chunks.append(rec_b)
            cursor = re_
        else:
            tr, orid, re_, a8_off, c0, _ = v
            out_chunks.append(pdat[cursor:rs])
            rec_b = bytearray(pdat[rs:re_])
            rel_a8 = a8_off - rs
            rel_cs = c0 - rs
            struct.pack_into("<iBhH", rec_b, rel_a8 + 17, tr, cl_job, 181, 2024)
            rec_b[rel_cs - 1] = 1
            ct_b = bytearray(ct_tmpl)
            cb = len(ct_b) - 38
            struct.pack_into("<i",  ct_b, cb + 5,  orid)
            struct.pack_into("<i",  ct_b, cb + 9,  0)
            struct.pack_into("<hH", ct_b, cb + 13, 180, 2026)
            struct.pack_into("<hH", ct_b, cb + 27, 181, 2024)
            rec_b[rel_cs:rel_cs] = ct_b
            out_chunks.append(rec_b)
            cursor = re_
    if not inserted_synth:
        out_chunks.append(pdat[cursor:ita_run_end])
        out_chunks.append(synth_b1)
        cursor = ita_run_end
    out_chunks.append(pdat[cursor:b2_off])
    out_chunks.append(struct.pack("<i", c_pd + n_synth))
    out_chunks.append(pdat[b2_off + 4 : b3_off])
    out_chunks.append(synth_b2)
    out_chunks.append(struct.pack("<i", c_pld + n_synth))
    out_chunks.append(pdat[b3_off + 4 : b4_off])
    out_chunks.append(synth_b3)
    out_chunks.append(pdat[b4_off:])

    with open(ppl_path + ".tmp", "wb") as f:
        for ch in out_chunks: f.write(ch)
    os.replace(ppl_path + ".tmp", ppl_path)

    print(f"[6/6] Applied Italy 2024/25 5-tier pyramid (A/B/C/D/Eccellenza + Promozione Pool) in {time.time() - t0:.2f}s!")


if __name__ == "__main__":
    main()
