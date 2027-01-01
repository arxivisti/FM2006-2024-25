#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
build_db_2005_06.py -- Clean-Room CC0 Classic 2005/06 Isolated Profile Builder
==============================================================================
Builds an isolated classic 2005/06 profile (data/db_profiles/2005_06/) strictly from
a read-only stock FM 2006 (6.0.2f72973) database and historical_master.sqlite:
  - ZERO writes to stock DB, 2024/25 DB, 2026/27 DB, or any game executable.
  - Preserves 100% of classic/later-defunct clubs, UIDs, stadiums, rosters, divisions,
    and 1990s-2005 competition/player history.
  - Keeps Serbia & Montenegro (802) unified in 2005/06 while appending 3 dormant nations
    (Montenegro 68002127, Kosovo 68002128, Gibraltar 68002129, fifa_member=0) ready for
    timeline-gated geopolitical evolution (SCG -> SRB + MNE in summer 2006).
  - Applies multi-era sustained peak_ca + controlled attribute normalization to BOTH
    players and staff, eliminating classic FM 2006 CA/PA inflation while preserving
    authentic icons and individual tactical profiles.
  - Exports verified SCG->MNE player UIDs (scg_to_mne_uids.bin) and balanced historical
    youth regens (regens_2005_06.json + regens_2005_06.bin) spanning 2006..2026.
