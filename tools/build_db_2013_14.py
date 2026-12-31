#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
build_db_2013_14.py -- Clean-Room CC0 Classic 2013/14 Isolated Profile Builder
==============================================================================
Builds an isolated classic 2013/14 profile (data/db_profiles/2013_14/) strictly from:
  - Read-only stock FM 2006 (6.0.2f72973) database skeleton (exact FM06 binary tables,
    division team counts, rule groups, and valid national stadiums);
  - Read-only native FM 2014 (1400/fm) database (auto-resolved under ~/Documents/fm/2014
    or explicit --fm14-db, strictly READ-ONLY);
  - Read-only 5-era historical_master.sqlite (for cross-era sustained peak_ca calibration
    and 2014..2026 historical youth regens export — 1998+ waves ONLY, zero dupes!).

Key guarantees:
  - ZERO writes to stock DB, FM 2014 source DB, 2005/06, 2008/09, 2024/25, 2026/27, or any .exe.
  - Serbia (802), Montenegro (68002127), AND Gibraltar (68002129, UEFA May 2013, Victoria Stadium)
    ALL active Day 1 (clean TEAM_NAT+0x4C/+0x50, real squads), while Kosovo (68002128) remains
    dormant (fifa_member=0, cont_rid=-1) until May 2016 (2016/17 -> 2017/18 UEFA).
  - Imports RB Leipzig (91013388) + 10 real 2013/14 Gibraltar Premier Division clubs (sorted UIDs >
    67M preserving 100% sorted-table invariant and 0 rid shift!).
  - Exact 2013/14 club rosters, managers/staff, promotions/relegations preserving stock division
    counts, <= 1 Chairman per club, 0 role-less NT staff, valid contracts (>= 2014-06-30), authentic
    pl_hist career history through 2012/13, COMP_HISTORY trimmed strictly <= 2013 (Bayern 2013 UCL,
    Chelsea 2013 UEL, etc.), Year-1 UCL (74) + UEL (117) with ZERO Intertoto (abolished 2008),
    balanced CA/PA across all 13 elite + 13 young star 2013/14 anchors, 0 zero/broken GKs,
    0 Cyrillic club/comp names (RU UI/nations intact), 0 active FAKE_NATIONAL_TEAM=1 lines.
  - Exports regens_2013_14.json + regens_2013_14.bin (HREG v1, 2014..2026, dob >= 1998) with
    ZERO duplicates against the 2013/14 database.
