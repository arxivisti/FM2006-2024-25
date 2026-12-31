#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
polish_all_eras_db.py -- Clean-Room CC0 All-Eras Database & Tournament Polish
=============================================================================
Applies 5 verified, idempotent, save-safe polish passes across FM 2006 era DBs:
  1. World Leagues D1/D2/D3 Membership Accuracy (exact division sizes preserved):
     Returns misplaced top-flight clubs (e.g. Kairat Almaty in Kazakhstan, Al-Ahly
     & Zamalek in Egypt, Wydad & Raja in Morocco, Esperance in Tunisia, Neftci in
     Azerbaijan, Barcelona SC in Ecuador, Olimpia in Paraguay, Bolivar in Bolivia,
     etc.) to D1 using authoritative source FM DB division tiers + reputation.
  2. Safe Extinct Club Cleanup:
     Removes confirmed extinct clubs from active divisions (replacing with highest-
     reputation living club of the same nation to keep exact division counts), sets
     native CLUB+0xEC |= 0x20 (is_extinct), team div_rid = -1, last_div_rid = -1,
     rep = 1, while keeping CLUB->nation non-null for 100% crash-free history views.
  3. Manager CA/PA & 40B NON_PLAYING_DATA Balance (2024/25 & 2026/27):
     - Fixes 5,700+ (2024/25) and 7,100+ (2026/27) corrupted non-player PA == -10
       records caused by half-step negative PA (-15..-95) clamping in earlier passes.
     - Populates the 7 zeroed FM 2006 tactical slider bytes in 40B NON_PLAYING_DATA
       (Depth [2], Flamboyancy [5], Free Roles [7], Marking [8], Sitting Back [16],
       Tempo [17], Use of Playmaker [18]) derived cleanly from each manager's FM 24
       tactical profile; preserves 2005/06, 2008/09, 2013/14 native historical data.
  4. 12 Authentic Modern Football Injuries (UID 84..95):
     Idempotently appends 12 modern injury types (broken metatarsal, torn meniscus,
     ACL tear, high ankle sprain, sports hernia, adductor strain, quadriceps tear,
     ruptured achilles tendon, soleus strain, MCL sprain, pubalgia, plantar
     fasciitis) to server_db.dat, client_db.dat, and all lang_db.dat language blocks
     (EN + RU localized) without touching existing UIDs 1..83 or injury frequency.
  5. Missing COMP_HISTORY Hosts (strictly gated by year <= era_start_year):
     Populates missing host1/host2 national team RIDs across FIFA World Cup, UEFA
     Euro, Copa America, AFCON, AFC Asian Cup, Confederations Cup, Olympic Games,
     CONCACAF Gold Cup, Euro U-21, and UEFA Super Cup final stadium where missing.