"""

import argparse
import collections
import json
import os
import re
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
import fm_source_paths as fmsp

UID_SCG        = 802
UID_MONTENEGRO = 68002127
UID_KOSOVO     = 68002128
UID_GIBRALTAR  = 68002129

# Genuine 2005/06 all-time / world-class player anchors (UID -> optional (min_ca, target_pa_override))
ELITE_PLAYER_ANCHORS = {
    3301294: (188, 194),  # Ronaldinho
    9888:    (186, 192),  # Thierry Henry
    105986:  (184, 190),  # Andriy Shevchenko
    8076:    (183, 192),  # Zinedine Zidane
    707715:  (182, 193),  # Ronaldo Nazario
    5108390: (180, 193),  # Wayne Rooney
    11133:   (183, 192),  # Gianluigi Buffon
    310625:  (181, 191),  # Kaka
    142173:  (181, 191),  # Zlatan Ibrahimovic
    105788:  (181, 188),  # Samuel Eto'o
    2004697: (180, 188),  # Frank Lampard
    108658:  (180, 189),  # Steven Gerrard
    108625:  (180, 188),  # John Terry
    5640119: (180, 189),  # Petr Cech
    6700151: (179, 190),  # Iker Casillas
    4200583: (179, 188),  # Xavi
    2007286: (179, 185),  # Patrick Vieira
    12415:   (178, 186),  # Michael Ballack
    735216:  (169, 196),  # Cristiano Ronaldo
    7458500: (155, -10),  # Lionel Messi (stays -10 elite!)
    821112:  (174, 186),  # Fernando Torres
    653054:  (130, 186),  # Luka Modric (upgraded from -8 via multi-era Ballon d'Or career!)
    2001403: (179, 188),  # Adriano
}

# Genuine 2005/06 legendary managers (UID -> (target_ca, target_pa))
ELITE_MANAGER_ANCHORS = {
    2020287: (186, 196),  # Sir Alex Ferguson
    4211801: (186, 195),  # Jose Mourinho
    2020187: (185, 195),  # Arsene Wenger
    4203246: (181, 189),  # Rafa Benitez
    703417:  (184, 192),  # Carlo Ancelotti
    703307:  (184, 192),  # Fabio Capello
    703165:  (183, 190),  # Marcello Lippi
    4200630: (180, 188),  # Frank Rijkaard
    2020189: (181, 188),  # Guus Hiddink
}

# Authentic historical youth-academy debut clubs for headline future regens
# (every UID binary-verified against stock FM 2006 6.0.2 lang_db.dat!)
CURATED_DEBUT_CLUB_UIDS = {
    1800156772: 928,      # Toni Kroos -> Hansa Rostock
    1835011448: 915,      # Thomas Muller -> FC Bayern
    1835007944: 915,      # Mats Hummels -> FC Bayern
    91003875:   905,      # Ilkay Gundogan -> VfL Bochum
    1828009441: 708,      # Kyle Walker -> Sheffield United
    1814000219: 95,       # Angel Di Maria -> Rosario Central
    1867030171: 1687,     # David De Gea -> Atletico Madrid
    1828049320: 728,      # Harry Kane -> Tottenham
    85139014:   826,      # Kylian Mbappe -> AS Monaco
    1829179241: 1295,     # Erling Haaland -> Bryne FK
    1829232937: 609,      # Jude Bellingham -> Birmingham City
    1818004457: 258,      # Kevin De Bruyne -> KRC Genk
    1818026122: 258,      # Thibaut Courtois -> KRC Genk
    1900256231: 1708,     # Lamine Yamal -> FC Barcelona
    1828122642: 602,      # Bukayo Saka -> Arsenal
    1828108494: 679,      # Phil Foden -> Manchester City
    1837024025: 1007,     # Virgil van Dijk -> FC Groningen
    1819302146: 322,      # Vinicius Junior -> Flamengo
    1867293495: 1772,     # Pedri -> Las Palmas
    1867217524: 1777,     # Rodri -> Villarreal
    1828106491: 735,      # Declan Rice -> West Ham
    1828108035: 630,      # Reece James -> Chelsea
    1849039004: 828,      # William Saliba -> Saint-Etienne
    92039023:   960,      # Joshua Kimmich -> VfB Stuttgart
    85140178:   884,      # Ousmane Dembele -> Stade Rennais
    1819058734: 326,      # Alisson -> Internacional
    1864016316: 129832,   # Jan Oblak -> Olimpija Ljubljana
    1855041632: 1487,     # Bernardo Silva -> Benfica
    1855070299: 1487,     # Ruben Dias -> Benfica
    83174762:   1478,     # Vitinha -> FC Porto
    1814110660: 93,       # Lautaro Martinez -> Racing Club
    78074594:   1922,     # Federico Valverde -> Penarol
    67228634:   1736,     # Achraf Hakimi -> Real Madrid
    1835017428: 908,      # Marc-Andre ter Stegen -> B. Monchengladbach
    1853095137: 1404,     # Martin Odegaard -> Stromsgodset
    1843124203: 1471,     # Bruno Fernandes -> Boavista
    98028755:   5370001,  # Mohamed Salah -> El Mokawloon
    18004418:   858,      # Eden Hazard -> Lille
    78000335:   992,      # Luis Suarez -> Ajax
}

# Known Montenegrin clubs in stock 2005/06 SCG DB (SuperLeague + First/Second League Montenegro)
MNE_CLUB_UIDS_2005 = {
    130827, 131120, 136474, 136475, 136476, 136477, 401748, 1102443,
    5740813, 5742716, 5742980, 5742983, 5742995, 5742998, 5744823, 5744873,
    5745944, 5747123, 5753204, 5754719, 5755130, 5755132, 5755136, 5755142,
    5756187, 5773564
}

# Verified 2006-2010 Montenegro national team internationals in stock 2005/06 DB
# (including stars already retired before FM24 so cross-era 2024_25 matching alone misses them)
CURATED_MNE_2006_PLAYER_UIDS = {
    830573,   # Mirko Vucinic (Lecce)
    132669,   # Andrija Delibasic
    5753466,  # Simon Vukcevic (Partizan)
    5748663,  # Marko Basa
    115643,   # Branko Boskovic
    120775,   # Radoslav Batak
    5753487,  # Milan Purovic
    5753457,  # Igor Burzanovic
    132661,   # Milorad Pekovic
    132874,   # Jovan Tanasijevic
    5744009,  # Dragan Bogavac
    5744888,  # Mladen Kascelan
    5755662,  # Savo Pavicevic
    132841,   # Vukasin Poleksic
    5744183,  # Mitar Novakovic
    5748647,  # Vladimir Bozovic
    5750043,  # Darko Bozovic
    132879,   # Milan Jovanovic (MNE)
    132847,   # Ivan Boskovic
}

# Montenegrin cities (lowercase English names in stock 2005/06 DB, city nat_rid @ offset +11 == scg_rid)
MNE_CITY_NAMES_2005 = {
    "podgorica", "titograd", "niksic", "nikšić", "cetinje", "kotor", "bar", "budva",
    "berane", "ivangrad", "bijelo polje", "herceg novi", "pljevlja", "tivat", "ulcinj",
    "danilovgrad", "mojkovac", "rozaje", "rožaje", "plav", "kolasin", "kolašin",
    "petrovac", "golubovci", "tuzi", "radanovici", "radanovići", "sutomore", "risan", "zelenika"
}

# Authentic 2005/06 Real Name Fix for Competitions (UID -> (long_name, short_name, three_letter))
# Every UID binary-verified against stock FM 2006 6.0.2 lang_db.dat.
REAL_2005_06_COMP_NAMES = {
    1301394: ("UEFA Champions League", "Champions League", "UCL"),
    1301395: ("UEFA Cup Winners' Cup", "Cup Winners' Cup", "CWC"),
    1301396: ("UEFA Cup", "UEFA Cup", "UC"),
    1301397: ("UEFA Super Cup", "UEFA Super Cup", "USC"),
    1301398: ("UEFA Intertoto Cup", "Intertoto Cup", "UIC"),
    1301385: ("FIFA World Cup", "World Cup", "WC"),
    1301388: ("UEFA European Championship", "Euro Championship", "EUR"),
    131306:  ("FIFA Confederations Cup", "Confederations Cup", "FCC"),
    1301390: ("Africa Cup of Nations", "Africa Cup of Nations", "CAN"),
    102414:  ("AFC Asian Cup", "Asian Cup", "AFC"),
    150783:  ("UEFA European U21 Championship", "Euro U21 Champ.", "U21"),
    150784:  ("UEFA European U21 Championship Qual.", "Euro U21 Quals", "21Q"),
    150786:  ("UEFA European U19 Championship", "Euro U19 Champ.", "U19"),
    121092:  ("FIFA Club World Championship", "Club World Champ.", "CWC"),
    102415:  ("Copa Libertadores", "Copa Libertadores", "LIB"),
    11:      ("FA Premier League", "Premier League", "EPL"),
    12:      ("Football League Championship", "Championship", "CH"),
    13:      ("Football League One", "League One", "L1"),
    14:      ("Football League Two", "League Two", "L2"),
    1301426: ("The FA Cup", "FA Cup", "FA"),
    1301427: ("Football League Cup", "League Cup", "LC"),
    1301428: ("FA Community Shield", "Community Shield", "CS"),
    22:      ("Bundesliga", "Bundesliga", "BL1"),
    23:      ("2. Bundesliga", "2. Bundesliga", "BL2"),
    26:      ("Regionalliga Nord", "Regionalliga Nord", "RLN"),
    27:      ("Regionalliga Süd", "Regionalliga Süd", "RLS"),
    1301410: ("DFB-Pokal", "DFB-Pokal", "DFB"),
    109135:  ("DFB-Ligapokal", "Ligapokal", "LPK"),
    32:      ("Serie A", "Serie A", "SA"),
    33:      ("Serie B", "Serie B", "SB"),
    1301412: ("Coppa Italia", "Coppa Italia", "CI"),
    1301414: ("Supercoppa Italiana", "Supercoppa", "SC"),
    67:      ("Primera División", "Primera División", "PD"),
    68:      ("Segunda División", "Segunda División", "SD"),
    1301422: ("Copa del Rey", "Copa del Rey", "CdR"),
    1301423: ("Supercopa de España", "Supercopa", "SC"),
    16:      ("Ligue 1", "Ligue 1", "L1"),
    17:      ("Ligue 2", "Ligue 2", "L2"),
    18:      ("Championnat National", "National", "NAT"),
    1301407: ("Coupe de France", "Coupe de France", "CdF"),
    1301408: ("Coupe de la Ligue", "Coupe de la Ligue", "CdL"),
    109288:  ("Trophée des Champions", "Trophée des Champ.", "TdC"),
    29:      ("Eredivisie", "Eredivisie", "ERE"),
    30:      ("Eerste Divisie", "Eerste Divisie", "EER"),
    1301411: ("KNVB Cup", "KNVB Cup", "KNVB"),
    120861:  ("Johan Cruyff Shield", "Cruyff Shield", "JCS"),
    45:      ("Scottish Premier League", "Scottish Premier", "SPL"),
    60:      ("SuperLiga", "SuperLiga", "SL"),
    61:      ("Liga de Honra", "Liga de Honra", "LH"),
    1301421: ("Taça de Portugal", "Taça de Portugal", "TdP"),
    115065:  ("Supertaça Cândido de Oliveira", "Supertaça", "ST"),
    1:       ("Jupiler League", "Jupiler League", "JL"),
    6:       ("Superligaen", "Superligaen", "DSL"),
    50:      ("Allsvenskan", "Allsvenskan", "ALL"),
    130486:  ("Russian Premier League", "Premier League", "RPL"),
    130487:  ("Russian First Division", "First Division", "RD1"),
    5314301: ("Vyshcha Liha", "Vyshcha Liha", "UVL"),
    5314302: ("Persha Liha", "Persha Liha", "UPL"),
    130286:  ("Süper Lig", "Süper Lig", "SL"),
    129650:  ("Alpha Ethniki", "Alpha Ethniki", "AE"),
    129558:  ("Orange Ekstraklasa", "Ekstraklasa", "EKS"),
    102423:  ("Campeonato Brasileiro Série A", "Série A", "BRA"),
    102421:  ("Primera División Argentina", "Primera División", "ARG"),
}

# Authentic English/Latin club name polish for 2005/06 (UID -> (long_name, short_name))
REAL_2005_06_CLUB_NAMES = {
    1885:    ("Dynamo Kyiv", "Dynamo Kyiv"),
    482813:  ("Dynamo-2 Kyiv", "Dynamo-2 Kyiv"),
    482956:  ("Dynamo-3 Kyiv", "Dynamo-3 Kyiv"),
    1301108: ("Zenit St. Petersburg", "Zenit"),
    868:     ("Paris Saint-Germain", "PSG"),
}

# Russian nation names for lang_id=21 (keeping Russian UI + authentic 2005/06 SCG + dormant nations)
RU_NATION_NAMES_2005 = {
    UID_SCG:        ("Сербия и Черногория", "Сербия и Черногория", "SCG", "сербско-черногорский"),
    UID_MONTENEGRO: ("Черногория", "Черногория", "MNE", "черногорский"),
    UID_KOSOVO:     ("Косово", "Косово", "KOS", "косовский"),
    UID_GIBRALTAR:  ("Гибралтар", "Гибралтар", "GIB", "гибралтарский"),
}

CYRILLIC_RE = re.compile(r"[\u0400-\u04FF]")


def clamp(v, lo, hi):
    return lo if v < lo else (hi if v > hi else v)


def w_fm06_str(out, s, fl=0):
    if not s:
        out.extend(struct.pack("<i", 0))
    else:
        b = s.encode("utf-16-le")
        out.extend(struct.pack("<i", len(s)))
        out.extend(b)
        out.extend(struct.pack("<h", 0 if fl is None else fl))


def w_fm06_str_tup(out, tup):
    w_fm06_str(out, tup[0], tup[1])


def pct(arr, p):
    if not arr:
        return 0
    s = sorted(arr)
    return s[min(len(s) - 1, int(len(s) * p))]


def skip_weather(r, srv):
    r.raw(40)
    return r.i32(), r.i32()


def skip_player_type(r, srv):
    r.raw(24)
    return r.i32(), r.i32()


def rewrite_nation_record(raw_bytes, is_server, long_name, short_name,
                          capital_city_rid, stadium_rid, teams_override,
                          fifa_member, nation_rep, new_rid, new_uid,
                          continent_rid_override=None, lang_rid_override=None,
                          clear_uefa_coeffs=False):
    """Clone and re-serialize a stock FM 2006 NATION record cleanly for dormant MNE/KOS/GIB."""
    r = ing.Reader(raw_bytes)
    tag = r.u8()
    out = bytearray([tag])
    if is_server:
        sv65 = bytearray(r.raw(65))
        if clear_uefa_coeffs:
            # Clear cloned FIFA ranking points & historical tournament counters (matches stock Monaco/USSR)
            for k in range(26):
                sv65[k] = 0
        else:
            struct.pack_into("<HH", sv65, 0, 0, 0)
        if stadium_rid is not None and stadium_rid >= 0:
            struct.pack_into("<i", sv65, 26, stadium_rid)
        out.extend(sv65)
        for idx_a, (sz, fn, fmt) in enumerate([(2, r.i8, "<b"), (4, r.i8, "<b"), (4, r.i8, "<b"), (4, r.i16, "<h")]):
            n = fn()
            raw_a = r.raw(n * sz) if n > 0 else b""
            if clear_uefa_coeffs and idx_a == 2:
                # Zero out cloned SCG 6-float UEFA 5-year coefficient array while keeping len == 6
                # (prevents BOTH bogus 20.165 coeff AND eur_upd_coeff 0x00B63B66 OOB on idx 0..4!)
                out.extend(struct.pack(fmt, 6))
                out.extend(b"\x00" * (6 * sz))
            else:
                out.extend(struct.pack(fmt, n))
                if raw_a:
                    out.extend(raw_a)
        p_yr12 = r.p
        for _ in range(12):
            r.i16()
            nc = r.i8()
            if nc > 0:
                r.raw(nc * 4)
        out.extend(raw_bytes[p_yr12:r.p])
        # Clear kits/records/history for new nation
        n13c = r.i16()
        for _ in range(max(0, n13c)):
            ing._skip_kit(r, r.u8())
        out.extend(struct.pack("<h", 0))
        n17c = r.i16()
        if n17c > 0:
            r.raw(n17c * 4)
        out.extend(struct.pack("<h", 0))
        for _ in range(2):
            nb = r.i16()
            for _ in range(max(0, nb)):
                r.string(); r.string(); r.string(); r.raw(8)
            out.extend(struct.pack("<h", 0))
        n2b0 = r.i16()
        if n2b0 > 0:
            r.raw(n2b0 * 12)
        out.extend(struct.pack("<h", 0))

    sh22 = bytearray(r.raw(22))
    # sh22: +0..+1 rep (i16), +7 fifa_member (u8), +10 continent_rid (i32), +14 region_rid (i32), +18 capital_city_rid (i32)
    struct.pack_into("<h", sh22, 0, clamp(nation_rep, 100, 10000))
    sh22[7] = 1 if fifa_member else 0
    if continent_rid_override is not None:
        struct.pack_into("<i", sh22, 10, continent_rid_override)
    if capital_city_rid is not None and capital_city_rid >= 0:
        struct.pack_into("<i", sh22, 18, capital_city_rid)
    out.extend(sh22)

    nd4 = r.i8()
    ad4 = r.raw(max(0, nd4) * 5)
    if lang_rid_override is not None:
        # Authentic primary language (e.g. English for GIB, Albanian for KOS, Serbian for MNE)
        out.extend(struct.pack("<b", 1))
        out.extend(struct.pack("<iB", lang_rid_override, 100))
    else:
        out.extend(struct.pack("<b", nd4))
        out.extend(ad4)

    # TEAM_CONTAINER
    out.extend(r.raw(3))
    tc_s1 = r.string()
    tc_s2 = r.string()
    w_fm06_str(out, long_name, tc_s1[1])
    w_fm06_str(out, short_name, tc_s2[1])
    n_col = r.i8()
    cols_raw = r.raw(max(0, n_col) * 7)
    out.extend(struct.pack("<b", n_col))
    if n_col > 0:
        out.extend(cols_raw)

    if is_server:
        n64 = r.i8()
        if n64 > 0:
            r.raw(n64 * 4)
        out.extend(struct.pack("<b", len(teams_override)))
        for tid in teams_override:
            out.extend(struct.pack("<i", tid))
        p_tct = r.p
        n70 = r.i8()
        if n70 > 0:
            r.raw(n70 * 8)
        n8c = r.i16()
        if n8c > 0:
            r.raw(n8c * 12)
        r.raw(17)
        n7c = r.i8()
        if n7c > 0:
            r.raw(n7c * 11)
        out.extend(raw_bytes[p_tct:r.p])

    r.i32(); r.i32()
    out.extend(struct.pack("<ii", new_rid, new_uid))
    assert r.p == len(raw_bytes), f"rewrite_nation_record EOF {r.p} != {len(raw_bytes)}"
    return bytes(out)


def rewrite_nat_team_record(raw_bytes, rep, stadium_rid, owner_rid, new_rid, new_uid):
    """Clone SCG's TEAM_NAT (tag==11) cleanly with empty squad/staff and valid stadium/owner."""
    r = ing.Reader(raw_bytes)
    tag = r.u8()
    assert tag == 11
    out = bytearray([tag])
    out.extend(r.raw(13))
    n158 = r.i8()
    if n158 > 0:
        r.raw(n158 * 9)
    out.extend(struct.pack("<b", 0))  # Clear NT staff slots

    tb61 = bytearray(r.raw(61))
    # Verified TEAM_BODY layout: +2 rep(i16), +6 div(-1), +10 ldiv(-1), +18 stad_r, +22 mgr_r(-1)
    struct.pack_into("<h", tb61, 2, clamp(rep, 100, 10000))
    struct.pack_into("<i", tb61, 6, -1)
    struct.pack_into("<i", tb61, 10, -1)
    if stadium_rid is not None and stadium_rid >= 0:
        struct.pack_into("<i", tb61, 18, stadium_rid)
    struct.pack_into("<i", tb61, 22, -1)
    out.extend(tb61)

    # Clear all 5 variable arrays (squad, coaches, etc.)
    for fn, sz, fmt in [(r.i8, 4, "<b"), (r.i16, 4, "<h"), (r.i8, 4, "<b"), (r.i8, 4, "<b"), (r.i16, 12, "<h")]:
        n = fn()
        if n > 0:
            r.raw(n * sz)
        out.extend(struct.pack(fmt, 0))

    p_a8 = r.p
    ing._skip_a8d800(r)
    ing._skip_a8d800(r)
    out.extend(raw_bytes[p_a8:r.p])

    tail7 = bytearray(r.raw(7))
    struct.pack_into("<i", tail7, 3, owner_rid)
    out.extend(tail7)

    s1 = r.string(); u1 = r.u8(); s2 = r.string(); u2 = r.u8()
    w_fm06_str_tup(out, s1); out.append(u1)
    w_fm06_str_tup(out, s2); out.append(u2)
    r.i32(); r.i32()
    out.extend(struct.pack("<ii", new_rid, new_uid))
    assert r.p == len(raw_bytes), f"rewrite_nat_team_record EOF {r.p} != {len(raw_bytes)}"
    return bytes(out)