"""

import argparse
import collections
import json
import os
import shutil
import sqlite3
import statistics
import struct
import sys
import time

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
if SCRIPT_DIR not in sys.path:
    sys.path.insert(0, SCRIPT_DIR)

import ingest_fm_db as ing
import build_db_2005_06 as b05
import build_db_2008_09 as b08
import fm_source_paths as fmsp

START_YEAR      = 2013
MIN_EXPIRY_YEAR = 2014
MIN_EXPIRY_DOY  = 180  # June 30, 2014

UID_SRB          = 802
UID_MONTENEGRO   = 68002127
UID_KOSOVO       = 68002128
UID_GIBRALTAR    = 68002129
UID_STAD_VICTORIA = 68002130  # Clean Victoria Stadium (Gibraltar, cap 5,000, > max stock stadium UID 67,000,123)
UID_RB_LEIPZIG   = 91013388   # Native FM14 RasenBallsport Leipzig UID (> max stock club UID 67,000,122)

# Top 10 real 2013/14 Gibraltar clubs (mapped to 1.8B sorted band > 67M so FM06 table stays 100% sorted!)
GIB_CLUBS_2013 = [
    # (fm14_uid, fm06_sorted_uid, long_name, short_name, rep)
    (36500000, 1836500000, "Gibraltar United FC",         "Gibraltar Utd",    350),
    (36500001, 1836500001, "Manchester 62 FC",            "Manchester 62",    650),
    (36500002, 1836500002, "St Joseph's FC",              "St Joseph's",      650),
    (36500003, 1836500003, "Glacis United FC",            "Glacis Utd",       550),
    (36500004, 1836500004, "Lincoln Red Imps FC",         "Lincoln",          850),
    (36500005, 1836500005, "Laguna FC",                   "Laguna",           320),
    (36500008, 1836500008, "Lions Gibraltar FC",          "Lions Gibraltar",  450),
    (36500009, 1836500009, "College Europa FC",           "College Europa",   500),
    (36500015, 1836500015, "Lynx FC",                     "Lynx",             500),
    (36500024, 1836500024, "Gibraltar Phoenix FC",        "Gibraltar Phoenix", 420),
]
FM14_GIB_CLUB_REMAP = {fm14_u: fm06_u for fm14_u, fm06_u, *_ in GIB_CLUBS_2013}

FM06_JOB_NONE      = 0
FM06_JOB_PLAYER    = 1
FM06_JOB_COACH     = 2
FM06_JOB_CHAIRMAN  = 4
FM06_JOB_DIRECTOR  = 6
FM06_JOB_MAN_DIR   = 8
FM06_JOB_DOF       = 10
FM06_JOB_PHYSIO    = 12
FM06_JOB_SCOUT     = 14
FM06_JOB_MANAGER   = 16
FM06_JOB_ASST_MGR  = 20

# 13 Elite 2013/14 World-Class Anchors (CA 180..196, PA 185..198) + key 2013/14 stars
ELITE_PLAYER_ANCHORS_2013 = {
    7458500:  (196, 198),  # Lionel Messi (2012/13 46 La Liga goals)
    735216:   (195, 197),  # Cristiano Ronaldo (2013 Ballon d'Or)
    824041:   (184, 188),  # Andres Iniesta
    8426264:  (184, 186),  # Franck Ribery (2013 UEFA Best Player in Europe)
    142173:   (183, 189),  # Zlatan Ibrahimovic (PSG)
    8718372:  (183, 191),  # Manuel Neuer (Bayern)
    850881:   (182, 187),  # Arjen Robben (Bayern UCL final hero)
    890613:   (182, 185),  # Philipp Lahm (Bayern captain)
    78000335: (181, 188),  # Luis Suarez (Liverpool)
    5132312:  (181, 188),  # Gareth Bale (Real Madrid)
    957002:   (181, 189),  # Sergio Aguero (Man City)
    719601:   (180, 189),  # Robert Lewandowski (Borussia Dortmund)
    18004418: (180, 188),  # Eden Hazard (Chelsea)
    # 13 Iconic 2013/14 Young Stars (age-appropriate 2013 CA + 5-era calibrated PA)
    19024412: (172, 192),  # Neymar (Barcelona, age 21)
    85028014: (155, 187),  # Paul Pogba (Juventus, age 20)
    43026579: (146, 178),  # Marco Verratti (PSG, age 20)
    85075627: (156, 182),  # Raphael Varane (Real Madrid, age 20)
    18026122: (166, 186),  # Thibaut Courtois (Chelsea/Atletico, age 21)
    16010162: (158, 180),  # David Alaba (Bayern, age 21)
    35017438: (166, 184),  # Mario Gotze (Bayern, age 21)
    67103537: (164, 182),  # Isco (Real Madrid, age 21)
    28054109: (128, 180),  # Raheem Sterling (Liverpool, age 18)
    18004457: (148, 189),  # Kevin De Bruyne (Chelsea, age 22)
    18007344: (150, 176),  # Romelu Lukaku (Chelsea, age 20)
    28049320: (126, 188),  # Harry Kane (Tottenham, age 19 -> 5-era world-class PA!)
    98028755: (132, 187),  # Mohamed Salah (FC Basel, age 21 -> 5-era world-class PA!)
}

# Authentic 2013/14 elite manager anchors
ELITE_MANAGER_ANCHORS_2013 = {
    1120:    (187, 196),  # Pep Guardiola (Bayern Munich)
    4211801: (187, 195),  # Jose Mourinho (Chelsea)
    20178:   (185, 193),  # Carlo Ancelotti (Real Madrid, FM14 UID)
    703417:  (185, 193),  # Carlo Ancelotti (legacy UID alias)
    2020187: (182, 192),  # Arsene Wenger (Arsenal)
    8710018: (180, 194),  # Jurgen Klopp (Borussia Dortmund)
    4203246: (178, 186),  # Rafa Benitez (Napoli)
    703165:  (177, 186),  # Marcello Lippi
    2020189: (176, 185),  # Guus Hiddink
}

# Authentic 2013/14 English/Latin Competition Real Names (start_year=2013):
#   UEFA Champions League (32-team classic), UEFA Europa League (renamed 2009),
#   NO Intertoto (abolished 2008), FIFA Confederations Cup (2013 Brazil -> 2017 Russia),
#   FIFA Club World Cup, Football League Cup (becomes EFL Cup 2016),
#   Serbian SuperLiga, Prva CFL Montenegro.
REAL_2013_14_COMP_NAMES = dict(b08.REAL_2008_09_COMP_NAMES)
REAL_2013_14_COMP_NAMES.update({
    1301394: ("UEFA Champions League",  "Champions League",   "UCL"),
    1301396: ("UEFA Europa League",     "Europa League",      "UEL"),
    1301398: ("UEFA Intertoto Cup",     "Intertoto Cup",      "UIC"),
    131306:  ("FIFA Confederations Cup","Confederations Cup", "FCC"),
    121092:  ("FIFA Club World Cup",    "Club World Cup",     "CWC"),
    1301427: ("Football League Cup",    "League Cup",         "LC"),
    132321:  ("Serbian SuperLiga",      "SuperLiga",          "SSL"),
    5745020: ("Prva CFL Montenegro",    "Prva CFL",           "MNE"),
    60:      ("Primeira Liga",          "Primeira Liga",      "PL"),
    45:      ("Scottish Premiership",   "Premiership",        "SPFL"),
    16:      ("Ligue 1",                "Ligue 1",            "L1"),
    22:      ("Bundesliga",             "Bundesliga",         "BL"),
    32:      ("Serie A",                "Serie A",            "SA"),
    11:      ("Premier League",         "Premier League",     "EPL"),
    67:      ("La Liga",                "La Liga",            "LL"),
})

REAL_2013_14_CLUB_NAMES = dict(b08.REAL_2008_09_CLUB_NAMES)
REAL_2013_14_CLUB_NAMES.update({
    1150:    ("S.S.C. Napoli",              "Napoli"),
    1908:    ("New York Red Bulls",         "NY Red Bulls"),
    5603779: ("FC Wacker Innsbruck",        "Wacker Innsbruck"),
    1906:    ("Sporting Kansas City",       "Sporting KC"),
    1062:    ("Videoton FC",                "Videoton"),
    130343:  ("Istanbul Buyuksehir Bld.",   "Istanbul BB"),
    879226:  ("TSG 1899 Hoffenheim",        "Hoffenheim"),
    868:     ("Paris Saint-Germain",        "Paris SG"),
    91013388: ("RB Leipzig",                "RB Leipzig"),
})

RU_NATION_NAMES_2013 = dict(b08.RU_NATION_NAMES_2008)

FM14_TO_FM06_COMP_ALIAS = {
    51002641: 1301417,  # CONCACAF Champions League -> North American Champions Cup
}

# Curated authentic youth academies for 2014..2026 regens (dob >= 1998, verified FM06 club UIDs)
CURATED_DEBUT_CLUB_UIDS_2013 = dict(b08.CURATED_DEBUT_CLUB_UIDS_2008)
CURATED_DEBUT_CLUB_UIDS_2013.update({
    85139014: 826,   # Kylian Mbappe -> AS Monaco
    29179241: 1300426,  # Erling Haaland -> Bryne/Molde (fallback Norway)
})

ABOLISHED_COMP_UIDS = {1301408, 109135}
UID_COMP_SMR_D1     = 1300021
clamp = b05.clamp


def build_cloned_stadium_rec(tpl_raw, is_server, new_rid, new_uid, city_rid, cap=5000, seated=3500):
    """Clone an FM 2006 STADIUM record cleanly with exact STADIUM::load (0x00A93903) byte layout!
    Server (49B):
      [0] u8 tag, [1..5] i32 cap, [5..9] i32 seated, [9..13] i32 exp_cap,
      [13] u8 flag, [14..18] i32 owner_club_rid (-1 = municipal), [18] u8 flag,
      [19..23] i32 used_cap, [23..32] pitch dims & flags,
      [32] u8 flag, [33..37] i32 city_rid, [37..41] i32 nearby_stad_rid (-1),
      [41..45] i32 rid, [45..49] i32 uid.
    Client (18B):
      [0] u8 tag, [1] u8 flag, [2..6] i32 city_rid, [6..10] i32 nearby_stad_rid (-1),
      [10..14] i32 rid, [14..18] i32 uid.
    """
    ba = bytearray(tpl_raw)
    if is_server:
        assert len(ba) == 49, f"Unexpected server stadium len {len(ba)}"
        struct.pack_into("<iii", ba, 1, cap, seated, cap)
        struct.pack_into("<i", ba, 14, -1)        # owner_club_rid = -1 (MUST NOT be garbage!)
        struct.pack_into("<i", ba, 19, cap)       # used_capacity
        struct.pack_into("<ii", ba, 33, city_rid, -1)  # city_rid, nearby_stad_rid
        struct.pack_into("<ii", ba, 41, new_rid, new_uid)
    else:
        assert len(ba) == 18, f"Unexpected client stadium len {len(ba)}"
        struct.pack_into("<ii", ba, 2, city_rid, -1)
        struct.pack_into("<ii", ba, 10, new_rid, new_uid)
    return bytes(ba)


def build_cloned_club_rec(tpl_raw, is_server, new_rid, new_uid, nat_rid,
                          team_rids, long_nm, short_nm, train=10, youth=10):
    """Clone a stock FM 2006 CLUB record cleanly with new rid/uid/nation/teams/strings (0 dangling FKs!)."""
    r = ing.Reader(tpl_raw)
    tag = r.u8()
    r.i32()  # orig_nat
    bc8 = r.u8(); nick1 = r.string(); bd8 = r.u8(); nick2 = r.string()
    _tr = r.u8(); _yt = r.u8(); yr = r.u16(); _bn = r.i32()

    out = bytearray([tag])
    out.extend(struct.pack("<iB", nat_rid, bc8))
    b05.w_fm06_str(out, "", 0)
    out.append(bd8)
    b05.w_fm06_str(out, "", 0)
    out.extend(struct.pack("<BBHi", clamp(train, 1, 20), clamp(youth, 1, 20), yr, nat_rid))

    if is_server:
        srv25 = bytearray(r.raw(25))
        struct.pack_into("<i", srv25, 15, -1)  # chairman = -1
        struct.pack_into("<i", srv25, 20, -1)  # captain  = -1
        out.extend(srv25)
        # directors = 0, scouts = 0
        n100 = r.i8()
        if n100 > 0: r.raw(n100 * 4)
        out.extend(struct.pack("<b", 0))
        n10c = r.i8()
        if n10c > 0: r.raw(n10c * 4)
        out.extend(struct.pack("<b", 0))
        # finance block (keep clean template)
        p_fin0 = r.p
        ft = r.i8()
        if ft == 0: r.raw(13)
        elif ft == 1:
            r.raw(22 * 4 + 2 + 8 * 4 + 4 * 96 + 28 + 4)
            n244 = r.i8()
            if n244 > 0: r.raw(n244 * 96)
            n254 = r.i8()
            if n254 > 0: r.raw(n254 * 20)
            r.raw(17)
        if r.i32() != 0: r.raw(13)
        n160 = r.i16()
        if n160 > 0: r.raw(n160 * 4)
        out.extend(tpl_raw[p_fin0:r.p])
        # records (n124) = 0
        n124 = r.i16()
        for _ in range(max(0, n124)): ing._skip_kit(r, r.u8())
        out.extend(struct.pack("<h", 0))
        # mid block (clear links)
        n130 = r.i8()
        if n130 > 0: r.raw(n130 * 6)
        b18 = r.raw(18)
        n150 = r.i16()
        if n150 > 0: r.raw(n150 * 4)
        n170 = r.i8()
        if n170 > 0: r.raw(n170 * 5)
        n184 = r.i8()
        if n184 > 0: r.raw(n184 * 5)
        if r.u8():
            r.raw(10)
            n190 = r.i8()
            if n190 > 0: r.raw(n190 * 4)
        b18_2 = r.raw(18)
        out.extend(struct.pack("<b", 0))
        out.extend(b18)
        out.extend(struct.pack("<hbbB", 0, 0, 0, 0))
        out.extend(b18_2)

    tc3 = r.raw(3)
    _s1 = r.string(); _s2 = r.string()
    out.extend(tc3)
    b05.w_fm06_str(out, long_nm, 0)
    b05.w_fm06_str(out, short_nm, 0)
    n_col = r.i8()
    cols_raw = r.raw(max(0, n_col) * 7)
    out.extend(struct.pack("<b", n_col))
    if n_col > 0:
        out.extend(cols_raw)

    if is_server:
        n64 = r.i8()
        if n64 > 0: r.raw(n64 * 4)
        out.extend(struct.pack("<b", len(team_rids)))
        for tid in team_rids:
            out.extend(struct.pack("<i", tid))
        n70 = r.i8()
        if n70 > 0: r.raw(n70 * 8)
        out.extend(struct.pack("<b", 0))
        n8c = r.i16()
        if n8c > 0: r.raw(n8c * 12)
        b17 = r.raw(17)
        out.extend(struct.pack("<h", 0))
        out.extend(b17)
        n7c = r.i8()
        n7c_raw = r.raw(max(0, n7c) * 11)
        out.extend(struct.pack("<b", n7c))
        if n7c > 0:
            out.extend(n7c_raw)

    r.i32(); r.i32()
    out.extend(struct.pack("<ii", new_rid, new_uid))
    assert r.p == len(tpl_raw), f"Club clone parse mismatch {r.p} != {len(tpl_raw)}"
    return bytes(out)


def balance_player_2013(uid, dob_y, ca, pa, wrep, master_info):
    if uid in ELITE_PLAYER_ANCHORS_2013:
        ac, ap = ELITE_PLAYER_ANCHORS_2013[uid]
        return (ac if ca > 0 else ca), ap

    new_ca = ca
    new_pa = pa
    sust_ca = master_info[0] if master_info else 0
    era_cnt = master_info[2] if master_info else 1
    peak_pa = master_info[3] if (master_info and len(master_info) > 3) else 0

    # Gentle upper-tail CA compression > 132 (keeps world-class 168..184, avoids mid-tier inflation)
    if ca > 132:
        comp = 132 + int(round((ca - 132) * 0.90))
        if dob_y >= 1991 and era_cnt >= 2 and sust_ca > comp:
            comp = int(round(0.72 * comp + 0.28 * min(sust_ca, 182)))
        new_ca = clamp(comp, 1, 184)

    if pa > 145:
        comp_pa = 145 + int(round((pa - 145) * 0.88))
        if dob_y >= 1991 and era_cnt >= 2 and (sust_ca >= 152 or peak_pa >= 174):
            comp_pa = max(comp_pa, clamp(max(sust_ca + 7, int(round(peak_pa * 0.96))), 162, 189))
        new_pa = clamp(comp_pa, 1, 191)
    elif pa == -9:
        if ca < 95 and wrep < 75 and sust_ca < 145 and peak_pa < 168:
            new_pa = -8
        elif dob_y >= 1992 and era_cnt >= 2 and peak_pa >= 178:
            new_pa = clamp(max(sust_ca + 8, int(round(peak_pa * 0.96))), 170, 189)
    elif pa in (-8, -7, -6):
        if dob_y >= 1991 and era_cnt >= 2 and (sust_ca >= 152 or peak_pa >= 174):
            new_pa = clamp(max(sust_ca + 10, int(round(peak_pa * 0.96))), 168, 189)

    if new_pa > 0 and new_ca > new_pa:
        new_pa = new_ca
    return new_ca, new_pa


def balance_staff_2013(uid, ca, pa, wrep, job_role):
    if uid in ELITE_MANAGER_ANCHORS_2013:
        return ELITE_MANAGER_ANCHORS_2013[uid]
    new_ca = ca
    new_pa = pa
    is_mgr = (job_role in (FM06_JOB_MANAGER, FM06_JOB_MANAGER | 1))
    if ca > 125:
        factor = 0.86 if is_mgr else 0.80
        cap_ca = 183 if (is_mgr and wrep >= 160) else (176 if is_mgr else 168)
        new_ca = clamp(125 + int(round((ca - 125) * factor)), 1, cap_ca)
    if pa > 135:
        factor_p = 0.86 if is_mgr else 0.80
        cap_pa = 190 if (is_mgr and wrep >= 160) else (182 if is_mgr else 175)
        new_pa = clamp(135 + int(round((pa - 135) * factor_p)), 1, cap_pa)
    if new_pa > 0 and new_ca > new_pa:
        new_pa = new_ca
    return new_ca, new_pa


def ensure_gk_and_pos_sanity(pld80, ca):
    """Ensure every player has at least one valid position >= 15 and every GK has valid GK attributes (0 zero GKs)."""
    if not pld80 or len(pld80) < 80:
        pld80 = bytes([10] * 80)
    ba = bytearray(pld80)
    # Check primary position presence across GK(0), SW(1), DL..WBR(12..24)
    pos_idxs = [0, 1] + list(range(12, 25))
    max_pos = max(ba[i] for i in pos_idxs)
    if max_pos < 10:
        ba[17] = 20  # Default MC if completely empty
    # Recompute aggregates [2..11]
    dl, dc, dr, dm, ml, mc, mr, aml, amc, amr, st, wbl, wbr = ba[12:25]
    ba[2]  = max(dl, dc, dr)
    ba[3]  = dm
    ba[4]  = max(ml, mc, mr)
    ba[5]  = max(aml, amc, amr)
    ba[6]  = st
    ba[7]  = max(wbl, wbr)
    ba[9]  = max(dr, mr, amr, wbr)
    ba[10] = max(dl, ml, aml, wbl)
    ba[11] = max(dc, dm, mc, amc, st)

    # GK attribute sanity (FM06 GK attrs: Handling=63, Aerial=64, Command=65, Comm=66, Kicking=67, Throwing=68,
    # Reflexes=41, OneOnOnes=39, Agility=58 — prevent zeroed GK block!)
    if ba[0] >= 15:
        base_v = clamp(int(round(5 + (ca / 200.0) * 11)), 6, 17)
        gk_core_idxs = (39, 41, 63, 64, 65, 66, 67, 68)
        nz = sum(1 for i in gk_core_idxs if ba[i] > 0)
        if nz < 4:
            for i in gk_core_idxs:
                if ba[i] == 0:
                    ba[i] = base_v
    return bytes(ba)


def patch_lang_db_2013_14(src_lang_path, dst_lang_path, add_nations, add_clubs, add_stadiums):
    """Build clean 2013/14 lang_db.dat: 0 Cyrillic clubs/comps across all 20 langs; RU UI & nations intact."""
    buf = open(src_lang_path, "rb").read()
    r = ing.Reader(buf, 0)
    hdr9 = r.raw(9)
    n_langs = r.u8()
    entries = [(r.i32(), r.i32()) for _ in range(n_langs)]
    first_off = entries[0][1]
    rel_base = 9 if (first_off + 13 <= len(buf) and 1000 < struct.unpack_from("<i", buf, first_off + 9)[0] < 200000) else 0

    def _parse_block(start_pos):
        rb = ing.Reader(buf, start_pos)
        blk = {}
        c = rb.i32(); blk["city"] = [[rb.i32(), rb.string(), rb.u8(), rb.string(), rb.u8()] for _ in range(c)]
        c = rb.i32(); blk["club"] = [[rb.i32(), rb.string(), rb.u8(), rb.string(), rb.u8(), rb.string(), rb.u8(), rb.string(), rb.u8(), rb.string()] for _ in range(c)]
        c = rb.i32(); lst = []
        for _ in range(c):
            uid = rb.i32(); s1 = rb.string(); u1 = rb.u8(); s2 = rb.string(); s3 = rb.string()
            s4 = rb.string(); u2 = rb.u8(); s5 = rb.string(); u3 = rb.u8()
            nc = rb.u8(); extra = [rb.string() for _ in range(nc)]
            lst.append([uid, s1, u1, s2, s3, s4, u2, s5, u3, extra])
        blk["continent"] = lst
        c = rb.i32(); blk["injury"] = [[rb.i32(), rb.string(), rb.u8(), rb.string(), rb.u8()] for _ in range(c)]
        c = rb.i32(); lst = []
        for _ in range(c):
            uid = rb.i32(); s1 = rb.string(); u1 = rb.u8(); s2 = rb.string(); u2 = rb.u8()
            s3 = rb.string(); s4 = rb.string(); nc = rb.u8(); extra = [rb.string() for _ in range(nc)]
            lst.append([uid, s1, u1, s2, u2, s3, s4, extra])
        blk["nation"] = lst
        c = rb.i32(); blk["award"] = [[rb.i32(), rb.string(), rb.u8(), rb.string(), rb.u8()] for _ in range(c)]
        c = rb.i32(); blk["stadium"] = [[rb.i32(), rb.string(), rb.u8()] for _ in range(c)]
        c = rb.i32(); blk["stage_name"] = [[rb.i32(), rb.string(), rb.u8(), rb.string(), rb.u8(), rb.string(), rb.u8()] for _ in range(c)]
        c = rb.i32(); blk["comp"] = [[rb.i32(), rb.string(), rb.u8(), rb.string(), rb.u8(), rb.string()] for _ in range(c)]
        c = rb.i32(); lst = []
        for _ in range(c):
            uid = rb.i32(); s1 = rb.string(); nc = rb.u8(); extra = [rb.string() for _ in range(nc)]
            lst.append([uid, s1, extra])
        blk["region"] = lst
        c = rb.i32(); lst = []
        for _ in range(c):
            uid = rb.i32(); u1 = rb.u8(); nc = rb.u8(); extra = [rb.string() for _ in range(nc)]
            lst.append([uid, u1, extra])
        blk["player_type"] = lst
        c = rb.i32(); blk["media_source"] = [[rb.i32(), rb.string(), rb.u8(), rb.string(), rb.u8()] for _ in range(c)]
        return blk

    def _write_block(blk):
        out = bytearray()
        wi = lambda v: out.extend(struct.pack("<i", v))
        wb = lambda v: out.append(v & 0xFF)
        wi(len(blk["city"]))
        for uid, s1, u1, s2, u2 in blk["city"]:
            wi(uid); b05.w_fm06_str_tup(out, s1); wb(u1); b05.w_fm06_str_tup(out, s2); wb(u2)
        wi(len(blk["club"]))
        for row in blk["club"]:
            wi(row[0]); b05.w_fm06_str_tup(out, row[1]); wb(row[2]); b05.w_fm06_str_tup(out, row[3]); wb(row[4])
            b05.w_fm06_str_tup(out, row[5]); wb(row[6]); b05.w_fm06_str_tup(out, row[7]); wb(row[8]); b05.w_fm06_str_tup(out, row[9])
        wi(len(blk["continent"]))
        for uid, s1, u1, s2, s3, s4, u2, s5, u3, extra in blk["continent"]:
            wi(uid); b05.w_fm06_str_tup(out, s1); wb(u1); b05.w_fm06_str_tup(out, s2); b05.w_fm06_str_tup(out, s3)
            b05.w_fm06_str_tup(out, s4); wb(u2); b05.w_fm06_str_tup(out, s5); wb(u3); wb(len(extra))
            for es in extra: b05.w_fm06_str_tup(out, es)
        wi(len(blk["injury"]))
        for uid, s1, u1, s2, u2 in blk["injury"]:
            wi(uid); b05.w_fm06_str_tup(out, s1); wb(u1); b05.w_fm06_str_tup(out, s2); wb(u2)
        wi(len(blk["nation"]))
        for uid, s1, u1, s2, u2, s3, s4, extra in blk["nation"]:
            wi(uid); b05.w_fm06_str_tup(out, s1); wb(u1); b05.w_fm06_str_tup(out, s2); wb(u2)
            b05.w_fm06_str_tup(out, s3); b05.w_fm06_str_tup(out, s4); wb(len(extra))
            for es in extra: b05.w_fm06_str_tup(out, es)
        wi(len(blk["award"]))
        for uid, s1, u1, s2, u2 in blk["award"]:
            wi(uid); b05.w_fm06_str_tup(out, s1); wb(u1); b05.w_fm06_str_tup(out, s2); wb(u2)
        wi(len(blk["stadium"]))
        for uid, s1, u1 in blk["stadium"]:
            wi(uid); b05.w_fm06_str_tup(out, s1); wb(u1)
        wi(len(blk["stage_name"]))
        for uid, s1, u1, s2, u2, s3, u3 in blk["stage_name"]:
            wi(uid); b05.w_fm06_str_tup(out, s1); wb(u1); b05.w_fm06_str_tup(out, s2); wb(u2); b05.w_fm06_str_tup(out, s3); wb(u3)
        wi(len(blk["comp"]))
        for uid, s1, u1, s2, u2, s3 in blk["comp"]:
            wi(uid); b05.w_fm06_str_tup(out, s1); wb(u1); b05.w_fm06_str_tup(out, s2); wb(u2); b05.w_fm06_str_tup(out, s3)
        wi(len(blk["region"]))
        for uid, s1, extra in blk["region"]:
            wi(uid); b05.w_fm06_str_tup(out, s1); wb(len(extra))
            for es in extra: b05.w_fm06_str_tup(out, es)
        wi(len(blk["player_type"]))
        for uid, u1, extra in blk["player_type"]:
            wi(uid); wb(u1); wb(len(extra))
            for es in extra: b05.w_fm06_str_tup(out, es)
        wi(len(blk["media_source"]))
        for uid, s1, u1, s2, u2 in blk["media_source"]:
            wi(uid); b05.w_fm06_str_tup(out, s1); wb(u1); b05.w_fm06_str_tup(out, s2); wb(u2)
        return bytes(out)

    parsed_blocks = [(lid, _parse_block(rel_base + off)) for lid, off in entries]
    en_blk = next((blk for lid, blk in parsed_blocks if lid == 8), parsed_blocks[0][1])

    clean_clubs = []
    seen_cl = set()
    for row in en_blk["club"]:
        rc = list(row)
        uid = rc[0]
        seen_cl.add(uid)
        if uid in REAL_2013_14_CLUB_NAMES:
            ln, sn = REAL_2013_14_CLUB_NAMES[uid]
            rc[1] = (ln, rc[1][1])
            rc[3] = (sn, rc[3][1])
        clean_clubs.append(rc)
    for cuid, ln, sn, c6 in add_clubs:
        if cuid not in seen_cl:
            clean_clubs.append([cuid, (ln, 0), 0, (sn, 0), 0, (c6, 0), 0, ("", 0), 0, ("", 0)])
            seen_cl.add(cuid)

    clean_comps = []
    for row in en_blk["comp"]:
        rc = list(row)
        uid = rc[0]
        if uid in REAL_2013_14_COMP_NAMES:
            ln, sn, c3 = REAL_2013_14_COMP_NAMES[uid]
            rc[1] = (ln, rc[1][1])
            rc[3] = (sn, rc[3][1])
            rc[5] = (c3, rc[5][1])
        clean_comps.append(rc)

    def _count_cyr_rows(rows, idx_tuple):
        return sum(1 for row in rows if any(b05.CYRILLIC_RE.search(row[i][0]) for i in idx_tuple))

    after_cyr_clubs = after_cyr_comps = ru_nations_cyr = 0
    new_blocks = []
    for lid, blk in parsed_blocks:
        blk["club"] = clean_clubs
        blk["comp"] = clean_comps

        for nrow in blk["nation"]:
            if nrow[0] == UID_SRB:
                if lid == 21:
                    rl, rs_n, rc3, radj = RU_NATION_NAMES_2013[UID_SRB]
                    nrow[1] = (rl, nrow[1][1]); nrow[3] = (rs_n, nrow[3][1])
                    nrow[5] = (rc3, nrow[5][1]); nrow[6] = (radj, nrow[6][1])
                else:
                    nrow[1] = ("Serbia", nrow[1][1]); nrow[3] = ("Serbia", nrow[3][1])
                    nrow[5] = ("SRB", nrow[5][1]); nrow[6] = ("Serbian", nrow[6][1])

        existing_nats = {row[0] for row in blk["nation"]}
        for nuid, lname, sname, code3, nat_adj in add_nations:
            if nuid not in existing_nats:
                if lid == 21 and nuid in RU_NATION_NAMES_2013:
                    rl, rs_n, rc3, radj = RU_NATION_NAMES_2013[nuid]
                    blk["nation"].append([nuid, (rl, 0), 0, (rs_n, 0), 0, (rc3, 0), (radj, 0), []])
                else:
                    blk["nation"].append([nuid, (lname, 0), 0, (sname, 0), 0, (code3, 0), (nat_adj, 0), []])

        existing_stads = {row[0] for row in blk["stadium"]}
        for suid, snm in add_stadiums:
            if suid not in existing_stads:
                blk["stadium"].append([suid, (snm, 0), 0])

        after_cyr_clubs += _count_cyr_rows(blk["club"], (1, 3, 5, 7, 9))
        after_cyr_comps += _count_cyr_rows(blk["comp"], (1, 3, 5))
        if lid == 21:
            ru_nations_cyr = sum(1 for row in blk["nation"]
                                 if b05.CYRILLIC_RE.search(row[1][0]) or b05.CYRILLIC_RE.search(row[3][0]))
        new_blocks.append((lid, _write_block(blk)))

    dir_size = 1 + len(new_blocks) * 8
    cur_off = dir_size if rel_base == 9 else (9 + dir_size)
    out_hdr = bytearray(hdr9)
    out_hdr.append(len(new_blocks))
    payload = bytearray()
    for lid, bdata in new_blocks:
        out_hdr.extend(struct.pack("<ii", lid, cur_off))
        payload.extend(bdata)
        cur_off += len(bdata)
    with open(dst_lang_path, "wb") as f:
        f.write(out_hdr)
        f.write(payload)

    assert after_cyr_clubs == 0 and after_cyr_comps == 0, f"Cyrillic leak clubs={after_cyr_clubs} comps={after_cyr_comps}"
    return {
        "after_cyr_clubs": after_cyr_clubs,
        "after_cyr_comps": after_cyr_comps,
        "ru_nations_cyr": ru_nations_cyr,
    }


def export_historical_regens_2013(conn, out_dir, existing_uids_13, existing_name_dob_13,
                                  valid_club_uids, valid_nat_uids, nat_top_club):
    """Export 1998..2010+ youth star waves ONLY (debut 2014..2026) with strict ZERO-duplication vs 2013/14 DB!"""
    cur = conn.cursor()
    rows = cur.execute("""
        SELECT uid, first_name, second_name, common_name, full_name,
               dob_year, dob_doy, nation_uid, debut_club_uid, debut_club_name,
               pos_primary, height_cm, weight_kg, peak_ca, sustained_peak_ca, peak_pa
        FROM persons
        WHERE first_seen_year > 2013
          AND dob_year BETWEEN 1998 AND 2010
          AND (sustained_peak_ca >= 122 OR peak_pa >= 148)
          AND (first_name != '' OR second_name != '' OR common_name != '')
        ORDER BY sustained_peak_ca DESC, peak_pa DESC, uid ASC
    """).fetchall()

    pos_to_idx = {nm: i for i, nm in enumerate(ing.POS15_NAMES)}
    per_year_cap = 210
    year_counts = collections.Counter()
    seen_names = set(existing_name_dob_13)
    regens = []

    for r in rows:
        (uid, fn, sn, cn, full_nm, dob_y, dob_d, nat_u, club_u, club_nm,
         pos_p, h_cm, w_kg, peak_ca, sust_ca, peak_pa) = r

        if full_nm.startswith("Person_") or (not fn and not sn and not cn):
            continue
        if nat_u not in valid_nat_uids:
            continue
        si_u = (uid - 1_800_000_000) if (1_800_000_000 <= uid < 1_900_000_000) else uid
        if uid in existing_uids_13 or si_u in existing_uids_13:
            continue
        dkey = (full_nm.lower().strip(), dob_y, nat_u)
        dkey_alt = (f"{fn} {sn}".strip().lower(), dob_y, nat_u)
        if dkey in seen_names or dkey_alt in seen_names:
            continue

        debut_yr = clamp(dob_y + 16, 2014, 2026)
        if year_counts[debut_yr] >= per_year_cap:
            continue
        seen_names.add(dkey)
        seen_names.add(dkey_alt)

        pa_weight = 0.94 if dob_y >= 2004 else 0.91
        base_pa = max(sust_ca, int(round(pa_weight * peak_pa))) if sust_ca > 0 else int(round(pa_weight * peak_pa))
        if base_pa > 140:
            target_pa = clamp(140 + int(round((base_pa - 140) * 0.96)), 135, 196)
        else:
            target_pa = clamp(base_pa, 130, 150)

        start_ca = clamp(int(round(0.47 * target_pa)), 58, min(116, target_pa))
        eff_club = CURATED_DEBUT_CLUB_UIDS_2013.get(uid, CURATED_DEBUT_CLUB_UIDS_2013.get(si_u, -1))
        if eff_club not in valid_club_uids:
            eff_club = club_u if club_u in valid_club_uids else nat_top_club.get(nat_u, -1)

        p_idx = pos_to_idx.get(pos_p, 7)
        regens.append({
            "uid": int(uid),
            "first_name": fn[:31],
            "second_name": sn[:31],
            "common_name": cn[:31],
            "full_name": full_nm[:47],
            "debut_year": int(debut_yr),
            "dob_year": int(dob_y),
            "dob_doy": clamp(int(dob_d), 0, 364),
            "nation_uid": int(nat_u),
            "debut_club_uid": int(eff_club),
            "pos_idx": int(p_idx),
            "pos_name": ing.POS15_NAMES[p_idx],
            "start_ca": int(start_ca),
            "target_pa": int(target_pa),
            "height_cm": clamp(int(h_cm), 160, 210) if h_cm > 0 else 180,
            "weight_kg": clamp(int(w_kg), 55, 105) if w_kg > 0 else 74,
        })
        year_counts[debut_yr] += 1

    regens.sort(key=lambda x: (x["debut_year"], -x["target_pa"], x["uid"]))

    json_path = os.path.join(out_dir, "regens_2013_14.json")
    with open(json_path, "w", encoding="utf-8") as f:
        json.dump({"schema": 1, "era": "2013_14", "count": len(regens), "regens": regens},
                  f, ensure_ascii=False, indent=2)

    bin_path = os.path.join(out_dir, "regens_2013_14.bin")
    with open(bin_path, "wb") as f:
        f.write(struct.pack("<4sIII", b"HREG", 1, len(regens), 128))
        for rg in regens:
            fn_b = rg["first_name"].encode("utf-8")[:31].ljust(32, b"\x00")
            sn_b = rg["second_name"].encode("utf-8")[:31].ljust(32, b"\x00")
            cn_b = rg["common_name"].encode("utf-8")[:39].ljust(40, b"\x00")
            f.write(struct.pack(
                "<iiiHHHBBBBBB32s32s40s",
                rg["uid"], rg["nation_uid"], rg["debut_club_uid"],
                rg["debut_year"], rg["dob_year"], rg["dob_doy"],
                rg["pos_idx"], rg["start_ca"], rg["target_pa"],
                rg["height_cm"], rg["weight_kg"], 0,
                fn_b, sn_b, cn_b
            ))
    return regens, year_counts


def main():
    ap = argparse.ArgumentParser(description="Clean-room CC0 Classic 2013/14 Isolated Profile Builder")
    ap.add_argument("--src-fm06-db", required=True, help="Read-only stock FM 2006 (6.0.2) template DB folder")
    ap.add_argument("--fm14-db", default="", help="Read-only FM 2014 1400/fm DB folder (default: ~/Documents/fm/2014)")
    ap.add_argument("--sqlite", required=True, help="Read-only historical_master.sqlite path")
    ap.add_argument("--out-dir", required=True, help="Isolated output directory (data/db_profiles/2013_14)")
    ap.add_argument("--gfx-overlay-dir", default="", help="Optional delta overlay dir (data/graphics_eras/2013_14)")
    args = ap.parse_args()

    t0 = time.time()
    src_fm06 = fmsp.resolve_fm_source_db(edition_year=2006, explicit_path=args.src_fm06_db)
    fm14_dir = fmsp.resolve_fm_source_db(
        edition_year=2014,
        explicit_path=args.fm14_db,
        require_files=("server_db.dat", "client_db.dat", "lang_db.dat", "people_db.dat"),
    )
    out_dir = os.path.abspath(os.path.expanduser(os.path.expandvars(args.out_dir)))
    fmsp.assert_not_inside_readonly_source(out_dir, src_fm06, fm14_dir)
    os.makedirs(out_dir, exist_ok=True)
    if args.gfx_overlay_dir:
        gfx_dir = os.path.abspath(os.path.expanduser(os.path.expandvars(args.gfx_overlay_dir)))
        fmsp.assert_not_inside_readonly_source(gfx_dir, src_fm06, fm14_dir)
        os.makedirs(gfx_dir, exist_ok=True)

    print("=" * 78)
    print("FM 2014 (1400/fm) -> FM 2006 Isolated 2013/14 Profile Builder (CC0)")
    print("=" * 78)

    # [1/7] Load FM 2014 source strictly READ-ONLY
    print("[1/7] Loading native FM 2014 (1400/fm) database (READ-ONLY)...")
    lang14 = ing.parse_fm14_lang_english(os.path.join(fm14_dir, "lang_db.dat"))
    srv14  = ing.parse_fm14_server_tables(os.path.join(fm14_dir, "server_db.dat"))
    ppl14  = ing.parse_fm14_people_full(os.path.join(fm14_dir, "people_db.dat"), srv14, lang14, return_blobs=True)
    teams14 = srv14["teams_by_club"]
    fm14_club_fac = srv14["club_fac"]
    print(f"  FM14 parsed: people={len(ppl14):,}, clubs={len(teams14):,}, nations={len(srv14['nat_r2u'])}, comp_hist={len(srv14['comp_hist']):,}")

    # [2/7] Load stock FM 2006 template strictly READ-ONLY
    print("[2/7] Loading stock FM 2006 (6.0.2) template server_db.dat & client_db.dat (READ-ONLY)...")
    srv_raw = open(os.path.join(src_fm06, "server_db.dat"), "rb").read()
    cli_raw = open(os.path.join(src_fm06, "client_db.dat"), "rb").read()

    rs = ing.Reader(srv_raw, 9); ing._skip_db_header(rs, True); srv_hdr = srv_raw[:rs.p]
    rc = ing.Reader(cli_raw, 9); ing._skip_db_header(rc, False); cli_hdr = cli_raw[:rc.p]

    shared_spec = [
        ("award", ing._skip_award), ("city", ing._skip_city), ("club", ing._skip_club),
        ("comp", ing._skip_comp), ("continent", ing._skip_continent), ("currency", ing._skip_currency),
        ("injury", ing._skip_injury), ("media", ing._skip_media), ("language", ing._skip_lang),
        ("nation", ing._skip_nation), ("first_name", ing._skip_pname), ("second_name", ing._skip_pname),
        ("common_name", ing._skip_pname), ("region", ing._skip_region), ("sponsor", ing._skip_sponsor),
        ("stadium", ing._skip_stadium), ("stad_change", ing._skip_stad_change), ("stage_name", ing._skip_stage_name),
    ]
    srv_tbls = {}
    cli_tbls = {}
    for name, fn in shared_spec:
        srv_tbls[name] = [list(x) for x in ing._read_table_raw(rs, fn, True)]
        cli_tbls[name] = [list(x) for x in ing._read_table_raw(rc, fn, False)]
        assert len(srv_tbls[name]) == len(cli_tbls[name])

    srv_team = [list(x) for x in ing._read_table_raw(rs, ing._skip_team_base, True, poly=True)]
    srv_weather, srv_ptype, fm06_aw_hist, fm06_comp_hist, srv_rem_after_ch = b08.parse_server_tail_tables(srv_raw, rs.p)
    cli_tail = cli_raw[rc.p:]

    nat_u2r  = {uid: rid for rid, uid, _ in srv_tbls["nation"]}
    nat_r2u  = {rid: uid for rid, uid, _ in srv_tbls["nation"]}
    city_u2r = {uid: rid for rid, uid, _ in srv_tbls["city"]}
    stad_u2r = {uid: rid for rid, uid, _ in srv_tbls["stadium"]}
    club_u2r = {uid: rid for rid, uid, _ in srv_tbls["club"]}
    club_r2u = {rid: uid for rid, uid, _ in srv_tbls["club"]}
    comp_u2r = {uid: rid for rid, uid, _ in srv_tbls["comp"]}
    comp_r2u = {rid: uid for rid, uid, _ in srv_tbls["comp"]}

    # [3/7] Nations (SRB+MNE+GIB ACTIVE Day 1, KOS DORMANT) + Victoria Stadium + RB Leipzig + 10 GIB Clubs!
    print("[3/7] Configuring SRB/MNE/GIB (ACTIVE Day 1), KOS (DORMANT), Victoria Stadium, RB Leipzig & 10 GIB clubs...")
    srb_rid = nat_u2r[UID_SRB]
    srb_team_rid = next(rid for rid, uid, raw in srv_team if raw[0] == 11 and uid == UID_SRB)
    srv_tbls["nation"][srb_rid][2] = b08.rename_nation_inline_strings(srv_tbls["nation"][srb_rid][2], True, "Serbia", "Serbia")
    cli_tbls["nation"][srb_rid][2] = b08.rename_nation_inline_strings(cli_tbls["nation"][srb_rid][2], False, "Serbia", "Serbia")

    podgorica_rid    = city_u2r.get(1301356, 8573)
    pristina_rid     = city_u2r.get(5743010, 11506)
    pod_goricom_rid  = stad_u2r.get(1301371, 7053)
    fadil_vokrri_rid = stad_u2r.get(120782, 9501)

    # Append Victoria Stadium (68002130 > max stock 67000123 -> 100% sorted!)
    vic_stad_rid = len(srv_tbls["stadium"])
    gib_city_rid = city_u2r.get(671036, podgorica_rid)  # Malaga/Andalusia fallback if Gibraltar city not in stock
    srv_tbls["stadium"].append([vic_stad_rid, UID_STAD_VICTORIA, build_cloned_stadium_rec(
        srv_tbls["stadium"][pod_goricom_rid][2], True, vic_stad_rid, UID_STAD_VICTORIA, gib_city_rid, cap=5000, seated=3500
    )])
    cli_tbls["stadium"].append([vic_stad_rid, UID_STAD_VICTORIA, build_cloned_stadium_rec(
        cli_tbls["stadium"][pod_goricom_rid][2], False, vic_stad_rid, UID_STAD_VICTORIA, gib_city_rid, cap=5000, seated=3500
    )])
    stad_u2r[UID_STAD_VICTORIA] = vic_stad_rid
    added_stadiums = [(UID_STAD_VICTORIA, "Victoria Stadium")]

    # Nations: MNE (68002127) ACTIVE Day 1, GIB (68002129) ACTIVE Day 1 (UEFA May 2013!), KOS (68002128) DORMANT until May 2016!
    added_nat_specs = [
        (UID_MONTENEGRO, "Montenegro", "Montenegro", "MNE", "Montenegrin",  podgorica_rid, pod_goricom_rid, 5300, 22, True,  None, False),
        (UID_KOSOVO,     "Kosovo",     "Kosovo",     "KOS", "Kosovan",      pristina_rid,  fadil_vokrri_rid, 3800, 0, False, -1,   True),
        (UID_GIBRALTAR,  "Gibraltar",  "Gibraltar",  "GIB", "Gibraltarian", gib_city_rid,  vic_stad_rid,    2200,  7, True,  None, True),
    ]
    for nuid, lname, sname, code3, adj, cap_r, stad_r, nrep, lang_r, is_fifa, cont_ov, clr_uefa in added_nat_specs:
        assert nuid not in nat_u2r
        n_rid = len(srv_tbls["nation"])
        t_rid = len(srv_team)
        srv_team.append([t_rid, nuid, b05.rewrite_nat_team_record(
            srv_team[srb_team_rid][2], rep=nrep, stadium_rid=stad_r,
            owner_rid=n_rid, new_rid=t_rid, new_uid=nuid
        )])
        srv_tbls["nation"].append([n_rid, nuid, b05.rewrite_nation_record(
            srv_tbls["nation"][srb_rid][2], True, lname, sname,
            cap_r, stad_r, [t_rid], fifa_member=is_fifa, nation_rep=nrep,
            new_rid=n_rid, new_uid=nuid,
            continent_rid_override=cont_ov, lang_rid_override=lang_r, clear_uefa_coeffs=clr_uefa
        )])
        cli_tbls["nation"].append([n_rid, nuid, b05.rewrite_nation_record(
            cli_tbls["nation"][srb_rid][2], False, lname, sname,
            cap_r, stad_r, [], fifa_member=is_fifa, nation_rep=nrep,
            new_rid=n_rid, new_uid=nuid,
            continent_rid_override=cont_ov, lang_rid_override=lang_r, clear_uefa_coeffs=clr_uefa
        )])
        nat_u2r[nuid] = n_rid
        nat_r2u[n_rid] = nuid

    # Import RB Leipzig (91013388) + 10 real 2013/14 Gibraltar clubs (1836500000..1836500024) in strict sorted UID order!
    tpl_club_rid = club_u2r[879693]  # SSV Markranstadt (clean German lower-tier club template)
    tpl_team_rid = next(rid for rid, _, raw in srv_team if raw[0] == 10 and b08.extract_fm06_team_fields(raw)[6] == tpl_club_rid)
    ger_nat_rid  = nat_u2r[771]
    gib_nat_rid  = nat_u2r[UID_GIBRALTAR]
    leipzig_stad_rid = stad_u2r.get(8700018, b08.extract_fm06_team_fields(srv_team[tpl_team_rid][2])[4])

    import_clubs_spec = [
        (UID_RB_LEIPZIG, ger_nat_rid, leipzig_stad_rid, "RB Leipzig", "RB Leipzig", "RBL", 5800, 14, 14),
    ] + [
        (fm06_u, gib_nat_rid, vic_stad_rid, lnm, snm, snm[:6].upper(), rep_v, 6, 6)
        for _fm14_u, fm06_u, lnm, snm, rep_v in sorted(GIB_CLUBS_2013, key=lambda x: x[1])
    ]
    added_lang_clubs = []
    for c_uid, c_nat_r, c_stad_r, lnm, snm, c6, c_rep, c_tr, c_yt in import_clubs_spec:
        assert c_uid > srv_tbls["club"][-1][1], f"Club UID {c_uid} not > max {srv_tbls['club'][-1][1]}"
        new_cr = len(srv_tbls["club"])
        new_tr = len(srv_team)
        srv_team.append([new_tr, c_uid, b08.rewrite_fm06_team_base(
            srv_team[tpl_team_rid][2], rep=c_rep, div_rid=-1, last_div_rid=-1, last_pos=0,
            cc_rid=-1, cc_seed=0, stadium_rid=c_stad_r, manager_rid=-1,
            squad_rids=[], clear_staff_lists=True, owner_rid=new_cr, new_rid=new_tr, new_uid=c_uid
        )])
        srv_tbls["club"].append([new_cr, c_uid, build_cloned_club_rec(
            srv_tbls["club"][tpl_club_rid][2], True, new_cr, c_uid, c_nat_r, [new_tr], lnm, snm, c_tr, c_yt
        )])
        cli_tbls["club"].append([new_cr, c_uid, build_cloned_club_rec(
            cli_tbls["club"][tpl_club_rid][2], False, new_cr, c_uid, c_nat_r, [], lnm, snm, c_tr, c_yt
        )])
        club_u2r[c_uid] = new_cr
        club_r2u[new_cr] = c_uid
        added_lang_clubs.append((c_uid, lnm, snm, c6))

    # [4/7] Apply 2013/14 Promotions/Relegations preserving 100% EXACT stock division counts!
    print("[4/7] Syncing 2013/14 divisions, promotions/relegations & Year-1 UCL/UEL qualifiers...")
    club_r2nat = {rid: struct.unpack_from("<i", raw, 1)[0] for rid, _, raw in srv_tbls["club"]}
    team_meta  = {}
    team_types = {}
    club_to_main_team = {}
    club_to_fallback_team = {}
    nat_to_team = {}
    orig_div_teams = collections.defaultdict(list)

    for trid, tuid, raw in srv_team:
        ttag, rep, div_r, ldiv_r, stad_r, mgr_r, owner_r = b08.extract_fm06_team_fields(raw)
        ttype = b08.extract_fm06_team_type(raw)
        team_meta[trid] = (ttag, rep, div_r, ldiv_r, stad_r, mgr_r, owner_r)
        team_types[trid] = ttype
        if ttag == 10 and owner_r >= 0:
            if ttype == 0 and owner_r not in club_to_main_team:
                club_to_main_team[owner_r] = trid
            if owner_r not in club_to_fallback_team:
                club_to_fallback_team[owner_r] = trid
            if div_r >= 0:
                orig_div_teams[div_r].append(trid)
        elif ttag == 11 and owner_r >= 0:
            if ttype == 0 and owner_r not in nat_to_team:
                nat_to_team[owner_r] = trid
    for owner_r, trid in club_to_fallback_team.items():
        club_to_main_team.setdefault(owner_r, trid)

    comp_r2lvl = {}
    comp_r2nat = {}
    for crid, cuid, raw in srv_tbls["comp"]:
        r_c = ing.Reader(raw, 1); r_c.raw(14)
        b73 = r_c.u8(); lvl = r_c.u8()
        if b73 == 4:
            r_c.string(); r_c.string()
        _cont = r_c.i32(); nr_c = r_c.i32()
        comp_r2lvl[crid] = lvl
        comp_r2nat[crid] = nr_c

    orig_div_cnt = {dr: len(ts) for dr, ts in orig_div_teams.items()}
    new_team_div = {trid: meta[2] for trid, meta in team_meta.items() if meta[0] == 10}
    team_new_rep = {}
    team_fm14_ldiv = {}
    team_fm14_lpos = {}

    desired_by_div = collections.defaultdict(list)
    for cr06, tr06 in club_to_main_team.items():
        cu06 = club_r2u[cr06]
        t14 = teams14.get(cu06)
        if not t14 and 1_800_000_000 <= cu06 < 1_900_000_000:
            t14 = teams14.get(cu06 - 1_800_000_000)
        if t14:
            if t14["rep"] > 0:
                team_new_rep[tr06] = clamp(t14["rep"], 100, 10000)
            du14 = t14["div_uid"]
            if du14 in comp_u2r:
                dr06 = comp_u2r[du14]
                if dr06 in orig_div_cnt:
                    desired_by_div[dr06].append(tr06)
            ldu14 = t14["prev_div_uid"]
            if ldu14 in comp_u2r:
                team_fm14_ldiv[tr06] = comp_u2r[ldu14]
            if t14["last_pos"] > 0:
                team_fm14_lpos[tr06] = t14["last_pos"]

    def _rep_of(tr):
        return team_new_rep.get(tr, team_meta[tr][1])

    divs_by_nat = collections.defaultdict(list)
    abolished_rids = {comp_u2r[u] for u in ABOLISHED_COMP_UIDS if u in comp_u2r}
    smr_comp_rid   = comp_u2r.get(UID_COMP_SMR_D1, -1)
    pyramid_teams_by_nat = collections.defaultdict(set)
    for dr in orig_div_cnt:
        if dr in abolished_rids or dr == smr_comp_rid:
            continue
        nr = comp_r2nat.get(dr, -1)
        if nr >= 0:
            divs_by_nat[nr].append((comp_r2lvl.get(dr, 99), dr))
            pyramid_teams_by_nat[nr].update(orig_div_teams[dr])
    for cr, tr in club_to_main_team.items():
        od = team_meta[tr][2]
        if od < 0:
            nr = club_r2nat.get(cr, -1)
            if nr >= 0:
                pyramid_teams_by_nat[nr].add(tr)

    promo_releg_moves = 0
    for nr, dlist in divs_by_nat.items():
        dlist.sort()
        placed = set()
        nat_assign = {}
        nat_pool = pyramid_teams_by_nat[nr]
        for _, dr in dlist:
            target = orig_div_cnt[dr]
            cands = [t for t in desired_by_div.get(dr, []) if t in nat_pool and t not in placed]
            cands.sort(key=lambda t: (-_rep_of(t), t))
            chosen = cands[:target]
            chosen_set = set(chosen)
            if len(chosen) < target:
                orig_rem = [t for t in orig_div_teams[dr] if t not in placed and t not in chosen_set]
                orig_rem.sort(key=lambda t: (-_rep_of(t), t))
                for t in orig_rem:
                    if len(chosen) >= target:
                        break
                    chosen.append(t); chosen_set.add(t)
            if len(chosen) < target:
                any_rem = [t for t in nat_pool if t not in placed and t not in chosen_set]
                any_rem.sort(key=lambda t: (-_rep_of(t), t))
                for t in any_rem:
                    if len(chosen) >= target:
                        break
                    chosen.append(t); chosen_set.add(t)
            assert len(chosen) == target, f"2013/14 div count mismatch dr={dr}: {len(chosen)} != {target}"
            nat_assign[dr] = chosen
            placed.update(chosen)

        for _, dr in dlist:
            for t in orig_div_teams[dr]:
                if t not in placed:
                    new_team_div[t] = -1
        for dr, chosen in nat_assign.items():
            old_s = set(orig_div_teams[dr])
            for t in chosen:
                if t not in old_s:
                    promo_releg_moves += 1
                new_team_div[t] = dr

    final_div_cnt = collections.Counter(dr for dr in new_team_div.values() if dr >= 0)
    for dr, exp in orig_div_cnt.items():
        if dr in abolished_rids or dr == smr_comp_rid:
            continue
        assert final_div_cnt[dr] == exp, f"Div count drift comp_uid={comp_r2u[dr]}: {final_div_cnt[dr]} != {exp}"
    print(f"  Promotions/relegations applied: {promo_releg_moves:,} moves across {len(orig_div_cnt)} divisions (100% exact stock counts!)")

    # [4b] Year-1 2013/14 Continental Qualifiers: UCL (74: 16/18/16/24), UEL (117: 30/37/50), ZERO Intertoto (abolished 2008)!
    eur_cont_rid = next((r for r, u, _ in srv_tbls["continent"] if u == 100001), 3)
    nat_r2cont = {}
    for nr_c, _, raw_n in srv_tbls["nation"]:
        rn = ing.Reader(raw_n); rn.u8(); rn.raw(65)
        for sz, fn in [(2, rn.i8), (4, rn.i8), (4, rn.i8), (4, rn.i16)]:
            n_ = fn()
            if n_ > 0: rn.raw(n_ * sz)
        for _ in range(12):
            rn.i16(); nc_ = rn.i8()
            if nc_ > 0: rn.raw(nc_ * 4)
        for _ in range(max(0, rn.i16())): ing._skip_kit(rn, rn.u8())
        n17_ = rn.i16()
        if n17_ > 0: rn.raw(n17_ * 4)
        for _ in range(2):
            for _ in range(max(0, rn.i16())): rn.string(); rn.string(); rn.string(); rn.raw(8)
        n2b_ = rn.i16()
        if n2b_ > 0: rn.raw(n2b_ * 12)
        c22 = rn.raw(22)
        nat_r2cont[nr_c] = struct.unpack_from("<i", c22, 10)[0]

    team_new_cc = {}
    uefa_assigned = set()

    def _map_fm14_entrants(comp_uid):
        seen_tr = set()
        out_list = []
        for stg, cu14, _tr14 in srv14["comp_entrants_2013"].get(comp_uid, []):
            cr06 = club_u2r.get(cu14, -1)
            if cr06 < 0:
                continue
            tr06 = club_to_main_team.get(cr06, -1)
            if tr06 < 0 or team_types.get(tr06, -1) != 0 or tr06 in seen_tr:
                continue
            seen_tr.add(tr06)
            out_list.append((stg, -_rep_of(tr06), cu14, tr06))
        out_list.sort()
        return out_list

    # 1) UCL (1301394): EXACT {1: 16, 2: 18, 3: 16, 4: 24} = 74 teams
    ucl_rid = comp_u2r[1301394]
    ucl_raw = _map_fm14_entrants(1301394)
    # FM14 stages: 1=GS direct (22), 2=PO(6), 3=Q3(7), 4=Q2-LP(3), 5=Q2-CP(32), 6=Q1(3)
    if len(ucl_raw) < 74:
        # Top up missing 1..2 clubs (e.g. clubs absent from stock FM06) with highest-rep unallocated UEFA D1 club
        have_tr = {x[3] for x in ucl_raw}
        topups = []
        for cr06, tr06 in club_to_main_team.items():
            if tr06 in have_tr or team_types.get(tr06, 0) != 0:
                continue
            nr_c = club_r2nat.get(cr06, -1)
            if nat_r2cont.get(nr_c, -1) != eur_cont_rid:
                continue
            if nat_r2u.get(nr_c, -1) in (UID_GIBRALTAR, UID_KOSOVO):
                continue
            dr_c = new_team_div.get(tr06, -1)
            if dr_c >= 0 and comp_r2lvl.get(dr_c, 99) == 1:
                topups.append((6, -_rep_of(tr06), club_r2u[cr06], tr06))
        topups.sort()
        ucl_raw.extend(topups[:74 - len(ucl_raw)])
    ucl_raw = ucl_raw[:74]
    assert len(ucl_raw) == 74, f"2013/14 UCL entrant count {len(ucl_raw)} != 74"
    for idx_u, (_, _, _, tr) in enumerate(ucl_raw):
        seed_v = 1 if idx_u < 16 else (2 if idx_u < 34 else (3 if idx_u < 50 else 4))
        team_new_cc[tr] = (ucl_rid, seed_v)
        uefa_assigned.add(tr)

    # 2) UEL (1301396): EXACT {1: 30, 2: 37, 3: 50} = 117 teams
    uel_rid = comp_u2r[1301396]
    uel_raw = [x for x in _map_fm14_entrants(1301396) if x[3] not in uefa_assigned]
    if len(uel_raw) < 117:
        have_tr = uefa_assigned | {x[3] for x in uel_raw}
        topups = []
        for cr06, tr06 in club_to_main_team.items():
            if tr06 in have_tr or team_types.get(tr06, 0) != 0:
                continue
            nr_c = club_r2nat.get(cr06, -1)
            if nat_r2cont.get(nr_c, -1) != eur_cont_rid:
                continue
            if nat_r2u.get(nr_c, -1) in (UID_GIBRALTAR, UID_KOSOVO):
                continue
            dr_c = new_team_div.get(tr06, -1)
            if dr_c >= 0 and comp_r2lvl.get(dr_c, 99) == 1:
                topups.append((5, -_rep_of(tr06), club_r2u[cr06], tr06))
        topups.sort()
        uel_raw.extend(topups[:117 - len(uel_raw)])
    uel_raw = uel_raw[:117]
    assert len(uel_raw) == 117, f"2013/14 UEL entrant count {len(uel_raw)} != 117"
    for idx_u, (_, _, _, tr) in enumerate(uel_raw):
        seed_v = 1 if idx_u < 30 else (2 if idx_u < 67 else 3)
        team_new_cc[tr] = (uel_rid, seed_v)
        uefa_assigned.add(tr)

    # 3) ZERO Intertoto (1301398) — abolished after 2008!
    # 4) Non-UEFA Continental Cups & German Cup (1301410, 24 amateur slots)
    non_uefa_counts = {}
    for fm14_cu in (102415, 127286, 127299, 51002641, 1301410):
        cu06 = FM14_TO_FM06_COMP_ALIAS.get(fm14_cu, fm14_cu)
        if cu06 not in comp_u2r:
            continue
        cr_cc = comp_u2r[cu06]
        ents = _map_fm14_entrants(fm14_cu)
        assigned_here = 0
        if cu06 == 1301410:
            # German Cup stock expects 24 amateur/non-BL/2BL clubs
            ger_top2 = {comp_u2r.get(22, -1), comp_u2r.get(23, -1)}
            for _, _, _, tr in ents:
                if tr not in team_new_cc and new_team_div.get(tr, -1) not in ger_top2:
                    team_new_cc[tr] = (cr_cc, 0)
                    assigned_here += 1
                    if assigned_here >= 24:
                        break
            if assigned_here < 24:
                ger_cands = [(-_rep_of(tr06), club_r2u[cr06], tr06)
                             for cr06, tr06 in club_to_main_team.items()
                             if tr06 not in team_new_cc and team_types.get(tr06, 0) == 0
                             and club_r2nat.get(cr06, -1) == ger_nat_rid
                             and new_team_div.get(tr06, -1) not in ger_top2]
                ger_cands.sort()
                for _, _, tr_g in ger_cands[:24 - assigned_here]:
                    team_new_cc[tr_g] = (cr_cc, 0)
                    assigned_here += 1
        else:
            for stg, _, _, tr in ents:
                if tr not in team_new_cc:
                    team_new_cc[tr] = (cr_cc, clamp(stg, 0, 4))
                    assigned_here += 1
        non_uefa_counts[cu06] = assigned_here
    print(f"  2013/14 Year-1 continental qualifiers: UCL=74 (16/18/16/24), UEL=117 (30/37/50), Intertoto=0 (abolished), non-UEFA/cups={sum(non_uefa_counts.values())}")

    # [5/7] Build 5-Era Calibrated 2013/14 People DB!
    print("[5/7] Building 5-era calibrated 2013/14 people_db.dat & remapping all foreign keys...")
    conn = sqlite3.connect(args.sqlite)
    master_peaks = {}
    for u, sca, sst, ec, ppa in conn.execute(
        "SELECT uid, sustained_peak_ca, sustained_peak_staff_ca, era_count, peak_pa FROM persons"
    ):
        master_peaks[u] = (sca, sst, ec, ppa)
        if 1_800_000_000 <= u < 1_900_000_000:
            master_peaks.setdefault(u - 1_800_000_000, (sca, sst, ec, ppa))

    p06_raw = open(os.path.join(src_fm06, "people_db.dat"), "rb").read()
    rp = ing.Reader(p06_raw, 9)
    p06_hdr9 = p06_raw[:9]
    c_p06, c_pd06, c_pld06, c_npd06 = rp.i32(), rp.i32(), rp.i32(), rp.i32()

    old_fn_by_rid = {rid: (b08.to_fm06_latin1(ing.Reader(raw, 1).string()[0]), struct.unpack_from("<i", raw, len(raw) - 12)[0]) for rid, _, raw in srv_tbls["first_name"]}
    old_sn_by_rid = {rid: (b08.to_fm06_latin1(ing.Reader(raw, 1).string()[0]), struct.unpack_from("<i", raw, len(raw) - 12)[0]) for rid, _, raw in srv_tbls["second_name"]}
    old_cn_by_rid = {rid: (b08.to_fm06_latin1(ing.Reader(raw, 1).string()[0]), struct.unpack_from("<i", raw, len(raw) - 12)[0]) for rid, _, raw in srv_tbls["common_name"]}

    old_people = [None] * c_p06
    old_u2r = {}
    tpl_pl = None
    tpl_np = None
    for _ in range(c_p06):
        p0 = rp.p
        rp.i32(); pt = rp.u8()
        pb = None
        if pt == 1:
            np_b = rp.raw(22)
            pb = ing._parse_person_base(rp); t_a = rp.i16(); rid = rp.i32(); uid = rp.i32()
            if tpl_np is None: tpl_np = np_b
        elif pt == 2:
            l0 = rp.p; ing._skip_player_part(rp); pl_b = p06_raw[l0:rp.p]
            pb = ing._parse_person_base(rp); t_a = rp.i16(); rid = rp.i32(); uid = rp.i32()
            if tpl_pl is None and len(pl_b) == 111: tpl_pl = pl_b
        elif pt == 3:
            ing._skip_player_part(rp); rp.raw(22)
            pb = ing._parse_person_base(rp); t_a = rp.i16(); rid = rp.i32(); uid = rp.i32(); rp.raw(2)
        elif pt == 4:
            rp.raw(24); no = rp.i8()
            if no > 0: rp.raw(no * 23)
            pb = ing._parse_person_base(rp); t_a = rp.i16(); rid = rp.i32(); uid = rp.i32()
        elif pt == 5:
            rp.string(); rp.string(); rp.u8(); t_a = rp.i16(); rid = rp.i32(); uid = rp.i32()
        else:
            raise ValueError(f"Unknown FM06 ptype {pt}")
        old_people[rid] = {"rid": rid, "uid": uid, "pt": pt, "raw": p06_raw[p0:rp.p], "pb": pb, "t_a": t_a}
        old_u2r[uid] = rid

    assert rp.i32() == c_pd06
    old_pdata = [None] * c_pd06
    for _ in range(c_pd06):
        rp.u8(); b8 = rp.raw(8); rr = rp.i32(); rp.i32()
        old_pdata[rr] = b8
    del p06_raw

    award_hist_old_rids = set()
    for rec in fm06_aw_hist:
        if rec is not None:
            for pr in (rec[2], rec[3], rec[4]):
                if 0 <= pr < c_p06:
                    award_hist_old_rids.add(pr)

    neg10_cands = []
    for p in ppl14:
        if p["ptype"] in (2, 3) and p["pa"] == -10:
            neg10_cands.append((-p["ca"], -max(p["hrep"], p["crep"], p["wrep"]), p["uid"]))
    neg10_cands.sort()
    keep_neg10 = {x[2] for x in neg10_cands[:8]}

    fm14_nat_tm_r2u = srv14["nat_tm_r2u"]
    staging = []
    used_uids = set()
    matched_old_rids = set()
    b_pl_ca, b_pl_pa, a_pl_ca, a_pl_pa = [], [], [], []
    b_st_ca, b_st_pa, a_st_ca, a_st_pa = [], [], [], []
    b_neg10 = a_neg10 = b_neg9 = a_neg9 = 0
    icon_audit = {}
    nat_counts_special = collections.Counter()

    for p in ppl14:
        uid = p["uid"]
        if uid <= 0 or uid >= 1_990_000_000 or uid in used_uids:
            continue
        nat_u = p["nat_u"]
        nat_r06 = nat_u2r.get(nat_u, -1)
        if nat_r06 < 0:
            continue

        cl_u = p["club_u"]
        if cl_u in FM14_GIB_CLUB_REMAP:
            cl_u = FM14_GIB_CLUB_REMAP[cl_u]
        cl_r06 = club_u2r.get(cl_u, -1) if cl_u > 0 else -1
        cl_team_r06 = club_to_main_team.get(cl_r06, -1) if cl_r06 >= 0 else -1

        # STRICT 0 role-less NT staff: only attach nt_team_r06 when nt_job_06 > 0!
        nt_team_r06 = -1
        nt_job_06   = 0
        if p["nt_tr"] >= 0 and p["nt_job"] > 0 and p["nt_tr"] in fm14_nat_tm_r2u:
            nt_u = fm14_nat_tm_r2u[p["nt_tr"]]
            nr_nt06 = nat_u2r.get(nt_u, -1)
            if nr_nt06 >= 0 and nr_nt06 in nat_to_team:
                nt_job_06 = b08.map_fm09_nt_job_to_fm06(p["nt_job"])
                if nt_job_06 > 0:
                    nt_team_r06 = nat_to_team[nr_nt06]

        pt = p["ptype"]
        old_r = old_u2r.get(uid)
        if old_r is not None:
            matched_old_rids.add(old_r)

        ca0, pa0 = p["ca"], p["pa"]
        st_ca0, st_pa0 = p["staff_ca"], p["staff_pa"]
        cl_job_06 = b08.map_fm09_job_to_fm06(p["cl_job"], pt, cl_team_r06 >= 0)

        new_ca, new_pa = ca0, pa0
        new_st_ca, new_st_pa = st_ca0, st_pa0
        pld_b80 = None
        npd_b40 = None

        if pt in (2, 3):
            if ca0 > 0: b_pl_ca.append(ca0)
            if pa0 > 0: b_pl_pa.append(pa0)
            elif pa0 == -10: b_neg10 += 1
            elif pa0 == -9: b_neg9 += 1
            new_ca, new_pa = balance_player_2013(uid, p["dob_y"], ca0, pa0, p["wrep"], master_peaks.get(uid))
            if new_pa == -10 and uid not in keep_neg10:
                new_pa = -9
            if new_ca > 0: a_pl_ca.append(new_ca)
            if new_pa > 0: a_pl_pa.append(new_pa)
            elif new_pa == -10: a_neg10 += 1
            elif new_pa == -9: a_neg9 += 1
            if uid in ELITE_PLAYER_ANCHORS_2013:
                icon_audit[uid] = (ca0, pa0, new_ca, new_pa)
            raw_pld = p["pld_b80"] if p["pld_b80"] is not None else bytes([10] * 80)
            san_pld = ensure_gk_and_pos_sanity(raw_pld, new_ca)
            pld_b80 = b05.normalize_playing_data_80b(san_pld, new_ca - ca0) if (new_ca < ca0 - 3) else san_pld

        if pt in (1, 3):
            if st_ca0 > 0: b_st_ca.append(st_ca0)
            if st_pa0 > 0: b_st_pa.append(st_pa0)
            new_st_ca, new_st_pa = balance_staff_2013(uid, st_ca0, st_pa0, p["wrep"], cl_job_06)
            if new_st_ca > 0: a_st_ca.append(new_st_ca)
            if new_st_pa > 0: a_st_pa.append(new_st_pa)
            raw_npd = p["npd_b40"] if p["npd_b40"] is not None else bytes([10] * 40)
            npd_b40 = b05.normalize_non_playing_data_40b(raw_npd, new_st_ca - st_ca0) if (new_st_ca < st_ca0 - 6) else raw_npd

        # Valid 2013/14 contract dates (>= June 30, 2014; 0 expired contracts!)
        if cl_r06 >= 0 and cl_team_r06 >= 0:
            wage = clamp(p["wage"], 0, 500_000) if p["wage"] > 0 else 0
            exp_d, exp_y = p["exp_d"], p["exp_y"]
            if exp_y < MIN_EXPIRY_YEAR or (exp_y == MIN_EXPIRY_YEAR and exp_d < MIN_EXPIRY_DOY):
                exp_d, exp_y = MIN_EXPIRY_DOY, MIN_EXPIRY_YEAR
            if exp_y > START_YEAR + 8:
                exp_y = START_YEAR + 5
            st_d, st_y = 180, START_YEAR
        else:
            wage = 0
            exp_d, exp_y = 0, 1900
            st_d, st_y   = 0, 1900

        pd_b8 = p["pd_b8"] if p["pd_b8"] is not None else bytes([10] * 8)
        fn_s = b08.to_fm06_latin1(p["fn"])
        sn_s = b08.to_fm06_latin1(p["sn"])
        cn_s = b08.to_fm06_latin1(p["cn"])
        full_s = b08.to_fm06_latin1(p["full_nm"])

        if nat_u in (UID_SRB, UID_MONTENEGRO, UID_GIBRALTAR, UID_KOSOVO):
            nat_counts_special[nat_u] += 1

        used_uids.add(uid)
        staging.append({
            "kind": "fm14", "uid": uid, "old_r": old_r,
            "pt": pt, "nat_r": nat_r06, "nat_u": nat_u,
            "ca": new_ca if pt in (2, 3) else new_st_ca,
            "pa": new_pa if pt in (2, 3) else new_st_pa,
            "staff_ca": new_st_ca, "staff_pa": new_st_pa,
            "hrep": clamp(p["hrep"], 0, 200), "crep": clamp(p["crep"], 0, 200), "wrep": clamp(p["wrep"], 0, 200),
            "rep": max(p["hrep"], p["crep"], p["wrep"]),
            "fn_s": fn_s, "sn_s": sn_s, "cn_s": cn_s, "full_s": full_s,
            "dob_d": p["dob_d"], "dob_y": p["dob_y"],
            "cl_r": cl_r06, "cl_team_r": cl_team_r06, "cl_job": cl_job_06,
            "nt_team_r": nt_team_r06, "nt_job": nt_job_06,
            "wage": wage, "exp": (exp_d, exp_y), "join": (st_d, st_y),
            "h_cm": p["ht"] if p["ht"] > 0 else 180,
            "w_kg": p["wt"] if p["wt"] > 0 else 75,
            "bcity_r": -1, "other_nats": [],
            "intl_caps": p["intl_caps"], "intl_goals": p["intl_goals"],
            "u21_caps": p["u21_caps"], "u21_goals": p["u21_goals"],
            "pref_form": p["pref_form"], "sec_form": p["sec_form"],
            "att_form": p["att_form"], "def_form": p["def_form"],
            "pd_b8": pd_b8, "pld_b80": pld_b80, "npd_b40": npd_b40,
        })

    # Keep stock FM 2006 officials (pt=4) & award-history retired icons (pt=5)
    for old_r in range(c_p06):
        if old_r in matched_old_rids:
            continue
        op = old_people[old_r]
        if op["uid"] in used_uids:
            continue
        if op["pt"] in (4, 5) or old_r in award_hist_old_rids:
            used_uids.add(op["uid"])
            if op["pt"] in (4, 5):
                staging.append({
                    "kind": "keep_raw", "uid": op["uid"], "old_r": old_r, "pt": op["pt"],
                    "nat_r": op["pb"]["nat"] if op["pb"] else -1, "ca": -1, "rep": -1,
                    "raw": op["raw"], "pd_b8": old_pdata[op["pb"]["pd_rid"]] if (op["pb"] and 0 <= op["pb"]["pd_rid"] < c_pd06) else None,
                })
            else:
                ic_fn = old_fn_by_rid.get(op["pb"]["fn"], ("", -1))[0] if op["pb"] else ""
                ic_sn = old_sn_by_rid.get(op["pb"]["sn"], ("", -1))[0] if op["pb"] else ""
                staging.append({
                    "kind": "ret_icon", "uid": op["uid"], "old_r": old_r, "pt": 5,
                    "nat_r": -1, "ca": -1, "rep": -1, "t_a": op["t_a"],
                    "fn_s": ic_fn, "sn_s": ic_sn,
                })

    # STRICT SINGLE-CHAIRMAN ENFORCEMENT (<= 1 Chairman per club!)
    chair_by_club = collections.defaultdict(list)
    for idx_s, sp in enumerate(staging):
        if sp["kind"] == "fm14" and sp["cl_r"] >= 0:
            base_j = sp["cl_job"] & ~1 if sp["pt"] == 3 else sp["cl_job"]
            if base_j == FM06_JOB_CHAIRMAN:
                chair_by_club[sp["cl_r"]].append(idx_s)
    chairmen_demoted = 0
    for cl_r, idxs in chair_by_club.items():
        if len(idxs) > 1:
            idxs.sort(key=lambda k: (-staging[k]["rep"], -staging[k]["ca"], staging[k]["uid"]))
            for rank_e, k in enumerate(idxs[1:]):
                nj = FM06_JOB_MAN_DIR if rank_e == 0 else FM06_JOB_DIRECTOR
                if staging[k]["pt"] == 3:
                    nj |= 1
                staging[k]["cl_job"] = nj
                chairmen_demoted += 1

    staging.sort(key=lambda x: x["uid"])
    old_to_new_prid = {}
    out_uid_set = set()
    existing_name_dob_13 = set()
    for new_rid, sp in enumerate(staging):
        sp["rid"] = new_rid
        out_uid_set.add(sp["uid"])
        if sp.get("old_r") is not None:
            old_to_new_prid[sp["old_r"]] = new_rid
        if sp["kind"] == "fm14":
            fn_sn = f"{sp['fn_s']} {sp['sn_s']}".strip().lower()
            if fn_sn:
                existing_name_dob_13.add((fn_sn, sp["dob_y"], sp["nat_u"]))
            if sp["cn_s"]:
                existing_name_dob_13.add((sp["cn_s"].strip().lower(), sp["dob_y"], sp["nat_u"]))

    fn_counts = collections.Counter()
    sn_counts = collections.Counter()
    cn_counts = collections.Counter()
    for sp in staging:
        if sp["kind"] == "fm14":
            nr = sp["nat_r"]
            if sp["fn_s"]: fn_counts[(sp["fn_s"], nr)] += 1
            if sp["sn_s"]: sn_counts[(sp["sn_s"], nr)] += 1
            if sp["cn_s"]: cn_counts[(sp["cn_s"], nr)] += 1

    def _rebuild_name_table(tbl_key, counts_map):
        for rid, uid, raw in srv_tbls[tbl_key]:
            rr = ing.Reader(raw, 1)
            s0 = b08.to_fm06_latin1(rr.string()[0]); rr.i16(); nr0 = rr.i32()
            if s0:
                counts_map.setdefault((s0, nr0), 1)
        items = sorted(counts_map.items(), key=lambda kv: (kv[0][1], kv[0][0].lower(), kv[0][0]))
        out_srv, out_cli = [], []
        key2rid = {}
        for rid_i, ((nm_s, nr), cnt_v) in enumerate(items):
            u_asc = 1000 + rid_i
            rec_b = b08.build_fm06_pname_rec(nm_s, nr, rid_i, u_asc, clamp(cnt_v, 1, 30000))
            out_srv.append([rid_i, u_asc, rec_b])
            out_cli.append([rid_i, u_asc, rec_b])
            key2rid[(nm_s, nr)] = rid_i
        srv_tbls[tbl_key] = out_srv
        cli_tbls[tbl_key] = out_cli
        return key2rid

    fn_map = _rebuild_name_table("first_name", fn_counts)
    sn_map = _rebuild_name_table("second_name", sn_counts)
    cn_map = _rebuild_name_table("common_name", cn_counts)

    # Temporarily patch b08.START_YEAR for build_person_exact!
    prev_b08_sy = b08.START_YEAR
    b08.START_YEAR = START_YEAR

    new_pdata, new_pldata, new_npdata = [], [], []
    team_squads   = collections.defaultdict(list)
    team_managers = {}
    team_physios  = collections.defaultdict(list)
    team_coaches  = collections.defaultdict(list)
    club_chairmen = {}
    club_directors = collections.defaultdict(list)
    club_scouts    = collections.defaultdict(list)
    nt_managers    = {}
    nt_physios     = collections.defaultdict(list)
    nt_coaches     = collections.defaultdict(list)

    n_nat_total = len(srv_tbls["nation"])
    built_people = []
    for sp in staging:
        rid = sp["rid"]; uid = sp["uid"]; pt = sp["pt"]
        if sp["kind"] == "fm14":
            pd_r = len(new_pdata)
            new_pdata.append((0, sp["pd_b8"], pd_r, 1000 + pd_r))
            pld_r = -1
            if pt in (2, 3):
                pld_r = len(new_pldata)
                new_pldata.append((0, sp["pld_b80"], pld_r, 1000 + pld_r))
            npd_r = -1
            if pt in (1, 3):
                npd_r = len(new_npdata)
                new_npdata.append((0, sp["npd_b40"], npd_r, 1000 + npd_r))
            fn_r = fn_map.get((sp["fn_s"], sp["nat_r"]), -1) if sp["fn_s"] else -1
            sn_r = sn_map.get((sp["sn_s"], sp["nat_r"]), -1) if sp["sn_s"] else -1
            cn_r = cn_map.get((sp["cn_s"], sp["nat_r"]), -1) if sp["cn_s"] else -1
            raw_p = b08.build_person_exact(sp, pd_r, pld_r, npd_r, fn_r, sn_r, cn_r, tpl_pl, tpl_np, n_nat_total)
            if sp["cl_team_r"] >= 0:
                if pt in (2, 3):
                    team_squads[sp["cl_team_r"]].append(rid)
                base_j = sp["cl_job"] & ~1 if pt == 3 else sp["cl_job"]
                if base_j == FM06_JOB_MANAGER:
                    team_managers[sp["cl_team_r"]] = rid
                elif base_j == FM06_JOB_CHAIRMAN and sp["cl_r"] >= 0:
                    club_chairmen[sp["cl_r"]] = rid
                elif base_j in (FM06_JOB_DIRECTOR, FM06_JOB_MAN_DIR, FM06_JOB_DOF) and sp["cl_r"] >= 0:
                    club_directors[sp["cl_r"]].append(rid)
                elif base_j == FM06_JOB_SCOUT and sp["cl_r"] >= 0:
                    club_scouts[sp["cl_r"]].append(rid)
                elif base_j == FM06_JOB_PHYSIO:
                    team_physios[sp["cl_team_r"]].append(rid)
                elif base_j in (FM06_JOB_ASST_MGR, FM06_JOB_COACH):
                    team_coaches[sp["cl_team_r"]].append(rid)
            if sp["nt_team_r"] >= 0 and sp["nt_job"] > 0:
                if sp["nt_job"] == FM06_JOB_MANAGER:
                    nt_managers[sp["nt_team_r"]] = rid
                elif sp["nt_job"] == FM06_JOB_PHYSIO:
                    nt_physios[sp["nt_team_r"]].append(rid)
                else:
                    nt_coaches[sp["nt_team_r"]].append(rid)
            built_people.append((sp["nat_r"], -sp["ca"], -sp["rep"], rid, raw_p))
        elif sp["kind"] == "keep_raw":
            buf = bytearray(sp["raw"])
            struct.pack_into("<i", buf, 0, rid)
            struct.pack_into("<ii", buf, len(buf) - 8, rid, uid)
            if pt == 4:
                rr = ing.Reader(buf, 5)
                rr.raw(24); no = rr.i8()
                if no > 0: rr.raw(no * 23)
                p_fn = rr.p
                ofn = rr.i32(); osn = rr.i32(); ocn = rr.i32()
                rr.string(); rr.date(); rr.u8(); rr.i32()
                p_a8 = rr.p; rr.i32(); rr.raw(4)
                rr.i32(); rr.u8(); rr.date(); rr.i32(); rr.u8(); rr.date(); rr.u8()
                p_pd = rr.p; rr.i32()
                nfn = fn_map.get(old_fn_by_rid.get(ofn, ("", -1)), -1) if ofn >= 0 else -1
                nsn = sn_map.get(old_sn_by_rid.get(osn, ("", -1)), -1) if osn >= 0 else -1
                ncn = cn_map.get(old_cn_by_rid.get(ocn, ("", -1)), -1) if ocn >= 0 else -1
                struct.pack_into("<iii", buf, p_fn, nfn, nsn, ncn)
                struct.pack_into("<i", buf, p_a8, -1)
                if sp["pd_b8"] is not None:
                    pd_r = len(new_pdata)
                    new_pdata.append((0, sp["pd_b8"], pd_r, 1000 + pd_r))
                    struct.pack_into("<i", buf, p_pd, pd_r)
                else:
                    struct.pack_into("<i", buf, p_pd, -1)
            built_people.append((sp["nat_r"], -sp["ca"], -sp["rep"], rid, bytes(buf)))
        else:
            out_i = bytearray(struct.pack("<iB", rid, 5))
            b05.w_fm06_str(out_i, sp.get("fn_s", ""), 0)
            b05.w_fm06_str(out_i, sp.get("sn_s", ""), 0)
            out_i.append(0)
            out_i.extend(struct.pack("<hii", sp.get("t_a", 0), rid, uid))
            built_people.append((-1, 1, 1, rid, bytes(out_i)))

    b08.START_YEAR = prev_b08_sy

    # Rebuild TEAM_BASE, CLUB, NATION, AWARD_HISTORY & import FULL 2006..2013 COMP_HISTORY from FM14!
    for i, rec in enumerate(srv_team):
        trid, tuid, rawb = rec
        ttag, orep, odiv, oldiv, ostad, omgr, owner_r = team_meta[trid]
        if ttag == 10:
            ndiv  = new_team_div.get(trid, odiv)
            nldiv = team_fm14_ldiv.get(trid, odiv)
            nrep  = team_new_rep.get(trid, orep)
            nlpos = team_fm14_lpos.get(trid, None)
            ncc_rid, ncc_seed = team_new_cc.get(trid, (-1, 0))
            srv_team[i][2] = b08.rewrite_fm06_team_base(
                rawb, rep=nrep, div_rid=ndiv, last_div_rid=nldiv,
                last_pos=nlpos, cc_rid=ncc_rid, cc_seed=ncc_seed,
                manager_rid=team_managers.get(trid, -1),
                squad_rids=team_squads.get(trid, [])[:85],
                clear_staff_lists=True,
                physios_rids=team_physios.get(trid, [])[:6],
                coaches_rids=team_coaches.get(trid, [])[:16],
            )
        elif ttag == 11:
            srv_team[i][2] = b08.rewrite_fm06_team_base(
                rawb, manager_rid=nt_managers.get(trid, -1),
                clear_staff_lists=True,
                physios_rids=nt_physios.get(trid, [])[:4],
                coaches_rids=nt_coaches.get(trid, [])[:12],
            )

    for cr06, rec in enumerate(srv_tbls["club"]):
        cu06 = rec[1]
        tr_ov, yt_ov = fm14_club_fac.get(cu06, (None, None))
        srv_tbls["club"][cr06][2] = b08.scrub_club_record(
            rec[2], True, old_to_new_prid, out_uid_set,
            train_override=tr_ov, youth_override=yt_ov,
            chairman_override=club_chairmen.get(cr06, -1),
            directors_override=club_directors.get(cr06, []),
            scouts_override=club_scouts.get(cr06, []),
        )
        cli_tbls["club"][cr06][2] = b08.scrub_club_record(
            cli_tbls["club"][cr06][2], False, old_to_new_prid, out_uid_set,
            train_override=tr_ov, youth_override=yt_ov,
        )

    for nr06, rec in enumerate(srv_tbls["nation"]):
        srv_tbls["nation"][nr06][2] = b08.scrub_nation_server_refs(rec[2], old_to_new_prid, out_uid_set)

    for rec in fm06_aw_hist:
        if rec is None:
            continue
        rec[2] = old_to_new_prid.get(rec[2], -1) if rec[2] >= 0 else -1
        rec[3] = old_to_new_prid.get(rec[3], -1) if rec[3] >= 0 else -1
        rec[4] = old_to_new_prid.get(rec[4], -1) if rec[4] >= 0 else -1

    # Import FULL 2005..2013 COMP_HISTORY from FM14 (strictly year <= 2013, 0 future winners, 0 reserve leaks!)
    # Strip any stock row with year > 2013 (defensive)
    fm06_comp_hist = [rec for rec in fm06_comp_hist if (rec is None or rec[1] <= START_YEAR)]
    ch_index_by_key = {(rec[0], rec[1]): idx for idx, rec in enumerate(fm06_comp_hist) if rec is not None}
    max_ch_uid = max((rec[4] for rec in fm06_comp_hist if rec is not None), default=0)
    ch_added = ch_updated = 0

    def _resolve_fm14_slot_to_fm06_team(slot):
        if slot is None:
            return -1
        is_nat, owner_u, _tt = slot
        if owner_u <= 0:
            return -1
        if is_nat:
            nr = nat_u2r.get(owner_u, -1)
            return nat_to_team.get(nr, -1) if nr >= 0 else -1
        c_u = FM14_GIB_CLUB_REMAP.get(owner_u, owner_u)
        c_r = club_u2r.get(c_u, -1)
        if c_r < 0:
            return -1
        tr = club_to_main_team.get(c_r, -1)
        return tr if (tr >= 0 and team_types.get(tr, -1) == 0) else -1

    for row14 in sorted(srv14["comp_hist"], key=lambda r: (r["comp_uid"], r["year"])):
        yr_h = row14["year"]
        if yr_h < 2005 or yr_h > START_YEAR:
            continue
        cu06 = FM14_TO_FM06_COMP_ALIAS.get(row14["comp_uid"], row14["comp_uid"])
        cr = comp_u2r.get(cu06, -1)
        if cr < 0:
            continue
        t1 = _resolve_fm14_slot_to_fm06_team(row14["slots"][0])
        t2 = _resolve_fm14_slot_to_fm06_team(row14["slots"][1])
        t3 = _resolve_fm14_slot_to_fm06_team(row14["slots"][2])
        if t1 < 0:
            continue
        st_r = stad_u2r.get(row14["stad_uid"], -1) if row14["stad_uid"] > 0 else -1
        key = (cr, yr_h)
        if key in ch_index_by_key:
            if yr_h >= 2006:
                fm06_comp_hist[ch_index_by_key[key]][2] = [t1, t2, t3, -1, -1, st_r]
                ch_updated += 1
        else:
            max_ch_uid += 1
            fm06_comp_hist.append([cr, yr_h, [t1, t2, t3, -1, -1, st_r], len(fm06_comp_hist), max_ch_uid])
            ch_index_by_key[key] = len(fm06_comp_hist) - 1
            ch_added += 1
    print(f"  COMP_HISTORY synced from FM14 (<=2013): +{ch_added:,} added, {ch_updated:,} updated (0 future winners, 0 reserve leaks)")

    # [6/7] Write server_db.dat, client_db.dat, people_db.dat, lang_db.dat & FM14->FM06 pl_hist_*
    print("[6/7] Writing server_db.dat, client_db.dat, people_db.dat, lang_db.dat & pl_hist_*...")
    srv_out = bytearray(srv_hdr)
    for name, _ in shared_spec:
        tbl = srv_tbls[name]
        srv_out.extend(struct.pack("<i", len(tbl)))
        for _, _, raw in tbl:
            srv_out.extend(raw)
    srv_out.extend(struct.pack("<i", len(srv_team)))
    for _, _, raw in srv_team:
        srv_out.extend(raw)
    srv_out.extend(struct.pack("<i", len(srv_weather)))
    for _, _, raw in srv_weather:
        srv_out.extend(raw)
    srv_out.extend(struct.pack("<i", len(srv_ptype)))
    for _, _, raw in srv_ptype:
        srv_out.extend(raw)
    srv_out.extend(struct.pack("<i", len(fm06_aw_hist)))
    for rec in fm06_aw_hist:
        srv_out.extend(b"\x01" if rec is None else b08.pack_award_hist(rec))
    srv_out.extend(struct.pack("<i", len(fm06_comp_hist)))
    for rec in fm06_comp_hist:
        srv_out.extend(b"\x01" if rec is None else b08.pack_comp_hist(rec))
    srv_out.extend(srv_rem_after_ch)
    open(os.path.join(out_dir, "server_db.dat"), "wb").write(srv_out)

    cli_out = bytearray(cli_hdr)
    for name, _ in shared_spec:
        tbl = cli_tbls[name]
        cli_out.extend(struct.pack("<i", len(tbl)))
        for _, _, raw in tbl:
            cli_out.extend(raw)
    cli_out.extend(cli_tail)
    open(os.path.join(out_dir, "client_db.dat"), "wb").write(cli_out)

    built_people.sort(key=lambda x: (x[0], x[1], x[2], x[3]))
    ppl_out = bytearray(p06_hdr9)
    ppl_out.extend(struct.pack("<4i", len(built_people), len(new_pdata), len(new_pldata), len(new_npdata)))
    for _, _, _, _, raw_p in built_people:
        ppl_out.extend(raw_p)
    ppl_out.extend(struct.pack("<i", len(new_pdata)))
    for fl, b8, rr, uu in new_pdata:
        ppl_out.append(fl); ppl_out.extend(b8); ppl_out.extend(struct.pack("<ii", rr, uu))
    ppl_out.extend(struct.pack("<i", len(new_pldata)))
    for fl, b80, rr, uu in new_pldata:
        ppl_out.append(fl); ppl_out.extend(b80); ppl_out.extend(struct.pack("<ii", rr, uu))
    ppl_out.extend(struct.pack("<i", len(new_npdata)))
    for fl, b40, rr, uu in new_npdata:
        ppl_out.append(fl); ppl_out.extend(b40); ppl_out.extend(struct.pack("<ii", rr, uu))
    ppl_out.extend(struct.pack("<ii", 0, 0))
    open(os.path.join(out_dir, "people_db.dat"), "wb").write(ppl_out)

    lang_stats = patch_lang_db_2013_14(
        os.path.join(src_fm06, "lang_db.dat"),
        os.path.join(out_dir, "lang_db.dat"),
        [(s[0], s[1], s[2], s[3], s[4]) for s in added_nat_specs],
        added_lang_clubs,
        added_stadiums,
    )

    # Translate FM14 pl_hist_* (30B rows) -> FM06 pl_hist_* (17B rows) strictly <= 2012 (through 2012/13)!
    fm06_hi_hdr = open(os.path.join(src_fm06, "pl_hist_index.dat"), "rb").read(9)
    fm06_hd_hdr = open(os.path.join(src_fm06, "pl_hist_id.dat"), "rb").read(9)
    fm06_ht_hdr = open(os.path.join(src_fm06, "pl_hist_dt.dat"), "rb").read(9)

    h14_idx = open(os.path.join(fm14_dir, "pl_hist_index.dat"), "rb").read()
    h14_id  = open(os.path.join(fm14_dir, "pl_hist_id.dat"), "rb").read()
    h14_dt  = open(os.path.join(fm14_dir, "pl_hist_dt.dat"), "rb").read()

    c_h14 = struct.unpack_from("<i", h14_idx, 9)[0]
    hist_by_uid = {}
    h_rows_total = 0
    for i in range(c_h14):
        p_uid, slot = struct.unpack_from("<ii", h14_idx, 13 + i * 8)
        if p_uid not in out_uid_set:
            continue
        off0, off1 = struct.unpack_from("<ii", h14_id, 9 + slot * 8)
        if off0 < 0 or off1 < off0 or (9 + off1 + 30) > len(h14_dt):
            continue
        rows = []
        pos = off0
        guard = 0
        while 0 <= pos <= off1 and (9 + pos + 30) <= len(h14_dt) and guard < 40:
            guard += 1
            yr, fl, apps, gls, fee, cl_u14, _cl2, _c1, _c2, _f14, nxt = struct.unpack_from("<HBBBi4iBi", h14_dt, 9 + pos)
            if 1920 <= yr <= START_YEAR - 1:
                cl_mapped = FM14_GIB_CLUB_REMAP.get(cl_u14, cl_u14)
                cl_val = cl_mapped if cl_mapped in club_u2r else -1
                rows.append((yr, fl, apps, gls, fee, cl_val))
            if nxt <= pos or nxt > off1:
                break
            pos = nxt
        if rows:
            hist_by_uid[p_uid] = rows
            h_rows_total += len(rows)

    sorted_h_uids = sorted(hist_by_uid.keys())
    hi_out = bytearray(fm06_hi_hdr); hi_out.extend(struct.pack("<i", len(sorted_h_uids)))
    hd_out = bytearray(fm06_hd_hdr)
    ht_out = bytearray(fm06_ht_hdr)
    cur_off = 0
    for sl_i, pu in enumerate(sorted_h_uids):
        rows = hist_by_uid[pu]
        hi_out.extend(struct.pack("<ii", pu, sl_i))
        hd_out.extend(struct.pack("<ii", cur_off, cur_off + (len(rows) - 1) * 17))
        for ri, (yr, fl, apps, gls, fee, cl_val) in enumerate(rows):
            nxt = (cur_off + 17) if (ri + 1 < len(rows)) else -1
            ht_out.extend(struct.pack("<HBBBiii", yr, fl, clamp(apps, 0, 255), clamp(gls, 0, 255), fee, cl_val, nxt))
            cur_off += 17
    open(os.path.join(out_dir, "pl_hist_index.dat"), "wb").write(hi_out)
    open(os.path.join(out_dir, "pl_hist_id.dat"), "wb").write(hd_out)
    open(os.path.join(out_dir, "pl_hist_dt.dat"), "wb").write(ht_out)

    # [7/7] Export regens_2013_14.bin/.json (1998+ ONLY), clean lnc/all, .edt/.ddt, db_profile.ini
    print("[7/7] Exporting regens_2013_14.bin/.json (1998+ waves ONLY), clean lnc/all & db_profile.ini...")
    nat_top_club = {}
    nat_top_rep  = {}
    for cr, tr in club_to_main_team.items():
        nu = nat_r2u.get(club_r2nat.get(cr, -1), -1)
        cu = club_r2u[cr]
        rv = _rep_of(tr)
        if nu > 0 and rv > nat_top_rep.get(nu, -1):
            nat_top_rep[nu] = rv
            nat_top_club[nu] = cu

    regens, yr_counts = export_historical_regens_2013(
        conn, out_dir, out_uid_set, existing_name_dob_13,
        set(club_u2r.keys()), set(nat_u2r.keys()), nat_top_club
    )
    conn.close()

    for fn in ("Friendlies.edt", "patch.edt", "harchester.ddt", "harchester.edt"):
        sp_f = os.path.join(src_fm06, fn)
        if os.path.isfile(sp_f):
            shutil.copy2(sp_f, os.path.join(out_dir, fn))

    lnc_src_dir = os.path.join(src_fm06, "lnc", "all")
    lnc_dst_dir = os.path.join(out_dir, "lnc", "all")
    if os.path.isdir(lnc_src_dir):
        os.makedirs(lnc_dst_dir, exist_ok=True)
        for fn in os.listdir(lnc_src_dir):
            sp_f = os.path.join(lnc_src_dir, fn)
            dp_f = os.path.join(lnc_dst_dir, fn)
            if not os.path.isfile(sp_f):
                continue
            fl = fn.lower()
            if fl == "russian.lnc":
                open(dp_f, "wb").write(
                    b"# Clean 2013/14 profile: Cyrillic club/competition overrides intentionally cleared.\n"
                    b"# Russian UI strings and Russian nation names remain intact.\n"
                )
            elif fl in ("fake.lnc", "nleague.lnc"):
                raw_b = open(sp_f, "rb").read()
                enc = "utf-16" if raw_b.startswith((b"\xff\xfe", b"\xfe\xff")) else "latin-1"
                txt = raw_b.decode(enc, errors="replace")
                new_lines = [
                    ("# " + ln) if (("FAKE_NATIONAL_TEAM" in ln or "CHANGE_PLAYER_NAME" in ln) and not ln.lstrip().startswith("#")) else ln
                    for ln in txt.splitlines(True)
                ]
                open(dp_f, "wb").write("".join(new_lines).encode(enc))
            else:
                shutil.copy2(sp_f, dp_f)

    profile_ini = (
        "[Profile]\n"
        "id=2013_14\n"
        "display_name=2013/14\n"
        "start_year=2013\n"
        "modern_formats=0\n"
        "modern_subs_5in3=0\n"
        "var_enabled=0\n"
        "nations_league_enabled=0\n"
        "currency_mult=1.00\n"
        "graphics_overlay=2013_14\n"
    )
    open(os.path.join(out_dir, "db_profile.ini"), "w", encoding="utf-8", newline="\n").write(profile_ini)

    print("\n================ 2013/14 DB BUILD & BALANCE SUMMARY ================")
    print(f"Elapsed: {time.time() - t0:.1f}s | Output: {out_dir}")
    print(f"Nations: {len(srv_tbls['nation'])} (SRB={nat_counts_special[UID_SRB]:,}, MNE={nat_counts_special[UID_MONTENEGRO]:,}, "
          f"GIB={nat_counts_special[UID_GIBRALTAR]:,} ACTIVE Day 1; KOS DORMANT)")
    print(f"People : total={len(built_people):,} | pl_hist={len(sorted_h_uids):,} players ({h_rows_total:,} rows <= 2012) | "
          f"chairmen_demoted={chairmen_demoted} | comp_hist_added={ch_added}")
    print(f"Players CA | BEFORE: mean={statistics.mean(b_pl_ca):.2f} med={statistics.median(b_pl_ca):.1f} p95={b05.pct(b_pl_ca,0.95)} p99={b05.pct(b_pl_ca,0.99)} >180={sum(1 for x in b_pl_ca if x>180)}")
    print(f"           | AFTER : mean={statistics.mean(a_pl_ca):.2f} med={statistics.median(a_pl_ca):.1f} p95={b05.pct(a_pl_ca,0.95)} p99={b05.pct(a_pl_ca,0.99)} >180={sum(1 for x in a_pl_ca if x>180)}")
    print(f"Players PA | BEFORE: mean={statistics.mean(b_pl_pa):.2f} med={statistics.median(b_pl_pa):.1f} p95={b05.pct(b_pl_pa,0.95)} p99={b05.pct(b_pl_pa,0.99)} >185={sum(1 for x in b_pl_pa if x>185)} (-10={b_neg10}, -9={b_neg9})")
    print(f"           | AFTER : mean={statistics.mean(a_pl_pa):.2f} med={statistics.median(a_pl_pa):.1f} p95={b05.pct(a_pl_pa,0.95)} p99={b05.pct(a_pl_pa,0.99)} >185={sum(1 for x in a_pl_pa if x>185)} (-10={a_neg10}, -9={a_neg9})")
    print(f"Staff   CA | BEFORE: mean={statistics.mean(b_st_ca):.2f} med={statistics.median(b_st_ca):.1f} p95={b05.pct(b_st_ca,0.95)} p99={b05.pct(b_st_ca,0.99)} >180={sum(1 for x in b_st_ca if x>180)}")
    print(f"           | AFTER : mean={statistics.mean(a_st_ca):.2f} med={statistics.median(a_st_ca):.1f} p95={b05.pct(a_st_ca,0.95)} p99={b05.pct(a_st_ca,0.99)} >180={sum(1 for x in a_st_ca if x>180)}")
    print("Icons audit:", ", ".join(f"{u}:{v[0]}/{v[1]}->{v[2]}/{v[3]}" for u, v in sorted(icon_audit.items())))
    print(f"lang_db    : Cyrillic clubs={lang_stats['after_cyr_clubs']}, comps={lang_stats['after_cyr_comps']} (RU nations intact={lang_stats['ru_nations_cyr']})")
    print(f"Regens 2013: {len(regens):,} exported across {len(yr_counts)} debut years (2014..2026, dob>=1998), 0 duplicates vs 2013/14 DB")
    for rg in regens[:15]:
        print(f"  {rg['full_name']:22s} | dob={rg['dob_year']} yr={rg['debut_year']} | pos={rg['pos_name']:3s} | club={rg['debut_club_uid']:6d} | nat={rg['nation_uid']:4d} | CA/PA={rg['start_ca']}/{rg['target_pa']}")


if __name__ == "__main__":
    main()