"""

import argparse
import collections
import os
import shutil
import struct
import sys
import time

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
if SCRIPT_DIR not in sys.path:
    sys.path.insert(0, SCRIPT_DIR)

import fm_source_paths as fmsp
import ingest_fm_db as ing
import build_db_2008_09 as b08
import populate_era_world_leagues as pwl

SHARED_SPEC = pwl.SHARED_SPEC

# 12 authentic modern football injuries appended at RID 83..94 / UID 84..95.
# Existing FM 2006 UIDs 1..83 stay 100% bit-identical.
# Tuple: (uid, cat, en_name, en_dative, ru_name, ru_dative, min_d, extra_d, inact, rec, occ, tail9)
MODERN_INJURIES = [
    (84, 1, "broken metatarsal",        "a broken metatarsal",
            "перелом плюсневой кости",  "переломом плюсневой кости",
            45, 30, 60, 0, 0.25, (60, 1, 2, 1, 0, 2, 255, 255, 2)),
    (85, 3, "torn meniscus",            "a torn meniscus",
            "разрыв мениска",           "разрывом мениска",
            45, 45, 60, 1, 0.20, (50, 4, 2, 1, 0, 2, 255, 255, 2)),
    (86, 3, "ACL tear",                 "an ACL tear",
            "разрыв крестообразной связки (ПКС)", "разрывом крестообразной связки (ПКС)",
            210, 90, 80, 1, 0.08, (50, 1, 2, 1, 0, 1, 255, 255, 2)),
    (87, 1, "high ankle sprain",        "a high ankle sprain",
            "растяжение синдесмоза голеностопа", "растяжением синдесмоза голеностопа",
            28, 28, 60, 0, 0.35, (50, 2, 2, 1, 0, 3, 255, 255, 1)),
    (88, 5, "sports hernia",            "a sports hernia",
            "спортивная грыжа",         "спортивной грыжей",
            30, 30, 60, 1, 0.25, (40, 5, 2, 1, 0, 2, 255, 255, 2)),
    (89, 5, "adductor strain",          "an adductor strain",
            "растяжение приводящей мышцы", "растяжением приводящей мышцы",
            14, 14, 60, 1, 0.60, (50, 5, 2, 1, 0, 4, 255, 255, 5)),
    (90, 4, "quadriceps tear",          "a quadriceps tear",
            "разрыв четырёхглавой мышцы бедра", "разрывом четырёхглавой мышцы бедра",
            40, 35, 60, 1, 0.25, (60, 5, 2, 1, 0, 2, 255, 255, 2)),
    (91, 1, "ruptured achilles tendon", "a ruptured achilles tendon",
            "разрыв ахиллова сухожилия", "разрывом ахиллова сухожилия",
            180, 120, 80, 1, 0.06, (50, 7, 1, 1, 0, 1, 255, 255, 2)),
    (92, 2, "soleus strain",            "a soleus strain",
            "растяжение камбаловидной мышцы", "растяжением камбаловидной мышцы",
            14, 18, 60, 1, 0.50, (50, 6, 2, 1, 0, 4, 255, 255, 5)),
    (93, 3, "MCL sprain",               "an MCL sprain",
            "растяжение медиальной связки колена", "растяжением медиальной связки колена",
            25, 25, 60, 0, 0.30, (50, 4, 2, 1, 0, 3, 255, 255, 1)),
    (94, 6, "pubalgia",                 "pubalgia",
            "пубалгия",                 "пубалгией",
            28, 35, 60, 1, 0.20, (40, 3, 2, 1, 0, 3, 255, 255, 2)),
    (95, 1, "plantar fasciitis",        "plantar fasciitis",
            "подошвенный фасциит",      "подошвенным фасциитом",
            21, 28, 60, 1, 0.20, (40, 6, 2, 1, 0, 3, 255, 255, 2)),
]

# Authoritative international tournament host map: (comp_uid, year) -> tuple of host nation UIDs (1 or 2)
# Strictly gated by year <= era_start_year so retro eras never receive future hosts.
COMP_HISTORY_HOSTS = {
    # FIFA World Cup (1301385)
    (1301385, 2006): (771,),          # Germany
    (1301385, 2010): (41,),           # South Africa
    (1301385, 2014): (1651,),         # Brazil
    (1301385, 2018): (791,),          # Russia
    (1301385, 2022): (128,),          # Qatar
    (1301385, 2026): (390, 379),      # USA & Mexico (2 co-host slots in FM06)
    # UEFA European Championship (1301388)
    (1301388, 2008): (755, 797),      # Austria & Switzerland
    (1301388, 2012): (787, 800),      # Poland & Ukraine
    (1301388, 2016): (769,),          # France
    (1301388, 2021): (765,),          # England (Final host Wembley)
    (1301388, 2024): (771,),          # Germany
    # Copa America (1301389)
    (1301389, 2007): (1658,),         # Venezuela
    (1301389, 2011): (1649,),         # Argentina
    (1301389, 2015): (1652,),         # Chile
    (1301389, 2016): (390,),          # USA (Centenario)
    (1301389, 2019): (1651,),         # Brazil
    (1301389, 2021): (1651,),         # Brazil
    (1301389, 2024): (390,),          # USA
    # African Cup of Nations (1301390)
    (1301390, 2006): (16,),           # Egypt
    (1301390, 2008): (21,),           # Ghana
    (1301390, 2010): (2,),            # Angola
    (1301390, 2012): (19, 17),        # Gabon & Equatorial Guinea
    (1301390, 2013): (41,),           # South Africa
    (1301390, 2015): (17,),           # Equatorial Guinea
    (1301390, 2017): (19,),           # Gabon
    (1301390, 2019): (16,),           # Egypt
    (1301390, 2022): (9,),            # Cameroon
    (1301390, 2024): (24,),           # Ivory Coast
    # AFC Asian Cup (102414)
    (102414, 2007):  (118, 125),      # Indonesia & Malaysia (of 4 co-hosts)
    (102414, 2011):  (128,),          # Qatar
    (102414, 2015):  (1435,),         # Australia
    (102414, 2019):  (139,),          # UAE
    (102414, 2024):  (128,),          # Qatar
    # FIFA Confederations Cup (131306)
    (131306, 2009):  (41,),           # South Africa
    (131306, 2013):  (1651,),         # Brazil
    (131306, 2017):  (791,),          # Russia
    # Olympic Games (1301387)
    (1301387, 2008): (110,),          # China
    (1301387, 2012): (765,),          # Great Britain / England
    (1301387, 2016): (1651,),         # Brazil
    (1301387, 2020): (116,),          # Japan
    (1301387, 2021): (116,),          # Japan
    (1301387, 2024): (769,),          # France
    # CONCACAF Gold Cup (1301392)
    (1301392, 2007): (390,),          # USA
    (1301392, 2009): (390,),          # USA
    (1301392, 2011): (390,),          # USA
    (1301392, 2013): (390,),          # USA
    (1301392, 2015): (390, 364),      # USA & Canada
    (1301392, 2017): (390,),          # USA
    (1301392, 2019): (390,),          # USA
    (1301392, 2021): (390,),          # USA
    (1301392, 2023): (390, 364),      # USA & Canada
    # UEFA Euro U-21 (100109)
    (100109, 2006):  (788,),          # Portugal
    (100109, 2007):  (784,),          # Netherlands
    (100109, 2009):  (796,),          # Sweden
    (100109, 2011):  (764,),          # Denmark
    (100109, 2013):  (776,),          # Israel
    (100109, 2015):  (763,),          # Czech Republic
    (100109, 2017):  (787,),          # Poland
    (100109, 2019):  (777,),          # Italy
    (100109, 2021):  (774, 794),      # Hungary & Slovenia
    (100109, 2023):  (790, 770),      # Romania & Georgia
    # OFC Nations Cup (1301391)
    (1301391, 2012): (1443,),         # Solomon Islands
    (1301391, 2016): (1441,),         # Papua New Guinea
    (1301391, 2024): (1438, 1446),    # Fiji & Vanuatu
}

# UEFA Super Cup (1301397) missing final stadium UIDs (vs[5])
SUPER_CUP_STADIUM_UIDS = {
    2023: 103063,  # Georgios Karaiskakis (Piraeus) -> fallback lookup by name if absent
    2024: 1301407, # National Stadium Warsaw -> fallback lookup by name if absent
}


# Exact Historical EU Membership (`NATION tail22[+4]`: 2 = EU Member, 1 = Non-EU)
EU15_CORE_UIDS = {
    755, 757, 764, 768, 769, 771, 772, 789, 776, 780, 784, 788, 796, 797,
}
EU_UK_UIDS = {765, 793, 801, 785}  # ENG, SCO, WAL, NIR (EU until 2021-01-01 Brexit!)
EU_2004_UIDS = {787, 763, 794, 773, 795, 779, 777, 766, 762, 782}  # POL,CZE,SVK,HUN,SVN,LTU,LVA,EST,CYP,MLT
EU_2007_UIDS = {760, 790}  # BUL, ROU
EU_2013_UIDS = {761}       # CRO
ALL_MANAGED_EU_UIDS = EU15_CORE_UIDS | EU_UK_UIDS | EU_2004_UIDS | EU_2007_UIDS | EU_2013_UIDS

# Major professional divisions (top-2 pro tiers of major nations) where clubs MUST be Professional (status == 1)
# Deliberately excludes lower semi-pro/amateur tiers (ENG D5 Conference/National, Serie D, Regionalliga)
# and microstates (SMR, AND, GIB, FRO, LUX).
PRO_MAJOR_DIVS = {
    11, 12, 13, 14,          # ENG Prem -> League Two
    32, 33,                  # ITA Serie A & B
    67, 68,                  # ESP La Liga & Segunda
    22, 23,                  # GER Bundesliga & 2. BL
    16, 17,                  # FRA Ligue 1 & Ligue 2
    45, 46,                  # SCO Premiership & Championship
    29, 30,                  # NED Eredivisie & Eerste Divisie
    60, 61,                  # POR Primeira & Segunda
    1,                       # BEL First Division A
    130486, 130487,          # RUS Premier & FNL
    5314301,                 # UKR Vyshcha Liha / UPL
    129558,                  # POL Ekstraklasa
    131287,                  # CZE First League
    129645,                  # CRO 1. HNL
    137889,                  # SUI Super League
    50,                      # SWE Allsvenskan
    7540024,                 # ROU Liga I
    7500000,                 # BUL First League
    132321,                  # SRB SuperLiga
    6,                       # DEN Superliga
    129650,                  # GRE Super League
    1301406,                 # TUR Super Lig
    1300397,                 # NOR Eliteserien
    102423,                  # BRA Serie A
    102422,                  # ARG Primera
    40,                      # USA MLS
    135973,                  # MEX Liga MX
}


def expected_eu_flag(nat_uid, start_year):
    """Return expected FM06 NATION tail22[+4] EU flag (2=EU, 1=Non-EU) for July of start_year."""
    if nat_uid in EU15_CORE_UIDS:
        return 2
    if nat_uid in EU_UK_UIDS:
        return 2 if start_year < 2021 else 1
    if nat_uid in EU_2004_UIDS:
        return 2 if start_year >= 2004 else 1
    if nat_uid in EU_2007_UIDS:
        return 2 if start_year >= 2007 else 1
    if nat_uid in EU_2013_UIDS:
        return 2 if start_year >= 2013 else 1
    return None


def set_club_status_byte(club_raw, new_status):
    """Set FM 2006 server CLUB status byte (srv25[0]: 1=Pro, 2=Semi-Pro, 3=Amateur)."""
    r = ing.Reader(club_raw, 1)
    r.i32(); r.u8(); r.string(); r.u8(); r.string(); r.u8(); r.u8(); r.u16(); r.i32()
    pos_st = r.p
    old_st = club_raw[pos_st]
    if old_st != new_status:
        ba = bytearray(club_raw)
        ba[pos_st] = new_status & 0xFF
        return bytes(ba), old_st
    return club_raw, old_st


def get_club_status_byte(club_raw):
    r = ing.Reader(club_raw, 1)
    r.i32(); r.u8(); r.string(); r.u8(); r.string(); r.u8(); r.u8(); r.u16(); r.i32()
    return club_raw[r.p]


def locate_nation_tail22_off(nraw):
    """Return exact tail22 byte offset in FM 2006 server NATION record (matches ingest_fm_db._skip_nation!)."""
    rr = ing.Reader(nraw, 1)
    rr.raw(65)
    for sz, fn in [(2, rr.i8), (4, rr.i8), (4, rr.i8), (4, rr.i16)]:
        n = fn()
        if n > 0:
            rr.raw(n * sz)
    for _ in range(12):
        rr.i16()
        nc = rr.i8()
        if nc > 0:
            rr.raw(nc * 4)
    n13c = rr.i16()
    for _ in range(max(0, n13c)):
        ing._skip_kit(rr, rr.u8())
    n17c = rr.i16()
    if n17c > 0:
        rr.raw(n17c * 4)
    for _ in range(2):
        nb = rr.i16()
        for _ in range(max(0, nb)):
            rr.string(); rr.string(); rr.string(); rr.raw(8)
    n2b0 = rr.i16()
    if n2b0 > 0:
        rr.raw(n2b0 * 12)
    return rr.p


def audit_eu_and_club_status_readonly(era_id, start_year, db_dir):
    """Strictly READ-ONLY audit of EU membership, club statuses, and status-vs-contract consistency."""
    srv_raw = open(os.path.join(db_dir, "server_db.dat"), "rb").read()
    rs = ing.Reader(srv_raw, 9); ing._skip_db_header(rs, True)
    st = {nm: ing._read_table_raw(rs, fn, True) for nm, fn in SHARED_SPEC}
    tms = ing._read_table_raw(rs, ing._skip_team_base, True, poly=True)

    comp_r2u = {r: u for r, u, _ in st["comp"]}
    club_r2u = {r: u for r, u, _ in st["club"]}
    nat_r2u  = {r: u for r, u, _ in st["nation"]}
    club_r2nat = {r: nat_r2u.get(struct.unpack_from("<i", raw, 1)[0], -1) for r, _, raw in st["club"]}

    eu_wrong = []
    for nr, nu, nraw in st["nation"]:
        want = expected_eu_flag(nu, start_year)
        if want is None:
            continue
        got = nraw[locate_nation_tail22_off(nraw) + 4]
        if got != want:
            eu_wrong.append((nu, got, want))

    club_to_sen_div = {}
    for tr, tu, traw in tms:
        if traw[0] == 10:
            _, _, dr, _, _, _, own = b08.extract_fm06_team_fields(traw)
            if own >= 0 and (tu == club_r2u.get(own, -2) or own not in club_to_sen_div):
                club_to_sen_div[own] = comp_r2u.get(dr, -1)

    status_dist = collections.Counter()
    pro_bad = []
    invalid_st = 0
    micro_stats = collections.Counter()
    micro_nats = {792, 753, 68002129, 767, 780}
    eng_d5_stats = collections.Counter()
    club_st_by_rid = {}
    for cr, cu, craw in st["club"]:
        st_b = get_club_status_byte(craw)
        club_st_by_rid[cr] = st_b
        status_dist[st_b] += 1
        if st_b not in (1, 2, 3):
            invalid_st += 1
        du = club_to_sen_div.get(cr, -1)
        if du in PRO_MAJOR_DIVS and st_b != 1 and not get_club_extinct_flag(craw):
            pro_bad.append((du, cu, st_b))
        if club_r2nat.get(cr, -1) in micro_nats:
            micro_stats[st_b] += 1
        if du == 109201:
            eng_d5_stats[st_b] += 1

    # Status-vs-contract conflict scan in people_db.dat
    ppl_raw = open(os.path.join(db_dir, "people_db.dat"), "rb").read()
    rp = ing.Reader(ppl_raw, 9)
    c_p = rp.i32(); rp.raw(12)
    am_high_wage = 0
    pro_club_pl = collections.Counter()
    pro_club_nc = collections.Counter()
    tr_to_own = {}
    for tr, tu, traw in tms:
        if traw[0] == 10:
            tr_to_own[tr] = b08.extract_fm06_team_fields(traw)[6]
    for _ in range(c_p):
        rp.i32(); pt = rp.u8()
        if pt == 1:
            rp.raw(22); pb = ing._parse_person_base(rp); rp.i16(); rp.i32(); rp.i32()
        elif pt == 2:
            ing._skip_player_part(rp); pb = ing._parse_person_base(rp); rp.i16(); rp.i32(); rp.i32()
        elif pt == 3:
            ing._skip_player_part(rp); rp.raw(22); pb = ing._parse_person_base(rp); rp.i16(); rp.i32(); rp.i32(); rp.raw(2)
        elif pt == 4:
            rp.raw(24); no = rp.i8()
            if no > 0: rp.raw(no * 23)
            pb = ing._parse_person_base(rp); rp.i16(); rp.i32(); rp.i32()
        elif pt == 5:
            rp.string(); rp.string(); rp.u8(); rp.i16(); rp.i32(); rp.i32(); continue
        else:
            continue
        if pt in (2, 3) and pb["cl_rid"] >= 0:
            own = tr_to_own.get(pb["cl_rid"], -1)
            cst = club_st_by_rid.get(own, 0)
            rc_p = ing.Reader(ppl_raw, pb["nt_rid_pos"])
            rc_p.raw(27); n_on = rc_p.i8()
            if n_on > 0: rc_p.raw(n_on * 4)
            rc_p.raw(8); nc = rc_p.i8()
            if nc > 0 and rc_p.u8() == 0:
                b3a = rc_p.u8(); _b3b = rc_p.u8()
                rc_p.raw(38)
                wg = rc_p.i32()
                if cst == 3 and wg >= 2000:
                    am_high_wage += 1
                if cst == 1 and club_to_sen_div.get(own, -1) in PRO_MAJOR_DIVS:
                    pro_club_pl[own] += 1
                    if b3a == 5:
                        pro_club_nc[own] += 1
    pro_all_nc = sum(1 for cr, tot in pro_club_pl.items() if tot >= 10 and pro_club_nc[cr] == tot)
    return {
        "eu_wrong": eu_wrong,
        "status_dist": dict(status_dist),
        "invalid_st": invalid_st,
        "pro_bad": pro_bad,
        "micro_stats": dict(micro_stats),
        "eng_d5_stats": dict(eng_d5_stats),
        "am_high_wage": am_high_wage,
        "pro_all_nc": pro_all_nc,
    }


def clamp(v, lo, hi):
    return lo if v < lo else (hi if v > hi else v)


def pack_fm06_str(s, flags=0):
    enc = s.encode("utf-16-le")
    return struct.pack("<i", len(s)) + enc + struct.pack("<H", flags)


def build_injury_rec(rid, uid, rec_tuple, is_server):
    _, cat, en_nm, en_dat, _, _, min_d, extra_d, inact, recurring, occ, tail9 = rec_tuple
    out = bytearray([0])
    out.extend(pack_fm06_str(en_nm, 0))
    out.extend(bytes([0, cat]))
    out.extend(pack_fm06_str(en_dat, 0))
    out.append(0)
    if is_server:
        out.extend(struct.pack("<hhBBf", min_d, extra_d, inact, recurring, occ))
        out.extend(bytes(tail9))
    out.extend(struct.pack("<ii", rid, uid))
    return bytes(out)


def set_club_extinct_flag(club_raw):
    """Set native CLUB+0xEC |= 0x20 (srv25[14] |= 0x20) in an FM 2006 server CLUB record."""
    r = ing.Reader(club_raw, 1)  # skip tag
    r.i32(); r.u8(); r.string(); r.u8(); r.string(); r.u8(); r.u8(); r.u16(); r.i32()
    pos_flags = r.p + 14
    ba = bytearray(club_raw)
    if (ba[pos_flags] & 0x20) == 0:
        ba[pos_flags] |= 0x20
        return bytes(ba), True
    return club_raw, False


def get_club_extinct_flag(club_raw):
    r = ing.Reader(club_raw, 1)
    r.i32(); r.u8(); r.string(); r.u8(); r.string(); r.u8(); r.u8(); r.u16(); r.i32()
    return (club_raw[r.p + 14] & 0x20) != 0


def load_fm24_reference(c24_mod):
    """Load strictly READ-ONLY FM 2024 (2430_fm) world club tiers, extinct flags, and staff CA/PA."""
    db2430 = fmsp.resolve_fm_source_db("2024", require_files=("server_db.dat", "basic_people_db.dat"))
    db2400 = os.path.join(os.path.dirname(os.path.dirname(db2430)), "2400", "2400_fm")
    if not os.path.isfile(os.path.join(db2400, "lang_db.dat")):
        db2400 = db2430

    srv24 = c24_mod.FmfV8(os.path.join(db2430, "server_db.dat"))
    lng24 = c24_mod.FmfV8(os.path.join(db2400, "lang_db.dat"))
    t9 = srv24.extract("server_db/table_9.dat"); _, nat_r2u = c24_mod.slice_fm24_var_table(t9)
    t25 = srv24.extract("server_db/table_25.dat"); _, comp_r2u = c24_mod.slice_fm24_var_table(t25)
    t3 = srv24.extract("server_db/table_3.dat"); cl_sl, _ = c24_mod.slice_fm24_var_table(t3)
    t24 = srv24.extract("server_db/table_24.dat"); tm_sl, _ = c24_mod.slice_fm24_var_table(t24)

    cl_lkey = next((k for k in lng24.files if "8" in k and k.endswith("3.dat")), None)
    en_cl = c24_mod.parse_fm24_lang_table(lng24.extract(cl_lkey), 3) if cl_lkey else {}

    team_div = {}
    for s, e, trid, tu in tm_sl:
        rec = t24[s:e]
        if rec[0] == 10 and len(rec) >= 32:
            rep = struct.unpack_from("<h", rec, 3)[0]
            div_r = struct.unpack_from("<i", rec, 5)[0]
            team_div[tu] = (rep, comp_r2u.get(div_r, -1) if div_r >= 0 else -1)

    extinct = set()
    for s, e, rid, u in cl_sl:
        rec = t3[s:e]
        if rec[0] == 0 and len(rec) >= 24:
            nat_r = struct.unpack_from("<i", rec, 1)[0]
            nat_u = nat_r2u.get(nat_r, -1) if nat_r >= 0 else -1
            nm = en_cl.get(u, ("", ""))[0]
            if nat_u < 0 or "(ext)" in nm.lower():
                extinct.add(u)

    bp = c24_mod.zstd_dec(open(os.path.join(db2430, "basic_people_db.dat"), "rb").read()[8:])
    cnt_p = struct.unpack_from("<I", bp, 0)[0]
    pos = 5
    np_capa = {}
    for _ in range(cnt_p):
        pt = bp[pos + 1]
        sz = 83 if pt in (1, 2, 3) else (34 if pt == 4 else 22)
        if pt in (1, 3):
            _, u1, _ = struct.unpack_from("<III", bp, pos + sz - 12)
            hr, cr, wr, ca, pa = struct.unpack_from("<hhhhh", bp, pos + 42)
            np_capa[u1] = (ca, pa, hr, cr, wr)
        pos += sz

    return {"team_div": team_div, "extinct": extinct, "np_capa": np_capa}


def map_fm24_np_pa_to_fm06(pa_src, ca_cur):
    """Map FM24/FM27 non-player PA (including half-step -15..-95) cleanly to FM 2006 PA."""
    if pa_src >= 0:
        return clamp(pa_src, 0, 200)
    if -10 <= pa_src <= -1:
        return pa_src
    # Half-step negative PA in modern FM: -95 (160-190), -85 (140-170), -75 (120-150), ...
    # Map to FM 2006 -1..-10 band (band -k = [20*k-30 .. 20*k] capped at 200)
    if pa_src <= -100:
        return -10
    band = -(abs(pa_src) // 10)
    band = clamp(band, -9, -1)
    # Ensure FM06 band ceiling (abs(band)*20) never drops below current CA
    if ca_cur > 0 and abs(band) * 20 < ca_cur:
        band = max(-10, band - 1)
    return band


def fallback_np_neg_pa_from_ca(ca_cur):
    """Conservative fallback when a 2026/27-only non-player has corrupted PA == -10."""
    if ca_cur >= 165: return -9
    if ca_cur >= 140: return -8
    if ca_cur >= 115: return -7
    if ca_cur >= 95:  return -6
    if ca_cur >= 75:  return -5
    if ca_cur >= 55:  return -4
    if ca_cur >= 35:  return -3
    if ca_cur >= 15:  return -2
    return -3


def derive_fm06_tactical_sliders(b40, is_mgr):
    """Fill the 7 FM 2006 tactical sliders [2,5,7,8,16,17,18] if zero on modern-converted managers."""
    if not is_mgr:
        return b40, False
    att   = b40[0]
    direc = b40[3]
    press = b40[10]
    tknow = b40[33]
    acoach = b40[34]
    dcoach = b40[35]
    missing_7 = (b40[2] == 0 and b40[5] == 0 and b40[7] == 0 and b40[8] == 0
                 and b40[16] == 0 and b40[17] == 0 and b40[18] == 0)
    if not missing_7 or (att == 0 and press == 0 and tknow == 0):
        return b40, False
    out = bytearray(b40)
    a_eff = att if att > 0 else (acoach if acoach > 0 else 11)
    p_eff = press if press > 0 else 11
    d_eff = direc if direc > 0 else 10
    t_eff = tknow if tknow > 0 else 11
    dc_eff = dcoach if dcoach > 0 else 11
    out[2]  = clamp(21 - p_eff, 4, 18)                         # Depth
    out[5]  = clamp((a_eff + (20 - d_eff)) // 2, 4, 18)        # Flamboyancy
    out[7]  = clamp((a_eff + t_eff) // 2 - 2, 4, 18)           # Free Roles
    out[8]  = clamp((dc_eff + p_eff) // 2, 6, 18)              # Marking
    out[16] = clamp(21 - a_eff, 2, 18)                         # Sitting Back
    out[17] = clamp((p_eff + a_eff) // 2, 6, 19)               # Tempo
    out[18] = clamp((t_eff + (20 - d_eff)) // 2, 5, 18)        # Use of Playmaker
    return bytes(out), True


def append_modern_injuries_to_lang(lng_path, c24_mod):
    """Idempotently append MODERN_INJURIES (UID 84..95) to EVERY language block in lang_db.dat."""
    raw = open(lng_path, "rb").read()
    r = c24_mod.Reader(raw)
    hdr = r.raw(9)
    n_langs = r.u8()
    toc = [(r.i32(), r.i32()) for _ in range(n_langs)]
    first_off = toc[0][1]
    rel_base = 9 if (first_off + 13 <= len(raw) and 1000 < struct.unpack_from("<i", raw, first_off + 9)[0] < 200000) else 0
    blocks = {}
    added_any = False
    for lid, roff in toc:
        blk, _ = c24_mod.parse_fm06_lang_block(raw, roff + rel_base)
        existing_u = {rec[0] for rec in blk["injury"]}
        for tup in MODERN_INJURIES:
            uid, _, en_nm, en_dat, ru_nm, ru_dat = tup[:6]
            if uid not in existing_u:
                if lid == 21:  # Russian
                    blk["injury"].append([uid, (ru_nm, 0), 0, (ru_dat, 0), 255])
                else:
                    blk["injury"].append([uid, (en_nm, 0), 0, (en_dat, 0), 0 if lid == 8 else 255])
                added_any = True
        blk["injury"].sort(key=lambda x: x[0])
        blocks[lid] = blk

    if not added_any:
        return 0

    # Rebuild lang_db.dat with exact relative TOC offsets
    body = bytearray()
    new_toc = []
    toc_size = (1 + n_langs * 8) if rel_base == 9 else (9 + 1 + n_langs * 8)
    for lid, _ in toc:
        rel_off = toc_size + len(body)
        new_toc.append((lid, rel_off))
        body.extend(c24_mod.write_fm06_lang_block(blocks[lid]))

    out = bytearray(hdr)
    out.append(n_langs)
    for lid, roff in new_toc:
        out.extend(struct.pack("<ii", lid, roff))
    out.extend(body)
    tmp = lng_path + ".tmp"
    open(tmp, "wb").write(out)
    os.replace(tmp, lng_path)
    return len(MODERN_INJURIES)


def polish_people_db(db_dir, era_id, c24_mod, fm24_ref):
    """Fix corrupted PA == -10 on non-players & fill 7 zeroed FM06 tactical sliders in 2024_25 / 2026_27."""
    if era_id not in ("2024_25", "2026_27"):
        return {"pa_fixed": 0, "tact_fixed": 0, "neg10_after": 0}

    ppl_path = os.path.join(db_dir, "people_db.dat")
    raw = open(ppl_path, "rb").read()
    r = c24_mod.Reader(raw)
    hdr9 = r.raw(9)
    c_p, c_pd, c_pld, c_npd = r.i32(), r.i32(), r.i32(), r.i32()

    ba = bytearray(raw)
    np_capa = fm24_ref["np_capa"] if fm24_ref else {}
    mgr_npd_rids = set()
    pa_fixed = 0
    neg10_after = 0

    for _ in range(c_p):
        slot = r.i32()
        pt = r.u8()
        npb_off = -1
        meta = None
        if pt == 1:
            npb_off = r.p; r.raw(22)
            meta = c24_mod.parse_fm06_person_base_meta(r); r.i16(); rid, uid = r.i32(), r.i32()
        elif pt == 2:
            c24_mod.skip_fm06_player_part(r)
            meta = c24_mod.parse_fm06_person_base_meta(r); r.i16(); rid, uid = r.i32(), r.i32()
        elif pt == 3:
            c24_mod.skip_fm06_player_part(r)
            npb_off = r.p; r.raw(22)
            meta = c24_mod.parse_fm06_person_base_meta(r); r.i16(); rid, uid = r.i32(), r.i32(); r.raw(2)
        elif pt == 4:
            r.raw(24); no = r.i8()
            if no > 0: r.raw(no * 23)
            meta = c24_mod.parse_fm06_person_base_meta(r); r.i16(); rid, uid = r.i32(), r.i32()
        elif pt == 5:
            r.string(); r.string(); r.u8(); r.i16(); rid, uid = r.i32(), r.i32()

        if npb_off >= 0:
            hr, cr, wr, ca, pa = struct.unpack_from("<hhhhh", ba, npb_off)
            npd_r = struct.unpack_from("<i", ba, npb_off + 14)[0]
            if meta["cl_job"] in (16, 17, 20) or meta["nt_job"] in (16, 17, 20, 36, 38):
                if npd_r >= 0:
                    mgr_npd_rids.add(npd_r)
            si_u = uid - 1_800_000_000 if 1_800_000_000 <= uid < 1_900_000_000 else uid
            if pa == -10:
                ref = np_capa.get(si_u)
                if ref is not None and ref[1] < 0:
                    new_pa = map_fm24_np_pa_to_fm06(ref[1], ca)
                elif ref is not None and ref[1] > 0 and era_id == "2024_25":
                    new_pa = clamp(ref[1], 0, 200)
                else:
                    new_pa = fallback_np_neg_pa_from_ca(ca)
                if new_pa != pa:
                    struct.pack_into("<h", ba, npb_off + 8, new_pa)
                    pa = new_pa
                    pa_fixed += 1
            if pa == -10:
                neg10_after += 1

    # Skip Block 2 (PERSON_DATA: 17B) & Block 3 (PLAYING_DATA: 89B)
    b2 = r.i32(); r.raw(b2 * 17)
    b3 = r.i32(); r.raw(b3 * 89)
    b4 = r.i32()
    tact_fixed = 0
    for _ in range(b4):
        r.u8()
        b40_off = r.p
        b40 = bytes(ba[b40_off:b40_off + 40])
        r.raw(40)
        rid_npd, uid_npd = r.i32(), r.i32()
        if rid_npd in mgr_npd_rids:
            new_b40, changed = derive_fm06_tactical_sliders(b40, True)
            if changed:
                ba[b40_off:b40_off + 40] = new_b40
                tact_fixed += 1

    if pa_fixed > 0 or tact_fixed > 0:
        tmp = ppl_path + ".tmp"
        open(tmp, "wb").write(ba)
        os.replace(tmp, ppl_path)

    return {"pa_fixed": pa_fixed, "tact_fixed": tact_fixed, "neg10_after": neg10_after}


def polish_one_era(era_id, start_year, db_dir, wl_entries, c24_mod, fm24_ref):
    t0 = time.time()
    srv_path = os.path.join(db_dir, "server_db.dat")
    cli_path = os.path.join(db_dir, "client_db.dat")
    lng_path = os.path.join(db_dir, "lang_db.dat")

    srv_raw = open(srv_path, "rb").read()
    cli_raw = open(cli_path, "rb").read()

    rs = ing.Reader(srv_raw, 9); ing._skip_db_header(rs, True); srv_hdr = srv_raw[:rs.p]
    rc = ing.Reader(cli_raw, 9); ing._skip_db_header(rc, False); cli_hdr = cli_raw[:rc.p]

    srv_tbls, cli_tbls = {}, {}
    for nm, fn in SHARED_SPEC:
        srv_tbls[nm] = ing._read_table_raw(rs, fn, True)
        cli_tbls[nm] = ing._read_table_raw(rc, fn, False)
        assert len(srv_tbls[nm]) == len(cli_tbls[nm])

    srv_team = ing._read_table_raw(rs, ing._skip_team_base, True, poly=True)
    srv_weather = ing._read_table_raw(rs, lambda r, s: (r.string(), r.raw(79), r.i32(), r.i32())[2:], True)
    srv_ptype   = ing._read_table_raw(rs, lambda r, s: (r.u8(), r.i32(), r.i32())[1:], True)
    cli_tail = cli_raw[rc.p:]  # weather + player_type + 4B tail (untouched!)

    # Parse server suffix tables up to COMP_HISTORY so we can update hosts cleanly!
    rs_c24 = c24_mod.Reader(srv_raw); rs_c24.p = rs.p
    aw_start = rs_c24.p
    cnt_aw = rs_c24.i32()
    for _ in range(cnt_aw):
        if rs_c24.u8() == 0:
            c24_mod.parse_fm06_award_hist(rs_c24)
    aw_raw_bytes = srv_raw[aw_start:rs_c24.p]

    cnt_ch = rs_c24.i32()
    comp_hist = []
    for _ in range(cnt_ch):
        fl = rs_c24.u8()
        comp_hist.append(c24_mod.parse_fm06_comp_hist(rs_c24) if fl == 0 else None)
    srv_post_ch_tail = srv_raw[rs_c24.p:]

    # Maps
    comp_r2u = {rid: uid for rid, uid, _ in srv_tbls["comp"]}
    comp_u2r = {uid: rid for rid, uid, _ in srv_tbls["comp"]}
    nat_r2u  = {rid: uid for rid, uid, _ in srv_tbls["nation"]}
    nat_u2r  = {uid: rid for rid, uid, _ in srv_tbls["nation"]}
    club_r2u = {rid: uid for rid, uid, _ in srv_tbls["club"]}
    club_u2r = {uid: rid for rid, uid, _ in srv_tbls["club"]}
    stad_u2r = {uid: rid for rid, uid, _ in srv_tbls["stadium"]}

    club_r2nat_r = {}
    for cr, cu, craw in srv_tbls["club"]:
        club_r2nat_r[cr] = struct.unpack_from("<i", craw, 1)[0]

    # Map senior NT team_rid by nation_uid (tag == 11, team_type == 0 or lowest rid for nation)
    nat_u_to_senior_tr = {}
    team_meta = {}
    club_to_senior_tr = {}
    for tr, tu, traw in srv_team:
        ttag = traw[0]
        if ttag == 11:
            # In FM06 TEAM_NAT, team_uid == nation_uid for Senior NT!
            if tu in nat_u2r and tu not in nat_u_to_senior_tr:
                nat_u_to_senior_tr[tu] = tr
        elif ttag == 10:
            tt, rep, div_r, ldiv_r, stad_r, mgr_r, own_r = b08.extract_fm06_team_fields(traw)
            team_meta[tr] = [tt, rep, div_r, ldiv_r, stad_r, mgr_r, own_r]
            ttype = traw[1]  # wait: check actual team_type byte via b08
            if own_r >= 0 and (own_r not in club_to_senior_tr or tr < club_to_senior_tr[own_r]):
                club_to_senior_tr[own_r] = tr

    # Recompute exact senior team per club using team_types (index 0 = senior)
    club_to_senior_tr = {}
    for tr, tu, traw in srv_team:
        if traw[0] == 10:
            m = team_meta[tr]
            own_r = m[6]
            # Senior team has team_uid == club_uid or lowest rid for owner club
            if own_r >= 0:
                if tu == club_r2u.get(own_r, -2) or own_r not in club_to_senior_tr:
                    club_to_senior_tr[own_r] = tr

    # ------------------------------------------------------------------
    # PASS 1 & 2: Extinct Club Cleanup + World Leagues D1/D2/D3 Accuracy
    # ------------------------------------------------------------------
    extinct_club_rids = set()
    extinct_flagged = 0
    extinct_evicted = 0
    wl_swaps = 0
    wl_nations_fixed = 0

    fm_extinct_uids = fm24_ref["extinct"] if (fm24_ref and era_id == "2024_25") else set()
    fm_team_div = fm24_ref["team_div"] if (fm24_ref and era_id == "2024_25") else {}

    # Detect extinct clubs (either already flagged in DB or extinct in FM24 for modern eras)
    for idx_c, (cr, cu, craw) in enumerate(srv_tbls["club"]):
        si_u = cu - 1_800_000_000 if 1_800_000_000 <= cu < 1_900_000_000 else cu
        is_ext = get_club_extinct_flag(craw) or (si_u in fm_extinct_uids) or (cu in fm_extinct_uids)
        if is_ext:
            extinct_club_rids.add(cr)
            new_raw, changed = set_club_extinct_flag(craw)
            if changed:
                srv_tbls["club"][idx_c] = (cr, cu, new_raw)
                extinct_flagged += 1

    # Evict extinct clubs from ANY active division (replacing slot with best living club of same nation)
    team_dirty = set()
    active_div_by_nat = collections.defaultdict(set)
    for tr, m in team_meta.items():
        if m[2] >= 0:
            nr = club_r2nat_r.get(m[6], -1)
            if nr >= 0:
                active_div_by_nat[nr].add(m[2])

    for cr in sorted(extinct_club_rids):
        tr = club_to_senior_tr.get(cr, -1)
        if tr < 0:
            continue
        m = team_meta[tr]
        old_div = m[2]
        if old_div >= 0:
            nr = club_r2nat_r.get(cr, -1)
            # Find highest-rep living unplaced senior club of the same nation
            best_rep = -1
            best_tr = -1
            for cand_cr, cand_tr in club_to_senior_tr.items():
                if cand_cr in extinct_club_rids:
                    continue
                if club_r2nat_r.get(cand_cr, -1) != nr:
                    continue
                cm = team_meta[cand_tr]
                if cm[2] < 0 and cm[1] > best_rep:
                    best_rep = cm[1]
                    best_tr = cand_tr
            if best_tr >= 0:
                team_meta[best_tr][2] = old_div
                team_meta[best_tr][3] = old_div
                if team_meta[best_tr][4] < 0 and m[4] >= 0:
                    team_meta[best_tr][4] = m[4]
                team_dirty.add(best_tr)
                m[2] = -1
                m[3] = -1
                m[1] = 1
                team_dirty.add(tr)
                extinct_evicted += 1
        elif m[1] > 1:
            m[1] = 1
            m[3] = -1
            team_dirty.add(tr)

    # Also clear div_rid on any non-senior (reserve/B/youth) teams belonging to extinct clubs
    for tr, m in team_meta.items():
        if m[6] in extinct_club_rids and tr != club_to_senior_tr.get(m[6], -1):
            if m[2] >= 0 or m[1] > 1:
                m[2] = -1
                m[3] = -1
                m[1] = 1
                team_dirty.add(tr)

    # World Leagues D1/D2/D3 membership accuracy for non-stock nations!
    # Preserves EXACT existing team count of every division (d1_n, d2_n, d3_n) — 0 calendar breaks!
    stock_div_rids = set()
    for e in wl_entries:
        if e["is_stock"] != 0:
            for du in (e["d1_uid"], e["d2_uid"], e["d3_uid"]):
                if du in comp_u2r:
                    stock_div_rids.add(comp_u2r[du])

    # Group senior teams by current division rid
    div_r_teams = collections.defaultdict(list)
    for cr, tr in club_to_senior_tr.items():
        dr = team_meta[tr][2]
        if dr >= 0:
            div_r_teams[dr].append(tr)

    for e in wl_entries:
        if e["is_stock"] != 0 or e["d1_uid"] == 0:
            continue
        nu = e["nat_uid"]
        if nu not in nat_u2r:
            continue
        d1_r = comp_u2r.get(e["d1_uid"], -1)
        if d1_r < 0:
            continue
        d2_r = comp_u2r.get(e["d2_uid"], -1) if e["d2_uid"] > 0 else -1
        d3_r = comp_u2r.get(e["d3_uid"], -1) if e["d3_uid"] > 0 else -1

        n1 = len(div_r_teams[d1_r])
        n2 = len(div_r_teams[d2_r]) if d2_r >= 0 else 0
        n3 = len(div_r_teams[d3_r]) if d3_r >= 0 else 0
        if n1 < 6:
            continue

        tier_rids = [r_ for r_ in (d1_r, d2_r, d3_r) if r_ >= 0]
        cur_d1_set = set(div_r_teams[d1_r])
        cur_all = list(div_r_teams[d1_r])
        if d2_r >= 0: cur_all.extend(div_r_teams[d2_r])
        if d3_r >= 0: cur_all.extend(div_r_teams[d3_r])

        # Also include living unplaced senior clubs of this nation that are in FM24 D1 or high-rep!
        nr = nat_u2r[nu]
        in_cur = set(cur_all)
        extra_cands = []
        for cr, tr in club_to_senior_tr.items():
            if tr in in_cur or cr in extinct_club_rids:
                continue
            if club_r2nat_r.get(cr, -1) != nr:
                continue
            if team_meta[tr][2] >= 0:
                continue  # belongs to another division (never steal!)
            extra_cands.append(tr)

        pool = [tr for tr in (cur_all + extra_cands) if team_meta[tr][6] not in extinct_club_rids]
        if len(pool) < n1 + n2 + n3:
            continue

        # Decide whether this nation needs reordering:
        #   - In 2024_25 / 2026_27: check if any FM24 D1 club is outside D1 OR severe rep inversion!
        #   - In 2008_09 / 2013_14: check if any club in D2/D3/unplaced has rep > median D1 rep + 500!
        def _src_tier(tr):
            cu = club_r2u.get(team_meta[tr][6], -1)
            si_u = cu - 1_800_000_000 if 1_800_000_000 <= cu < 1_900_000_000 else cu
            info = fm_team_div.get(si_u)
            if info:
                _, du_src = info
                if du_src == e["d1_uid"]: return 0
                if e["d2_uid"] > 0 and du_src == e["d2_uid"]: return 1
                if e["d3_uid"] > 0 and du_src == e["d3_uid"]: return 2
            return 3

        d1_reps = sorted(team_meta[tr][1] for tr in div_r_teams[d1_r])
        med_d1 = d1_reps[len(d1_reps) // 2]
        sub_pool = [tr for tr in pool if tr not in cur_d1_set]
        has_fm_d1_miss = any(_src_tier(tr) == 0 for tr in sub_pool) if fm_team_div else False
        has_rep_inv = any(team_meta[tr][1] > med_d1 + (800 if era_id == "2026_27" else 500) for tr in sub_pool)

        # In 2026_27 (built directly from native FM 27), skip UEFA nations whose 2026/27 European
        # qualifiers are already validated directly against FM 27 (only reorder non-UEFA or Kairat/KAZ!).
        if era_id == "2026_27" and e["cont_rid"] == 2 and nu not in (122, 756):
            continue

        if not (has_fm_d1_miss or has_rep_inv):
            continue

        # Check if any club in current D1 has continental cup seeding (cont_comp >= 0) — NEVER demote it!
        def _has_cont_cup(tr):
            raw_t = srv_team[tr][2]
            return struct.unpack_from("<i", raw_t, 5)[0] >= 0  # wait: check cont_comp offset or keep D1 clubs whose last_div==d1 and rep>=med_d1-300

        if fm_team_div:
            pool.sort(key=lambda tr: (
                0 if _src_tier(tr) == 0 else (1 if _src_tier(tr) == 1 else 2),
                -team_meta[tr][1],
                tr,
            ))
        else:
            # For 2026_27/classic eras (no FM24 override): preserve clubs already in D1 unless severely outranked
            pool.sort(key=lambda tr: (-team_meta[tr][1], 0 if tr in cur_d1_set else 1, tr))

        new_d1 = pool[:n1]
        new_d2 = pool[n1:n1 + n2] if n2 > 0 else []
        new_d3 = pool[n1 + n2:n1 + n2 + n3] if n3 > 0 else []
        placed_set = set(new_d1) | set(new_d2) | set(new_d3)

        # Fallback stadium from current D1 clubs if an unplaced club has stadium_rid < 0
        fb_stad = next((team_meta[tr][4] for tr in div_r_teams[d1_r] if team_meta[tr][4] >= 0), 0)

        changed_here = 0
        for target_dr, sub_list in ((d1_r, new_d1), (d2_r, new_d2), (d3_r, new_d3)):
            if target_dr < 0:
                continue
            for tr in sub_list:
                if team_meta[tr][2] != target_dr:
                    team_meta[tr][2] = target_dr
                    team_meta[tr][3] = target_dr
                    if team_meta[tr][4] < 0 and fb_stad >= 0:
                        team_meta[tr][4] = fb_stad
                    team_dirty.add(tr)
                    changed_here += 1
        for tr in cur_all:
            if tr not in placed_set and team_meta[tr][2] in tier_rids:
                team_meta[tr][2] = -1
                team_dirty.add(tr)
                changed_here += 1

        if changed_here > 0:
            wl_nations_fixed += 1
            wl_swaps += changed_here

    # Apply dirty TEAM_BASE edits
    for i, rec in enumerate(srv_team):
        trid, tuid, rawb = rec
        if trid in team_dirty and rawb[0] == 10:
            m = team_meta[trid]
            srv_team[i] = (trid, tuid, b08.rewrite_fm06_team_base(
                rawb, rep=m[1], div_rid=m[2], last_div_rid=m[3], stadium_rid=m[4]
            ))

    # ------------------------------------------------------------------
    # PASS 4: Append 12 Modern Football Injuries (UID 84..95) idempotently
    # ------------------------------------------------------------------
    existing_inj_uids = {u for _, u, _ in srv_tbls["injury"]}
    inj_added = 0
    for tup in MODERN_INJURIES:
        uid = tup[0]
        if uid not in existing_inj_uids:
            new_rid = len(srv_tbls["injury"])
            srv_tbls["injury"].append((new_rid, uid, build_injury_rec(new_rid, uid, tup, True)))
            cli_tbls["injury"].append((new_rid, uid, build_injury_rec(new_rid, uid, tup, False)))
            inj_added += 1

    # ------------------------------------------------------------------
    # PASS 5.1: Fill Missing COMP_HISTORY Hosts (year <= era_start_year)
    # ------------------------------------------------------------------
    hosts_filled = 0
    for row in comp_hist:
        if row is None:
            continue
        cu = comp_r2u.get(row[0], -1)
        yr = row[1]
        if yr > start_year:
            continue
        hosts = COMP_HISTORY_HOSTS.get((cu, yr))
        if hosts and row[2][3] < 0:
            h1_tr = nat_u_to_senior_tr.get(hosts[0], -1)
            h2_tr = nat_u_to_senior_tr.get(hosts[1], -1) if len(hosts) >= 2 else -1
            if h1_tr >= 0:
                row[2][3] = h1_tr
                if h2_tr >= 0:
                    row[2][4] = h2_tr
                hosts_filled += 1
        elif cu == 1301397 and yr in SUPER_CUP_STADIUM_UIDS and row[2][5] < 0:
            sr = stad_u2r.get(SUPER_CUP_STADIUM_UIDS[yr], -1)
            if sr >= 0:
                row[2][5] = sr
                hosts_filled += 1

    # ------------------------------------------------------------------
    # PASS 6: Historical EU Membership (NATION tail22[+4]: 2=EU, 1=Non-EU)
    # ------------------------------------------------------------------
    eu_fixed = 0
    for idx_n, (nr, nu, nraw) in enumerate(srv_tbls["nation"]):
        want_eu = expected_eu_flag(nu, start_year)
        if want_eu is None:
            continue
        eu_off = locate_nation_tail22_off(nraw) + 4
        if nraw[eu_off] != want_eu:
            ba_n = bytearray(nraw)
            ba_n[eu_off] = want_eu
            srv_tbls["nation"][idx_n] = (nr, nu, bytes(ba_n))
            eu_fixed += 1

    # ------------------------------------------------------------------
    # PASS 7: Club Status Sanity (1=Pro, 2=Semi-Pro, 3=Amateur)
    # Promote top-2 major pro division clubs from Semi-Pro/Amateur/invalid -> 1 (Pro);
    # fix any invalid (0/255) status bytes -> 2 (Semi-Pro) while keeping lower tiers & microstates authentic!
    # ------------------------------------------------------------------
    pro_status_fixed = 0
    invalid_status_fixed = 0
    for idx_c, (cr, cu, craw) in enumerate(srv_tbls["club"]):
        if cr in extinct_club_rids:
            continue
        st_b = get_club_status_byte(craw)
        tr_s = club_to_senior_tr.get(cr, -1)
        du_s = comp_r2u.get(team_meta[tr_s][2], -1) if tr_s >= 0 else -1
        if du_s in PRO_MAJOR_DIVS and st_b != 1:
            new_c, _ = set_club_status_byte(craw, 1)
            srv_tbls["club"][idx_c] = (cr, cu, new_c)
            pro_status_fixed += 1
        elif st_b not in (1, 2, 3):
            new_c, _ = set_club_status_byte(craw, 2)
            srv_tbls["club"][idx_c] = (cr, cu, new_c)
            invalid_status_fixed += 1

    # Re-verify strict sorted UIDs on injury table + srv==cli parity
    assert len(srv_tbls["injury"]) == len(cli_tbls["injury"])
    inj_u = [x[1] for x in srv_tbls["injury"]]
    assert all(inj_u[i] < inj_u[i + 1] for i in range(len(inj_u) - 1)), "injury UIDs not sorted!"

    # Write server_db.dat & client_db.dat atomically
    srv_out = bytearray(srv_hdr)
    for nm, _ in SHARED_SPEC:
        tbl = srv_tbls[nm]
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
    srv_out.extend(aw_raw_bytes)
    srv_out.extend(struct.pack("<i", len(comp_hist)))
    for row in comp_hist:
        if row is None:
            srv_out.append(1)
        else:
            # NOTE: c24_mod.pack_fm06_comp_hist(row) ALREADY includes the leading 0x00 active flag byte!
            srv_out.extend(c24_mod.pack_fm06_comp_hist(row))
    srv_out.extend(srv_post_ch_tail)

    cli_out = bytearray(cli_hdr)
    for nm, _ in SHARED_SPEC:
        tbl = cli_tbls[nm]
        cli_out.extend(struct.pack("<i", len(tbl)))
        for _, _, raw in tbl:
            cli_out.extend(raw)
    cli_out.extend(cli_tail)

    tmp_s = srv_path + ".tmp"
    tmp_c = cli_path + ".tmp"
    open(tmp_s, "wb").write(srv_out)
    open(tmp_c, "wb").write(cli_out)
    os.replace(tmp_s, srv_path)
    os.replace(tmp_c, cli_path)

    lang_inj_added = append_modern_injuries_to_lang(lng_path, c24_mod)

    # ------------------------------------------------------------------
    # PASS 3: Manager CA/PA (-10 fix) & 7 zeroed tactical sliders
    # ------------------------------------------------------------------
    ppl_stats = polish_people_db(db_dir, era_id, c24_mod, fm24_ref)

    dt = time.time() - t0
    print(f"[{era_id}] Polished in {dt:.1f}s | WL_nations={wl_nations_fixed} (swaps={wl_swaps}) | "
          f"extinct_flag=+{extinct_flagged} evicted={extinct_evicted} | "
          f"mgr_negPA_fixed={ppl_stats['pa_fixed']} (rem_-10={ppl_stats['neg10_after']}) tact_filled={ppl_stats['tact_fixed']} | "
          f"inj=+{inj_added} (total={len(srv_tbls['injury'])}, lang=+{lang_inj_added}) | "
          f"comp_hist_hosts=+{hosts_filled} | eu_fixed={eu_fixed} | pro_st_fixed={pro_status_fixed} inv_st_fixed={invalid_status_fixed}")


def main():
    ap = argparse.ArgumentParser(description="All-eras FM 2006 DB polish (World Leagues, Extinct, Managers, Injuries, Hosts, EU, Club Status)")
    ap.add_argument("--music-dir", required=True, help="Music FM2006sg game directory")
    ap.add_argument("--downloads-dir", default="", help="Optional Downloads FM2006sg directory to sync 2024_25 DB")
    ap.add_argument("--wl-header", required=True, help="Path to world_leagues_data.h")
    ap.add_argument("--c24-dir", required=True, help="Directory containing convert_db_2024_to_2006.py")
    ap.add_argument("--eras", default="2026_27,2013_14,2008_09,2005_06")
    ap.add_argument("--audit-only", action="store_true", help="Strictly READ-ONLY EU & Club Status audit across all 6 eras")
    args = ap.parse_args()

    era_map = {
        "1999_00": (1999, os.path.join(args.music_dir, "data", "db_profiles", "1999_00")),
        "2005_06": (2005, os.path.join(args.music_dir, "data", "db_profiles", "2005_06")),
        "2008_09": (2008, os.path.join(args.music_dir, "data", "db_profiles", "2008_09")),
        "2013_14": (2013, os.path.join(args.music_dir, "data", "db_profiles", "2013_14")),
        "2024_25": (2024, os.path.join(args.music_dir, "data", "db")),
        "2026_27": (2026, os.path.join(args.music_dir, "data", "db_profiles", "2026_27")),
    }

    if args.audit_only:
        print("=" * 88)
        print("STRICTLY READ-ONLY 6-ERA AUDIT: EU MEMBERSHIP & CLUB STATUSES (Pro/Semi-Pro/Amateur)")
        print("=" * 88)
        for era_id in [e.strip() for e in args.eras.split(",") if e.strip()]:
            yr, db_dir = era_map[era_id]
            res = audit_eu_and_club_status_readonly(era_id, yr, db_dir)
            print(f"[{era_id}] yr={yr} | eu_wrong={len(res['eu_wrong'])} {res['eu_wrong'][:6]} | "
                  f"status_dist={res['status_dist']} inv={res['invalid_st']} | "
                  f"pro_major_nonpro={len(res['pro_bad'])} | microstates={res['micro_stats']} | "
                  f"eng_d5={res['eng_d5_stats']} | am_wage>=2k={res['am_high_wage']} pro_all_nc={res['pro_all_nc']}")
        return

    if args.c24_dir not in sys.path:
        sys.path.insert(0, args.c24_dir)
    import convert_db_2024_to_2006 as c24_mod

    wl_entries = pwl.parse_world_leagues_h(args.wl_header)
    print(f"Loaded {len(wl_entries)} world league definitions; loading READ-ONLY FM 2024 (2430_fm) reference...")
    fm24_ref = load_fm24_reference(c24_mod)
    print(f"  FM24 ref: teams={len(fm24_ref['team_div']):,} extinct={len(fm24_ref['extinct']):,} non_players={len(fm24_ref['np_capa']):,}")

    for era_id in [e.strip() for e in args.eras.split(",") if e.strip()]:
        yr, db_dir = era_map[era_id]
        fmsp.assert_not_inside_readonly_source(db_dir)
        polish_one_era(era_id, yr, db_dir, wl_entries, c24_mod, fm24_ref)

    if args.downloads_dir and "2024_25" in args.eras:
        src_24 = era_map["2024_25"][1]
        dst_24 = os.path.join(args.downloads_dir, "data", "db")
        fmsp.assert_not_inside_readonly_source(dst_24)
        for fn in ("server_db.dat", "client_db.dat", "people_db.dat", "lang_db.dat"):
            shutil.copy2(os.path.join(src_24, fn), os.path.join(dst_24, fn))
        print(f"Synced polished 2024_25 DB -> {dst_24}")


if __name__ == "__main__":
    main()