def parse_and_patch_lang_db(src_lang_path, dst_lang_path, add_nations):
    """Append Montenegro, Kosovo, Gibraltar entries cleanly into EVERY language block of lang_db.dat."""
    buf = open(src_lang_path, "rb").read()
    hdr9 = buf[:9]
    r = ing.Reader(buf, 9)
    n_langs = r.u8()
    entries = []
    for _ in range(n_langs):
        lid = r.i32()
        off = r.i32()
        entries.append((lid, off))

    # Determine whether offsets are relative to 9-byte header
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
        wb = lambda v: out.append(v)
        wi(len(blk["city"]))
        for uid, s1, u1, s2, u2 in blk["city"]:
            wi(uid); w_fm06_str_tup(out, s1); wb(u1); w_fm06_str_tup(out, s2); wb(u2)
        wi(len(blk["club"]))
        for uid, s1, u1, s2, u2, s3, u3, s4, u4, s5 in blk["club"]:
            wi(uid); w_fm06_str_tup(out, s1); wb(u1); w_fm06_str_tup(out, s2); wb(u2)
            w_fm06_str_tup(out, s3); wb(u3); w_fm06_str_tup(out, s4); wb(u4); w_fm06_str_tup(out, s5)
        wi(len(blk["continent"]))
        for uid, s1, u1, s2, s3, s4, u2, s5, u3, extra in blk["continent"]:
            wi(uid); w_fm06_str_tup(out, s1); wb(u1); w_fm06_str_tup(out, s2); w_fm06_str_tup(out, s3)
            w_fm06_str_tup(out, s4); wb(u2); w_fm06_str_tup(out, s5); wb(u3); wb(len(extra))
            for es in extra:
                w_fm06_str_tup(out, es)
        wi(len(blk["injury"]))
        for uid, s1, u1, s2, u2 in blk["injury"]:
            wi(uid); w_fm06_str_tup(out, s1); wb(u1); w_fm06_str_tup(out, s2); wb(u2)
        wi(len(blk["nation"]))
        for uid, s1, u1, s2, u2, s3, s4, extra in blk["nation"]:
            wi(uid); w_fm06_str_tup(out, s1); wb(u1); w_fm06_str_tup(out, s2); wb(u2)
            w_fm06_str_tup(out, s3); w_fm06_str_tup(out, s4); wb(len(extra))
            for es in extra:
                w_fm06_str_tup(out, es)
        wi(len(blk["award"]))
        for uid, s1, u1, s2, u2 in blk["award"]:
            wi(uid); w_fm06_str_tup(out, s1); wb(u1); w_fm06_str_tup(out, s2); wb(u2)
        wi(len(blk["stadium"]))
        for uid, s1, u1 in blk["stadium"]:
            wi(uid); w_fm06_str_tup(out, s1); wb(u1)
        wi(len(blk["stage_name"]))
        for uid, s1, u1, s2, u2, s3, u3 in blk["stage_name"]:
            wi(uid); w_fm06_str_tup(out, s1); wb(u1); w_fm06_str_tup(out, s2); wb(u2); w_fm06_str_tup(out, s3); wb(u3)
        wi(len(blk["comp"]))
        for uid, s1, u1, s2, u2, s3 in blk["comp"]:
            wi(uid); w_fm06_str_tup(out, s1); wb(u1); w_fm06_str_tup(out, s2); wb(u2); w_fm06_str_tup(out, s3)
        wi(len(blk["region"]))
        for uid, s1, extra in blk["region"]:
            wi(uid); w_fm06_str_tup(out, s1); wb(len(extra))
            for es in extra:
                w_fm06_str_tup(out, es)
        wi(len(blk["player_type"]))
        for uid, u1, extra in blk["player_type"]:
            wi(uid); wb(u1); wb(len(extra))
            for es in extra:
                w_fm06_str_tup(out, es)
        wi(len(blk["media_source"]))
        for uid, s1, u1, s2, u2 in blk["media_source"]:
            wi(uid); w_fm06_str_tup(out, s1); wb(u1); w_fm06_str_tup(out, s2); wb(u2)
        return bytes(out)

    # Parse ALL language blocks first so English (lang_id == 8) becomes the clean Latin source
    # for clubs & competitions across all 20 language blocks, while preserving Russian UI/nations!
    parsed_blocks = [(lid, _parse_block(rel_base + off)) for lid, off in entries]

    def _count_cyr_rows(rows, idx_tuple):
        return sum(1 for row in rows if any(CYRILLIC_RE.search(row[i][0]) for i in idx_tuple))

    before_cyr_clubs = sum(_count_cyr_rows(blk["club"], (1, 3, 5, 7, 9)) for _, blk in parsed_blocks)
    before_cyr_comps = sum(_count_cyr_rows(blk["comp"], (1, 3, 5)) for _, blk in parsed_blocks)

    en_blk = next((blk for lid, blk in parsed_blocks if lid == 8), parsed_blocks[0][1])

    # Apply Authentic 2005/06 Real Name Fix to English clubs & competitions
    clean_clubs = []
    for row in en_blk["club"]:
        r_copy = list(row)
        uid = r_copy[0]
        if uid in REAL_2005_06_CLUB_NAMES:
            ln, sn = REAL_2005_06_CLUB_NAMES[uid]
            r_copy[1] = (ln, r_copy[1][1])
            r_copy[3] = (sn, r_copy[3][1])
        clean_clubs.append(r_copy)

    clean_comps = []
    for row in en_blk["comp"]:
        r_copy = list(row)
        uid = r_copy[0]
        if uid in REAL_2005_06_COMP_NAMES:
            ln, sn, c3 = REAL_2005_06_COMP_NAMES[uid]
            r_copy[1] = (ln, r_copy[1][1])
            r_copy[3] = (sn, r_copy[3][1])
            r_copy[5] = (c3, r_copy[5][1])
        clean_comps.append(r_copy)

    after_cyr_clubs = 0
    after_cyr_comps = 0
    ru_nations_cyr = 0
    new_blocks = []
    for lid, blk in parsed_blocks:
        # Normalize ALL club & competition names to clean English/Latin across all 20 language blocks
        blk["club"] = clean_clubs
        blk["comp"] = clean_comps

        # Preserve localized nation names (including Russian lang_id=21), update 802 & add MNE/KOS/GIB
        if lid == 21:
            for nrow in blk["nation"]:
                if nrow[0] == UID_SCG:
                    rl, rs_n, rc3, radj = RU_NATION_NAMES_2005[UID_SCG]
                    nrow[1] = (rl, nrow[1][1])
                    nrow[3] = (rs_n, nrow[3][1])
                    nrow[5] = (rc3, nrow[5][1])
                    nrow[6] = (radj, nrow[6][1])
        existing_uids = {row[0] for row in blk["nation"]}
        for nuid, lname, sname, code3, nat_adj in add_nations:
            if nuid not in existing_uids:
                if lid == 21 and nuid in RU_NATION_NAMES_2005:
                    rl, rs_n, rc3, radj = RU_NATION_NAMES_2005[nuid]
                    blk["nation"].append([nuid, (rl, 0), 0, (rs_n, 0), 0, (rc3, 0), (radj, 0), []])
                else:
                    blk["nation"].append([nuid, (lname, 0), 0, (sname, 0), 0, (code3, 0), (nat_adj, 0), []])

        after_cyr_clubs += _count_cyr_rows(blk["club"], (1, 3, 5, 7, 9))
        after_cyr_comps += _count_cyr_rows(blk["comp"], (1, 3, 5))
        if lid == 21:
            ru_nations_cyr = sum(1 for row in blk["nation"]
                                 if CYRILLIC_RE.search(row[1][0]) or CYRILLIC_RE.search(row[3][0]))
        new_blocks.append((lid, _write_block(blk)))

    # Rebuild lang_db.dat header + offsets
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

    assert after_cyr_clubs == 0 and after_cyr_comps == 0, (
        f"Cyrillic leak in lang_db.dat: clubs={after_cyr_clubs}, comps={after_cyr_comps}"
    )
    return {
        "before_cyr_clubs": before_cyr_clubs,
        "before_cyr_comps": before_cyr_comps,
        "after_cyr_clubs": after_cyr_clubs,
        "after_cyr_comps": after_cyr_comps,
        "ru_nations_cyr": ru_nations_cyr,
        "club_map_en": {row[0]: row[1][0] for row in clean_clubs},
        "comp_map_en": {row[0]: row[1][0] for row in clean_comps},
    }


def balance_player_ca_pa(uid, dob_y, ca, pa, wrep, master_info):
    """
    Calibrate 2005/06 player CA/PA using sustained multi-era peaks and controlled upper-tail
    compression (fixing classic FM06 inflation while keeping icons elite & 0 CA>PA).
    """
    if uid in ELITE_PLAYER_ANCHORS:
        anc_ca, anc_pa = ELITE_PLAYER_ANCHORS[uid]
        new_ca = anc_ca if ca > 0 else ca
        new_pa = anc_pa
        if new_pa > 0 and new_ca > new_pa:
            new_ca = new_pa
        return new_ca, new_pa

    new_ca = ca
    new_pa = pa
    sust_ca = master_info[0] if master_info else 0
    era_cnt = master_info[2] if master_info else 1
    peak_pa = master_info[3] if (master_info and len(master_info) > 3) else 0

    # 1. Smooth upper-tail CA compression above 125 (eliminates bloated 150..182 non-icon spikes)
    if ca > 125:
        comp = 125 + int(round((ca - 125) * 0.86))
        # Honor sustained multi-era peak for young 2005/06 players (dob >= 1985) who proved elite
        if dob_y >= 1985 and era_cnt >= 2 and sust_ca > comp:
            comp = int(round(0.65 * comp + 0.35 * min(sust_ca, 182)))
        new_ca = clamp(comp, 1, 184)

    # 2. PA calibration: compress inflated fixed PA > 140 & trim inflated negative bands
    if pa > 140:
        comp_pa = 140 + int(round((pa - 140) * 0.82))
        # Young players proven as world-class in later eras keep authentic high ceiling
        if dob_y >= 1985 and era_cnt >= 2 and (sust_ca >= 155 or peak_pa >= 175):
            comp_pa = max(comp_pa, clamp(max(sust_ca + 6, int(round(peak_pa * 0.95))), 160, 188))
        new_pa = clamp(comp_pa, 1, 190)
    elif pa == -9:
        # Downgrade low-rep / low-CA inflated -9s to -8 unless proven multi-era star
        if ca < 105 and wrep < 80 and sust_ca < 150 and peak_pa < 170:
            new_pa = -8
        elif dob_y >= 1985 and era_cnt >= 3 and peak_pa >= 178:
            new_pa = clamp(max(sust_ca + 8, int(round(peak_pa * 0.95))), 170, 188)
    elif pa in (-8, -7):
        # Upgrade proven multi-era world-class stars (e.g. young 1985-89 icons like Lewandowski, Bale, Busquets)
        if dob_y >= 1985 and era_cnt >= 3 and (sust_ca >= 155 or peak_pa >= 171):
            new_pa = clamp(max(sust_ca + 10, int(round(peak_pa * 0.95))), 168, 186)

    if new_pa > 0 and new_ca > new_pa:
        new_pa = new_ca
    return new_ca, new_pa


def balance_staff_ca_pa(uid, ca, pa, wrep, job_role):
    """
    Calibrate 2005/06 staff CA/PA (coaches, managers, scouts, physios, directors).
    Fixes absurd 190-200 physio/scout/director inflation while keeping legendary managers elite.
    """
    if uid in ELITE_MANAGER_ANCHORS:
        return ELITE_MANAGER_ANCHORS[uid]
    new_ca = ca
    new_pa = pa
    is_manager = (job_role in (1, 15))  # Manager / Player-Manager
    if ca > 120:
        factor = 0.82 if is_manager else 0.76
        cap_ca = 182 if (is_manager and wrep >= 165) else (175 if is_manager else 168)
        new_ca = clamp(120 + int(round((ca - 120) * factor)), 1, cap_ca)
    if pa > 130:
        factor_p = 0.82 if is_manager else 0.76
        cap_pa = 190 if (is_manager and wrep >= 165) else (182 if is_manager else 175)
        new_pa = clamp(130 + int(round((pa - 130) * factor_p)), 1, cap_pa)
    if new_pa > 0 and new_ca > new_pa:
        new_pa = new_ca
    return new_ca, new_pa


def normalize_playing_data_80b(b80, delta_ca):
    """
    Gentle proportional attribute normalization when CA was compressed downward.
    Never modifies positions (0..24) or feet (49..50); preserves relative tactical profile.
    """
    if delta_ca >= -3:
        return b80
    out = bytearray(b80)
    # Trim over-spiked 17..20 attributes by 1 (or 2 for heavy compression <= -10)
    trim_hi = 2 if delta_ca <= -10 else 1
    for off in range(25, 79):
        if off in (49, 50):  # Left/Right foot untouched
            continue
        v = out[off]
        if v >= 18:
            out[off] = max(14, v - trim_hi)
        elif v >= 16 and delta_ca <= -7:
            out[off] = v - 1
    return bytes(out)


def normalize_non_playing_data_40b(b40, delta_ca):
    """Gentle proportional staff attribute normalization when staff CA was heavily compressed."""
    if delta_ca >= -6:
        return b40
    out = bytearray(b40)
    trim = 2 if delta_ca <= -15 else 1
    for off in range(40):
        v = out[off]
        if v >= 18:
            out[off] = max(14, v - trim)
        elif v >= 16 and delta_ca <= -12:
            out[off] = v - 1
    return bytes(out)


def export_historical_regens(conn, out_dir, valid_club_uids_06, valid_nat_uids_06, nat_top_club_06):
    """
    Export balanced historical youth regens from historical_master.sqlite (real players
    absent from 2005/06 DB, dob 1988..2010) to regens_2005_06.json & regens_2005_06.bin.
    """
    cur = conn.cursor()
    rows = cur.execute("""
        SELECT uid, first_name, second_name, common_name, full_name,
               dob_year, dob_doy, nation_uid, debut_club_uid, debut_club_name,
               pos_primary, height_cm, weight_kg, peak_ca, sustained_peak_ca, peak_pa
        FROM persons
        WHERE first_seen_year > 2005
          AND dob_year BETWEEN 1987 AND 2010
          AND (sustained_peak_ca >= 122 OR peak_pa >= 148)
          AND (first_name != '' OR second_name != '' OR common_name != '')
        ORDER BY sustained_peak_ca DESC, peak_pa DESC, uid ASC
    """).fetchall()

    pos_to_idx = {nm: i for i, nm in enumerate(ing.POS15_NAMES)}
    # Cap per debut year to keep balanced seasonal youth intake across 2006..2026 (~3,000 total)
    per_year_cap = 175
    year_counts = collections.Counter()
    seen_names = set()
    regens = []

    for r in rows:
        (uid, fn, sn, cn, full_nm, dob_y, dob_d, nat_u, club_u, club_nm,
         pos_p, h_cm, w_kg, peak_ca, sust_ca, peak_pa) = r

        if full_nm.startswith("Person_") or (not fn and not sn and not cn):
            continue
        if nat_u not in valid_nat_uids_06:
            continue
        debut_yr = clamp(dob_y + 16, 2006, 2026)
        if year_counts[debut_yr] >= per_year_cap:
            continue

        # Normalize deduplication key
        dkey = (full_nm.lower().strip(), dob_y, nat_u)
        if dkey in seen_names:
            continue
        seen_names.add(dkey)

        # Target PA derived from 4-era sustained peak_ca + verified prime peak_pa (captures FM 2009
        # peak potential for 1987-1992 stars like Kroos/Hazard/Muller/Hummels/Di Maria/De Gea/Suarez!)
        pa_weight = 0.96 if (dob_y <= 1992 or dob_y >= 2004) else 0.89
        base_pa = max(sust_ca, int(round(pa_weight * peak_pa))) if sust_ca > 0 else int(round(pa_weight * peak_pa))
        # FM06-balanced scale (keep genuine generational greats 185..196, stars 165..184, good pros 135..164)
        if base_pa > 140:
            target_pa = clamp(140 + int(round((base_pa - 140) * 0.96)), 135, 196)
        else:
            target_pa = clamp(base_pa, 130, 150)

        # Realistic 16yo starting CA strictly <= target_pa
        start_ca = clamp(int(round(0.47 * target_pa)), 58, min(116, target_pa))

        # Debut club: curated real youth academy first -> master debut club if in 2005/06 -> nation's top academy
        eff_club = CURATED_DEBUT_CLUB_UIDS.get(uid, -1)
        if eff_club not in valid_club_uids_06:
            eff_club = club_u if club_u in valid_club_uids_06 else nat_top_club_06.get(nat_u, -1)

        p_idx = pos_to_idx.get(pos_p, 7)  # default MC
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

    # Sort deterministically by debut_year ASC, target_pa DESC, uid ASC
    regens.sort(key=lambda x: (x["debut_year"], -x["target_pa"], x["uid"]))

    json_path = os.path.join(out_dir, "regens_2005_06.json")
    with open(json_path, "w", encoding="utf-8") as f:
        json.dump({"schema": 1, "era": "2005_06", "count": len(regens), "regens": regens},
                  f, ensure_ascii=False, indent=2)

    # Compact binary table for instant zero-allocation C++ load in era_timeline_rules.h:
    # Header (16B): magic 'HREG', u32 version=1, u32 count, u32 rec_size=128
    # Record (128B):
    #   i32 uid, i32 nation_uid, i32 debut_club_uid,
    #   u16 debut_year, u16 dob_year, u16 dob_doy, u8 pos_idx, u8 start_ca, u8 target_pa, u8 height_cm, u8 weight_kg, u8 pad,
    #   char first_name[32], char second_name[32], char common_name[40]  (UTF-8 null-terminated)
    #   12 + 12 + 32 + 32 + 40 = 128 bytes!
    bin_path = os.path.join(out_dir, "regens_2005_06.bin")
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
    ap = argparse.ArgumentParser(description="Clean-room CC0 Classic 2005/06 Isolated Profile Builder")
    ap.add_argument("--src-db", required=True, help="Read-only stock FM 2006 (6.0.2) DB directory")
    ap.add_argument("--sqlite", required=True, help="Read-only historical_master.sqlite path")
    ap.add_argument("--out-dir", required=True, help="Target isolated profile directory (data/db_profiles/2005_06)")
    ap.add_argument("--gfx-overlay-dir", default="", help="Optional empty delta overlay dir (data/graphics_eras/2005_06)")
    args = ap.parse_args()

    t0 = time.time()
    args.src_db = fmsp.resolve_fm_source_db(edition_year=2006, explicit_path=args.src_db)
    args.out_dir = os.path.abspath(os.path.expanduser(os.path.expandvars(args.out_dir)))
    fmsp.assert_not_inside_readonly_source(args.out_dir, args.src_db)
    os.makedirs(args.out_dir, exist_ok=True)
    if args.gfx_overlay_dir:
        args.gfx_overlay_dir = os.path.abspath(os.path.expanduser(os.path.expandvars(args.gfx_overlay_dir)))
        fmsp.assert_not_inside_readonly_source(args.gfx_overlay_dir, args.src_db)
        os.makedirs(args.gfx_overlay_dir, exist_ok=True)

    # 1. Load stock server_db.dat & client_db.dat strictly READ-ONLY
    print("[1/6] Loading stock FM 2006 (6.0.2) server_db.dat & client_db.dat (READ-ONLY)...")
    srv_raw = open(os.path.join(args.src_db, "server_db.dat"), "rb").read()
    cli_raw = open(os.path.join(args.src_db, "client_db.dat"), "rb").read()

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
        srv_tbls[name] = ing._read_table_raw(rs, fn, True)
        cli_tbls[name] = ing._read_table_raw(rc, fn, False)
        assert len(srv_tbls[name]) == len(cli_tbls[name]), f"Table count mismatch {name}"

    srv_team = ing._read_table_raw(rs, ing._skip_team_base, True, poly=True)
    srv_tail = srv_raw[rs.p:]  # Exact untouched weather, player_type, comp/award/club histories (1990s-2005)!
    cli_tail = cli_raw[rc.p:]  # Exact untouched weather, player_type, footer!

    nat_u2r  = {uid: rid for rid, uid, _ in srv_tbls["nation"]}
    city_u2r = {uid: rid for rid, uid, _ in srv_tbls["city"]}
    stad_u2r = {uid: rid for rid, uid, _ in srv_tbls["stadium"]}
    club_u2r = {uid: rid for rid, uid, _ in srv_tbls["club"]}
    club_r2u = {rid: uid for rid, uid, _ in srv_tbls["club"]}
    nat_r2u  = {rid: uid for rid, uid, _ in srv_tbls["nation"]}

    # 2. Keep SCG (802) unified in 2005/06; append dormant MNE (68002127), KOS (68002128), GIB (68002129)
    print("[2/6] Preserving unified SCG (802) + appending dormant MNE/KOS/GIB (fifa_member=0)...")
    scg_rid = nat_u2r[UID_SCG]
    scg_team_rid = next(rid for rid, uid, raw in srv_team if raw[0] == 11 and uid == UID_SCG)
    podgorica_rid    = city_u2r.get(1301356, 8573)
    pristina_rid     = city_u2r.get(5743010, 11506)
    pod_goricom_rid  = stad_u2r.get(1301371, 7053)
    fadil_vokrri_rid = stad_u2r.get(120782, 9501)

    # Dormant specs: (uid, long, short, code3, adj, cap_city_rid, stad_rid, rep, lang_rid)
    # Verified stock lang_rids: 22=Serbian, 0=Albanian, 7=English.
    # cont_rid=-1 & fifa_member=0 matches stock SI dormant nations (Monaco/Czechoslovakia/USSR):
    # zero grey filler squads, zero bogus WCQ/ECQ seeding, zero 20.165 UEFA coeff leak until activation!
    dormant_specs = [
        (UID_MONTENEGRO, "Montenegro", "Montenegro", "MNE", "Montenegrin", podgorica_rid, pod_goricom_rid, 4550, 22),
        (UID_KOSOVO,     "Kosovo",     "Kosovo",     "KOS", "Kosovan",     pristina_rid,  fadil_vokrri_rid, 3700, 0),
        (UID_GIBRALTAR,  "Gibraltar",  "Gibraltar",  "GIB", "Gibraltarian", podgorica_rid, pod_goricom_rid, 1500, 7),
    ]
    for nuid, lname, sname, code3, adj, cap_r, stad_r, nrep, lang_r in dormant_specs:
        assert nuid not in nat_u2r
        n_rid = len(srv_tbls["nation"])
        t_rid = len(srv_team)
        srv_team.append((t_rid, nuid, rewrite_nat_team_record(
            srv_team[scg_team_rid][2], rep=nrep, stadium_rid=stad_r,
            owner_rid=n_rid, new_rid=t_rid, new_uid=nuid
        )))
        srv_tbls["nation"].append((n_rid, nuid, rewrite_nation_record(
            srv_tbls["nation"][scg_rid][2], True, lname, sname,
            cap_r, stad_r, [t_rid], fifa_member=False, nation_rep=nrep,
            new_rid=n_rid, new_uid=nuid,
            continent_rid_override=-1, lang_rid_override=lang_r, clear_uefa_coeffs=True
        )))
        cli_tbls["nation"].append((n_rid, nuid, rewrite_nation_record(
            cli_tbls["nation"][scg_rid][2], False, lname, sname,
            cap_r, stad_r, [], fifa_member=False, nation_rep=nrep,
            new_rid=n_rid, new_uid=nuid,
            continent_rid_override=-1, lang_rid_override=lang_r, clear_uefa_coeffs=True
        )))
        nat_u2r[nuid] = n_rid
        nat_r2u[n_rid] = nuid

    # Write server_db.dat & client_db.dat
    srv_out = bytearray(srv_hdr)
    for name, _ in shared_spec:
        tbl = srv_tbls[name]
        srv_out.extend(struct.pack("<i", len(tbl)))
        for _, _, raw in tbl:
            srv_out.extend(raw)
    srv_out.extend(struct.pack("<i", len(srv_team)))
    for _, _, raw in srv_team:
        srv_out.extend(raw)
    srv_out.extend(srv_tail)
    with open(os.path.join(args.out_dir, "server_db.dat"), "wb") as f:
        f.write(srv_out)

    cli_out = bytearray(cli_hdr)
    for name, _ in shared_spec:
        tbl = cli_tbls[name]
        cli_out.extend(struct.pack("<i", len(tbl)))
        for _, _, raw in tbl:
            cli_out.extend(raw)
    cli_out.extend(cli_tail)
    with open(os.path.join(args.out_dir, "client_db.dat"), "wb") as f:
        f.write(cli_out)

    # 3. Patch lang_db.dat: normalize ALL club & comp names to clean English/Latin + 2005/06 Real Name Fix,
    #    preserving Russian UI & Russian nation names (updating 802 to SCG + adding MNE/KOS/GIB)
    print("[3/6] Writing lang_db.dat (English/Latin club & comp normalization + 2005/06 Real Name Fix + MNE/KOS/GIB)...")
    lang_stats = parse_and_patch_lang_db(
        os.path.join(args.src_db, "lang_db.dat"),
        os.path.join(args.out_dir, "lang_db.dat"),
        [(s[0], s[1], s[2], s[3], s[4]) for s in dormant_specs]
    )

    # 4. Balance 2005/06 people_db.dat (BOTH players & staff!) using historical_master.sqlite
    print("[4/6] Balancing 2005/06 players & staff CA/PA + controlled attribute normalization...")
    conn = sqlite3.connect(args.sqlite)
    master_peaks = {}
    for uid, sust_ca, sust_st, ec, pk_pa in conn.execute(
        "SELECT uid, sustained_peak_ca, sustained_peak_staff_ca, era_count, peak_pa FROM persons"
    ):
        master_peaks[uid] = (sust_ca, sust_st, ec, pk_pa)

    # Also build comprehensive SCG -> MNE heritage UID list:
    #   (1) Verified cross-era MNE players in SQLite (2005_06 SCG -> 2024_25 MNE)
    #   (2) All SCG people at Montenegrin clubs (SuperLeague + First/Second League Montenegro)
    #   (3) All SCG people born in Montenegrin cities (verified city nat_rid @ +11 == scg_rid)
    #   (4) Curated 2006-2010 Montenegro NT internationals present in stock 2005/06 DB
    scg_to_mne_uids = set()
    for (u,) in conn.execute("""
        SELECT s06.uid FROM person_snapshots s06
        JOIN person_snapshots s24 ON s06.uid = s24.uid
        WHERE s06.source_era='2005_06' AND s06.nation_uid=802
          AND s24.source_era='2024_25' AND s24.nation_uid=68002127
    """):
        scg_to_mne_uids.add(int(u))
    for (u,) in conn.execute(f"""
        SELECT uid FROM person_snapshots
        WHERE source_era='2005_06' AND nation_uid=802 AND club_uid IN ({",".join(map(str, sorted(MNE_CLUB_UIDS_2005)))})
    """):
        scg_to_mne_uids.add(int(u))

    # Resolve Montenegrin city_rids directly from stock server_db + lang_db (city nat_rid sits at byte +11)
    lng_buf_en = open(os.path.join(args.out_dir, "lang_db.dat"), "rb").read()
    rl_en = ing.Reader(lng_buf_en, 9)
    n_l_en = rl_en.u8()
    l_ents_en = dict((rl_en.i32(), rl_en.i32()) for _ in range(n_l_en))
    rb_en = ing.Reader(lng_buf_en, 9 + l_ents_en[8])
    c_cty = rb_en.i32()
    city_en_by_uid = {}
    for _ in range(c_cty):
        cu_id = rb_en.i32(); cs1 = rb_en.string()[0]; rb_en.u8(); rb_en.string(); rb_en.u8()
        city_en_by_uid[cu_id] = cs1
    mne_city_rids = set()
    for crid, cuid, craw in srv_tbls["city"]:
        if len(craw) >= 15 and struct.unpack_from("<i", craw, 11)[0] == scg_rid:
            if city_en_by_uid.get(cuid, "").lower().strip() in MNE_CITY_NAMES_2005:
                mne_city_rids.add(crid)
    scg_to_mne_uids.update(CURATED_MNE_2006_PLAYER_UIDS)

    ppl_raw = open(os.path.join(args.src_db, "people_db.dat"), "rb").read()
    rp = ing.Reader(ppl_raw, 9)
    p_hdr9 = ppl_raw[:9]
    c_p, c_pd, c_pld, c_npd = rp.i32(), rp.i32(), rp.i32(), rp.i32()

    # Track before/after distributions & delta maps for PLAYING_DATA / NON_PLAYING_DATA
    b_pl_ca, b_pl_pa, a_pl_ca, a_pl_pa = [], [], [], []
    b_st_ca, b_st_pa, a_st_ca, a_st_pa = [], [], [], []
    b_neg10 = a_neg10 = b_neg9 = a_neg9 = 0
    pld_delta = {}
    npd_delta = {}

    # First pass: collect -10 wonderkids to cap strictly <= 8 highest-rep/CA icons
    neg10_cands = []
    people_records = []
    for _ in range(c_p):
        rec_start = rp.p
        slot = rp.i32(); pt = rp.u8()
        pl_off = np_off = -1
        pl_b = np_b = None
        pb = None
        if pt == 1:
            np_off = rp.p - rec_start
            np_b = rp.raw(22)
            pb = ing._parse_person_base(rp); rp.i16(); rid = rp.i32(); uid = rp.i32()
        elif pt == 2:
            pl_off = rp.p - rec_start
            l0 = rp.p; ing._skip_player_part(rp); pl_b = ppl_raw[l0:rp.p]
            pb = ing._parse_person_base(rp); rp.i16(); rid = rp.i32(); uid = rp.i32()
        elif pt == 3:
            pl_off = rp.p - rec_start
            l0 = rp.p; ing._skip_player_part(rp); pl_b = ppl_raw[l0:rp.p]
            np_off = rp.p - rec_start
            np_b = rp.raw(22)
            pb = ing._parse_person_base(rp); rp.i16(); rid = rp.i32(); uid = rp.i32(); rp.raw(2)
        elif pt == 4:
            rp.raw(24); no = rp.i8()
            if no > 0:
                rp.raw(no * 23)
            pb = ing._parse_person_base(rp); rp.i16(); rid = rp.i32(); uid = rp.i32()
        elif pt == 5:
            rp.string(); rp.string(); rp.u8(); rp.i16(); rid = rp.i32(); uid = rp.i32()
        else:
            raise ValueError(f"Unknown ptype {pt}")
        raw_rec = bytearray(ppl_raw[rec_start:rp.p])
        if pb is not None and pb["nt_rid"] >= 0 and pb["nt_job"] == 0:
            # Guard against residual role-less JOB_NONE national team staff (clears stale nt_team ref)
            nt_rel = pb["nt_rid_pos"] - rec_start
            if 0 <= nt_rel <= len(raw_rec) - 4:
                struct.pack_into("<i", raw_rec, nt_rel, -1)
                pb["nt_rid"] = -1
        if pl_b is not None:
            hrep, crep, wrep, ca, pa, pld_r = struct.unpack_from("<hhhhhi", pl_b, 0)
            if pa == -10:
                b_neg10 += 1
                neg10_cands.append((-ca, -max(hrep, crep, wrep), uid))
            elif pa == -9:
                b_neg9 += 1
        people_records.append((uid, pt, pl_off, np_off, pb, raw_rec))

    neg10_cands.sort()
    keep_neg10 = {x[2] for x in neg10_cands[:8]}
    keep_neg10.add(7458500)  # Lionel Messi always retained

    # Apply balanced CA/PA to people_records & collect Montenegrin-born SCG UIDs
    icon_audit = {}
    scg_uids_in_05 = set()
    for uid, pt, pl_off, np_off, pb, raw_rec in people_records:
        if pb and pb["nat"] == scg_rid:
            scg_uids_in_05.add(uid)
            if pb["bcity"] in mne_city_rids:
                scg_to_mne_uids.add(uid)
        dob_y = pb["dob_y"] if pb else 1980
        job_role = pb["cl_job"] if pb else 0
        if pl_off >= 0:
            hrep, crep, wrep, ca, pa, pld_r = struct.unpack_from("<hhhhhi", raw_rec, pl_off)
            if ca > 0:
                b_pl_ca.append(ca)
            if pa > 0:
                b_pl_pa.append(pa)
            new_ca, new_pa = balance_player_ca_pa(uid, dob_y, ca, pa, wrep, master_peaks.get(uid))
            if new_pa == -10 and uid not in keep_neg10:
                new_pa = -9
            struct.pack_into("<hh", raw_rec, pl_off + 6, new_ca, new_pa)
            if new_ca > 0:
                a_pl_ca.append(new_ca)
            if new_pa > 0:
                a_pl_pa.append(new_pa)
            elif new_pa == -10:
                a_neg10 += 1
            elif new_pa == -9:
                a_neg9 += 1
            if pld_r >= 0 and new_ca < ca:
                pld_delta[pld_r] = new_ca - ca
            if uid in (3301294, 9888, 5108390, 7458500, 735216, 821112, 653054):
                icon_audit[uid] = (ca, pa, new_ca, new_pa)
        if np_off >= 0:
            nh, nc, nw, st_ca, st_pa = struct.unpack_from("<hhhhh", raw_rec, np_off)
            npd_r = struct.unpack_from("<i", raw_rec, np_off + 14)[0]
            if st_ca > 0:
                b_st_ca.append(st_ca)
            if st_pa > 0:
                b_st_pa.append(st_pa)
            new_st_ca, new_st_pa = balance_staff_ca_pa(uid, st_ca, st_pa, nw, job_role)
            struct.pack_into("<hh", raw_rec, np_off + 6, new_st_ca, new_st_pa)
            if new_st_ca > 0:
                a_st_ca.append(new_st_ca)
            if new_st_pa > 0:
                a_st_pa.append(new_st_pa)
            if npd_r >= 0 and new_st_ca < st_ca:
                npd_delta[npd_r] = new_st_ca - st_ca

    # Read & normalize Block 2 (PERSON_DATA untouched), Block 3 (PLAYING_DATA), Block 4 (NON_PLAYING_DATA)
    assert rp.i32() == c_pd
    pd_raw_block = rp.raw(c_pd * 17)

    assert rp.i32() == c_pld
    pld_out = bytearray()
    pld_out.extend(struct.pack("<i", c_pld))
    pld_norm_cnt = 0
    for _ in range(c_pld):
        fl = rp.u8(); b80 = rp.raw(80); rr = rp.i32(); uu = rp.i32()
        dca = pld_delta.get(rr, 0)
        if dca < -3:
            b80 = normalize_playing_data_80b(b80, dca)
            pld_norm_cnt += 1
        pld_out.append(fl); pld_out.extend(b80); pld_out.extend(struct.pack("<ii", rr, uu))

    assert rp.i32() == c_npd
    npd_out = bytearray()
    npd_out.extend(struct.pack("<i", c_npd))
    npd_norm_cnt = 0
    for _ in range(c_npd):
        fl = rp.u8(); b40 = rp.raw(40); rr = rp.i32(); uu = rp.i32()
        dca = npd_delta.get(rr, 0)
        if dca < -6:
            b40 = normalize_non_playing_data_40b(b40, dca)
            npd_norm_cnt += 1
        npd_out.append(fl); npd_out.extend(b40); npd_out.extend(struct.pack("<ii", rr, uu))

    ppl_tail = ppl_raw[rp.p:]
    with open(os.path.join(args.out_dir, "people_db.dat"), "wb") as f:
        f.write(p_hdr9)
        f.write(struct.pack("<4i", c_p, c_pd, c_pld, c_npd))
        for rec in people_records:
            f.write(rec[5])
        f.write(struct.pack("<i", c_pd))
        f.write(pd_raw_block)
        f.write(pld_out)
        f.write(npd_out)
        f.write(ppl_tail)

    # 5. Export SCG->MNE UIDs & Historical Youth Regens (JSON + BIN)
    print("[5/6] Exporting scg_to_mne_uids.bin & regens_2005_06.json/.bin...")
    # Keep only UIDs genuinely present in 2005_06 SCG DB (0 dangling/foreign UIDs!)
    sorted_mne_uids = sorted(u for u in scg_to_mne_uids if u in scg_uids_in_05)
    with open(os.path.join(args.out_dir, "scg_to_mne_uids.bin"), "wb") as f:
        f.write(struct.pack("<4sI", b"MNEU", len(sorted_mne_uids)))
        for u in sorted_mne_uids:
            f.write(struct.pack("<i", u))

    # Build nation -> highest-rep club in 2005/06 for debut club fallback
    club_r2nat_u = {rid: nat_r2u.get(struct.unpack_from("<i", raw, 1)[0], -1) for rid, _, raw in srv_tbls["club"]}
    nat_top_club = {}
    nat_top_rep  = {}
    for _, _, raw in srv_team:
        if raw[0] == 10:
            cl_r = ing._extract_team_owner_club(raw)
            if cl_r >= 0:
                rep = struct.unpack_from("<h", raw, 3)[0]
                nu = club_r2nat_u.get(cl_r, -1)
                cu = club_r2u.get(cl_r, -1)
                if nu > 0 and cu > 0 and rep > nat_top_rep.get(nu, -1):
                    nat_top_rep[nu] = rep
                    nat_top_club[nu] = cu

    regens, yr_counts = export_historical_regens(
        conn, args.out_dir, set(club_u2r.keys()), set(nat_u2r.keys()), nat_top_club
    )
    conn.close()

    # 6. Copy pl_hist_*, .edt, .ddt, lnc/all (disabling FAKE_NATIONAL_TEAM), write db_profile.ini
    print("[6/6] Copying pl_hist_*, .edt/.ddt, clean lnc/all, and writing db_profile.ini...")
    for fn in ("pl_hist_dt.dat", "pl_hist_id.dat", "pl_hist_index.dat",
               "Friendlies.edt", "patch.edt", "harchester.ddt", "harchester.edt"):
        sp = os.path.join(args.src_db, fn)
        if os.path.isfile(sp):
            shutil.copy2(sp, os.path.join(args.out_dir, fn))

    lnc_src_dir = os.path.join(args.src_db, "lnc", "all")
    lnc_dst_dir = os.path.join(args.out_dir, "lnc", "all")
    if os.path.isdir(lnc_src_dir):
        os.makedirs(lnc_dst_dir, exist_ok=True)
        for fn in os.listdir(lnc_src_dir):
            sp = os.path.join(lnc_src_dir, fn)
            dp = os.path.join(lnc_dst_dir, fn)
            if not os.path.isfile(sp):
                continue
            fl = fn.lower()
            if fl == "russian.lnc":
                # Neutralize all Cyrillic club/comp/award LNC overrides so Russian UI displays
                # clean English/Latin club & competition names (Russian UI & nations stay intact).
                header_only = (
                    "# Clean 2005/06 profile: Cyrillic club/competition overrides intentionally cleared.\n"
                    "# Russian UI strings and Russian nation names remain intact.\n"
                )
                open(dp, "wb").write(header_only.encode("utf-8"))
            elif fl in ("fake.lnc", "nleague.lnc"):
                # Comment out FAKE_NATIONAL_TEAM (Germany/Japan) and Oliver Kahn fake name lines
                raw_b = open(sp, "rb").read()
                enc = "utf-16" if raw_b.startswith((b"\xff\xfe", b"\xfe\xff")) else "latin-1"
                txt = raw_b.decode(enc, errors="replace")
                new_lines = []
                for ln in txt.splitlines(True):
                    if ("FAKE_NATIONAL_TEAM" in ln or "CHANGE_PLAYER_NAME" in ln) and not ln.lstrip().startswith("#"):
                        new_lines.append("# " + ln)
                    else:
                        new_lines.append(ln)
                open(dp, "wb").write("".join(new_lines).encode(enc))
            else:
                shutil.copy2(sp, dp)

    profile_ini = (
        "[Profile]\n"
        "id=2005_06\n"
        "display_name=2005/06\n"
        "start_year=2005\n"
        "modern_formats=0\n"
        "modern_subs_5in3=0\n"
        "var_enabled=0\n"
        "nations_league_enabled=0\n"
        "currency_mult=1.00\n"
        "graphics_overlay=2005_06\n"
    )
    with open(os.path.join(args.out_dir, "db_profile.ini"), "w", encoding="utf-8") as f:
        f.write(profile_ini)

    # Print verbatim audit report
    ca_gt_pa_pl = sum(1 for c, p in zip(a_pl_ca, a_pl_pa) if p > 0 and c > p)
    print("\n================ 2005/06 DB BUILD & BALANCE SUMMARY ================")
    print(f"Elapsed: {time.time() - t0:.1f}s | Output: {args.out_dir}")
    print(f"Tables : nations={len(srv_tbls['nation'])} (227 stock + 3 dormant MNE/KOS/GIB), "
          f"clubs={len(srv_tbls['club']):,}, comps={len(srv_tbls['comp']):,}, teams={len(srv_team):,}")
    print(f"People : total={c_p:,} (players={len(a_pl_ca):,} CA>0, staff={len(a_st_ca):,} CA>0) | "
          f"attrs normalized: players={pld_norm_cnt:,}, staff={npd_norm_cnt:,}")
    print("\nBEFORE vs AFTER BALANCE TABLE (2005/06):")
    print(f"  Players CA | BEFORE: mean={statistics.mean(b_pl_ca):.2f} med={statistics.median(b_pl_ca):.1f} "
          f"p95={pct(b_pl_ca,0.95)} p99={pct(b_pl_ca,0.99)} >180={sum(1 for x in b_pl_ca if x>180)}")
    print(f"             | AFTER : mean={statistics.mean(a_pl_ca):.2f} med={statistics.median(a_pl_ca):.1f} "
          f"p95={pct(a_pl_ca,0.95)} p99={pct(a_pl_ca,0.99)} >180={sum(1 for x in a_pl_ca if x>180)}")
    print(f"  Players PA | BEFORE: mean={statistics.mean(b_pl_pa):.2f} med={statistics.median(b_pl_pa):.1f} "
          f"p95={pct(b_pl_pa,0.95)} p99={pct(b_pl_pa,0.99)} >185={sum(1 for x in b_pl_pa if x>185)} "
          f"(-10={b_neg10}, -9={b_neg9})")
    print(f"             | AFTER : mean={statistics.mean(a_pl_pa):.2f} med={statistics.median(a_pl_pa):.1f} "
          f"p95={pct(a_pl_pa,0.95)} p99={pct(a_pl_pa,0.99)} >185={sum(1 for x in a_pl_pa if x>185)} "
          f"(-10={a_neg10}, -9={a_neg9})")
    print(f"  Staff   CA | BEFORE: mean={statistics.mean(b_st_ca):.2f} med={statistics.median(b_st_ca):.1f} "
          f"p95={pct(b_st_ca,0.95)} p99={pct(b_st_ca,0.99)} >180={sum(1 for x in b_st_ca if x>180)}")
    print(f"             | AFTER : mean={statistics.mean(a_st_ca):.2f} med={statistics.median(a_st_ca):.1f} "
          f"p95={pct(a_st_ca,0.95)} p99={pct(a_st_ca,0.99)} >180={sum(1 for x in a_st_ca if x>180)}")
    print(f"  Staff   PA | BEFORE: mean={statistics.mean(b_st_pa):.2f} med={statistics.median(b_st_pa):.1f} "
          f"p95={pct(b_st_pa,0.95)} p99={pct(b_st_pa,0.99)} >185={sum(1 for x in b_st_pa if x>185)}")
    print(f"             | AFTER : mean={statistics.mean(a_st_pa):.2f} med={statistics.median(a_st_pa):.1f} "
          f"p95={pct(a_st_pa,0.95)} p99={pct(a_st_pa,0.99)} >185={sum(1 for x in a_st_pa if x>185)}")
    print(f"  Icons audit: " + ", ".join(f"{u}:{v[0]}/{v[1]}->{v[2]}/{v[3]}" for u, v in sorted(icon_audit.items())))
    print(f"  SCG->MNE verified UIDs exported: {len(sorted_mne_uids)}")
    print(f"  Historical regens exported     : {len(regens):,} across {len(yr_counts)} debut years (2006..2026)")
    print(f"  lang_db.dat Cyrillic audit     : BEFORE clubs={lang_stats['before_cyr_clubs']:,}, comps={lang_stats['before_cyr_comps']:,} "
          f"-> AFTER clubs={lang_stats['after_cyr_clubs']}, comps={lang_stats['after_cyr_comps']} "
          f"(RU nations intact={lang_stats['ru_nations_cyr']})")
    sample_comps = [1301394, 1301396, 1301398, 1301385, 1301388, 11, 22, 32, 67, 16, 45, 5314301]
    sample_clubs = [1569, 680, 915, 1885, 1895, 1301108, 1518, 1099, 1736, 1708]
    print("  Verified 2005/06 English/Latin samples (comps):",
          ", ".join(f"{u}={lang_stats['comp_map_en'].get(u, '?')}" for u in sample_comps))
    print("  Verified 2005/06 English/Latin samples (clubs):",
          ", ".join(f"{u}={lang_stats['club_map_en'].get(u, '?')}" for u in sample_clubs))
    print("  Sample headline regens (exact positions):")
    for rg in regens[:12]:
        print(f"    {rg['full_name']:22s} | yr={rg['debut_year']} | pos={rg['pos_name']:3s} | "
              f"club={rg['debut_club_uid']:6d} | nat={rg['nation_uid']:4d} | CA/PA={rg['start_ca']}/{rg['target_pa']}")


if __name__ == "__main__":
    main()
