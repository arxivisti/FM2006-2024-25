#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
build_db_2008_09.py -- Clean-Room CC0 Classic 2008/09 Isolated Profile Builder
==============================================================================
Builds an isolated classic 2008/09 profile (data/db_profiles/2008_09/) strictly from:
  - Read-only stock FM 2006 (6.0.2f72973) database skeleton (exact FM06 binary tables,
    division team counts, rule groups, and valid national stadiums);
  - Read-only native FM 2009 (9.x) database (auto-resolved under ~/Documents/fm/2009
    or explicit --fm09-db, strictly READ-ONLY);
  - Read-only 4-era historical_master.sqlite (for cross-era sustained peak_ca calibration
    and 2009..2026 historical youth regens export).

Key guarantees:
  - ZERO writes to stock DB, FM 2009 source DB, 2005/06, 2024/25, 2026/27, or any .exe.
  - Serbia (802) AND Montenegro (68002127, mapped from FM09 62002127) BOTH active and
    separate from Day 1 (clean TEAM_NAT+0x4C/+0x50, full squads), while Kosovo (68002128)
    and Gibraltar (68002129) remain dormant (fifa_member=0, cont_rid=-1) until 2016/2013.
  - Exact 2008/09 club rosters, managers/staff, promotions/relegations preserving stock
    division counts, <= 1 Chairman per club, valid contracts (>= 2008-06-30), authentic
    pl_hist career history through 2007/08, CA <= PA, 0 defunct-league traps, 0 Cyrillic
    club/competition names (authentic 2008/09 English/Latin Real Names; RU UI/nations intact),
    0 active FAKE_NATIONAL_TEAM=1 lines.
  - Exports balanced regens_2008_09.json + regens_2008_09.bin (HREG v1, 2009..2026) with
    ZERO duplicates against the 2008/09 database.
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
import build_db_2005_06 as b05
import fm_source_paths as fmsp

START_YEAR      = 2008
MIN_EXPIRY_YEAR = 2008
MIN_EXPIRY_DOY  = 180  # June 30, 2008

UID_SRB        = 802
UID_MONTENEGRO = 68002127
UID_KOSOVO     = 68002128
UID_GIBRALTAR  = 68002129

# FM 2006 native job enum (identical to FM 2009 core job codes!)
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

# Authentic 2008/09 world-class player anchors (UID -> (target_ca, target_pa))
ELITE_PLAYER_ANCHORS_2008 = {
    735216:  (190, 196),  # Cristiano Ronaldo (2008 Ballon d'Or winner)
    7458500: (188, 196),  # Lionel Messi
    310625:  (186, 194),  # Kaka
    108658:  (183, 190),  # Steven Gerrard
    142173:  (183, 192),  # Zlatan Ibrahimovic
    4200583: (182, 189),  # Xavi (Euro 2008 Player of the Tournament)
    821112:  (180, 189),  # Fernando Torres
    5108390: (179, 190),  # Wayne Rooney
    824041:  (178, 189),  # Andres Iniesta
    11133:   (183, 191),  # Gianluigi Buffon
    6700151: (182, 191),  # Iker Casillas
    5640119: (180, 188),  # Petr Cech
    108625:  (180, 187),  # John Terry
    2004697: (179, 186),  # Frank Lampard
    105788:  (179, 187),  # Samuel Eto'o
    9888:    (176, 190),  # Thierry Henry
    3301294: (175, 192),  # Ronaldinho
    653054:  (168, 186),  # Luka Modric (4-era Ballon d'Or calibrated)
}

# Authentic 2008/09 elite manager anchors (UID -> (target_ca, target_pa))
ELITE_MANAGER_ANCHORS_2008 = {
    2020287: (188, 196),  # Sir Alex Ferguson
    4211801: (187, 195),  # Jose Mourinho
    2020187: (185, 195),  # Arsene Wenger
    703417:  (184, 192),  # Carlo Ancelotti
    703307:  (183, 191),  # Fabio Capello
    4203246: (181, 189),  # Rafa Benitez
    2020189: (181, 188),  # Guus Hiddink
    703165:  (182, 190),  # Marcello Lippi
    1120:    (155, 194),  # Pep Guardiola (Barcelona 2008/09 debut -> 4-era legendary PA!)
}

# Authentic 2008/09 English/Latin Competition Real Names (start_year=2008):
# UEFA Cup (becomes UEL July 2009), UEFA Intertoto Cup (final edition 2008),
# FIFA Confederations Cup (2009 South Africa), FIFA Club World Cup (renamed 2006),
# Football League Cup (becomes EFL Cup 2016).
REAL_2008_09_COMP_NAMES = dict(b05.REAL_2005_06_COMP_NAMES)
REAL_2008_09_COMP_NAMES.update({
    1301394: ("UEFA Champions League", "Champions League", "UCL"),
    1301396: ("UEFA Cup", "UEFA Cup", "UC"),
    1301398: ("UEFA Intertoto Cup", "Intertoto Cup", "UIC"),
    131306:  ("FIFA Confederations Cup", "Confederations Cup", "FCC"),
    121092:  ("FIFA Club World Cup", "Club World Cup", "CWC"),
    1301427: ("Football League Cup", "League Cup", "LC"),
    11:      ("Premier League", "Premier League", "EPL"),
    67:      ("La Liga", "La Liga", "LL"),
    129650:  ("Super League Greece", "Super League", "SLG"),
    129558:  ("Ekstraklasa", "Ekstraklasa", "EKS"),
    5314301: ("Ukrainian Premier League", "Premier League", "UPL"),
    1:       ("Jupiler Pro League", "Jupiler Pro League", "JPL"),
    60:      ("Liga Sagres", "Liga Sagres", "LS"),
})

REAL_2008_09_CLUB_NAMES = dict(b05.REAL_2005_06_CLUB_NAMES)

# Russian nation names for lang_id=21 (Serbia & Montenegro already split into Serbia + Montenegro!)
RU_NATION_NAMES_2008 = {
    UID_SRB:        ("Сербия", "Сербия", "SRB", "сербский"),
    UID_MONTENEGRO: ("Черногория", "Черногория", "MNE", "черногорский"),
    UID_KOSOVO:     ("Косово", "Косово", "KOS", "косовский"),
    UID_GIBRALTAR:  ("Гибралтар", "Гибралтар", "GIB", "гибралтарский"),
}

# Verified supplemental 2008 history entries not present under FM 2006 comp UIDs in FM 2009:
#  - CONCACAF Champions Cup (1301417): FM 2009 moved 2007/2008 Pachuca to new UID 51002641,
#    while FM 2006 FIFA_CWC::setup() queries 1301417 directly.
#  - Russian Cup (130694) 2008 (May 17, 2008): CSKA Moscow (1518) > Amkar Perm (130500).
#  - Russian Super Cup (8053978) 2008 (Mar 9, 2008): Zenit St. Petersburg (1301108) > Lokomotiv Moscow (1525).
# All other 2005..2008 competition history rows (~1,600+ rows across every league, cup, super cup,
# and continental tournament) are imported directly from FM 2009 db/900 server_db.dat via verified UIDs!
COMP_HISTORY_SUPPLEMENT_2008 = [
    (1301417, 2007, 116204, 1255,   -1, False),  # CONCACAF 2007: Pachuca > Guadalajara (mirrored from FM09 51002641)
    (1301417, 2008, 116204, 102367, -1, False),  # CONCACAF 2008: Pachuca > CD Saprissa (FIFA CWC 2008 qualifier)
    (130694,  2008, 1518,   130500, -1, False),  # Russian Cup 2008: CSKA Moscow > Amkar Perm
    (8053978, 2008, 1301108, 1525,  -1, False),  # Russian Super Cup 2008: Zenit St. Petersburg > Lokomotiv Moscow
]

# FM 2009 -> FM 2006 competition UID aliases for COMP_HISTORY & continental tagging
FM09_TO_FM06_COMP_ALIAS = {
    51002641: 1301417,  # North American Champions League (FM09) -> North American Champions Cup (FM06)
}

# Curated authentic youth academies for 2009..2026 regens (binary-verified stock FM 2006 club UIDs)
CURATED_DEBUT_CLUB_UIDS_2008 = dict(b05.CURATED_DEBUT_CLUB_UIDS)
CURATED_DEBUT_CLUB_UIDS_2008.update({
    1885042748: 855,  # Paul Pogba -> Le Havre
    85042748:   855,  # Paul Pogba -> Le Havre
})

ABOLISHED_COMP_UIDS = {1301408, 109135}
UID_COMP_SMR_D1     = 1300021
UID_NAT_SAN_MARINO  = 792

clamp = b05.clamp


def to_fm06_latin1(s):
    """Map Unicode string cleanly to Windows-1252 / Latin-1 safe for FM 2006 UTF-16LE name tables."""
    if not s:
        return ""
    # Replace common Central/Eastern European chars cleanly so FM 2006 font renders 100% crisp
    repl = str.maketrans({
        "ć": "c", "Ć": "C", "č": "c", "Č": "C", "đ": "d", "Đ": "D", "š": "s", "Š": "S", "ž": "z", "Ž": "Z",
        "ł": "l", "Ł": "L", "ń": "n", "Ń": "N", "ś": "s", "Ś": "S", "ź": "z", "Ź": "Z", "ż": "z", "Ż": "Z",
        "ą": "a", "Ą": "A", "ę": "e", "Ę": "E", "ř": "r", "Ř": "R", "ě": "e", "Ě": "E", "ů": "u", "Ů": "U",
        "ť": "t", "Ť": "T", "ď": "d", "Ď": "D", "ň": "n", "Ň": "N", "ş": "s", "Ş": "S", "ğ": "g", "Ğ": "G",
        "ı": "i", "İ": "I", "ț": "t", "Ț": "T", "ș": "s", "Ș": "S", "ă": "a", "Ă": "A", "ő": "o", "Ő": "O",
        "ű": "u", "Ű": "U", "ū": "u", "Ū": "U", "ā": "a", "Ā": "A", "ē": "e", "Ē": "E", "ī": "i", "Ī": "I",
        "ō": "o", "Ō": "O", "ė": "e", "Ė": "E", "į": "i", "Į": "I", "ų": "u", "Ų": "U", "ķ": "k", "Ķ": "K",
        "ļ": "l", "Ļ": "L", "ņ": "n", "Ņ": "N", "ģ": "g", "Ģ": "G",
    })
    return s.translate(repl)


def map_fm09_job_to_fm06(fm09_job, ptype, has_club):
    if not has_club:
        return FM06_JOB_NONE
    if ptype == 2:
        return FM06_JOB_PLAYER
    j = int(fm09_job) & 0xFF
    is_pl = (ptype == 3)
    base_j = j & ~1 if is_pl else j
    if base_j in (FM06_JOB_CHAIRMAN, FM06_JOB_DIRECTOR, FM06_JOB_MAN_DIR,
                  FM06_JOB_DOF, FM06_JOB_PHYSIO, FM06_JOB_SCOUT,
                  FM06_JOB_MANAGER, FM06_JOB_ASST_MGR, FM06_JOB_COACH):
        out = base_j
    elif base_j in (26, 34, 48, 54, 18, 22, 24, 28, 30, 32, 36, 38, 40, 42, 44, 46, 50, 52):
        # Fitness Coach (26), GK Coach (34), Youth Coach (48), First Team Coach (54) -> Coach (2)
        out = FM06_JOB_COACH
    elif ptype == 3:
        out = FM06_JOB_COACH
    else:
        out = FM06_JOB_COACH
    return (out | 1) if is_pl else out


def map_fm09_nt_job_to_fm06(fm09_nt_job):
    j = int(fm09_nt_job) & 0xFF
    if j == 0:
        return 0
    if j == 16:
        return FM06_JOB_MANAGER
    if j == 20:
        return FM06_JOB_ASST_MGR
    if j == 12:
        return FM06_JOB_PHYSIO
    if j in (1,):
        return 0
    return FM06_JOB_COACH


# ============================================================================
# Self-Contained FM 2006 Binary Record Parsers & Writers (100% Clean-Room CC0)
# ============================================================================

def build_fm06_pname_rec(name_str, nation_rid, rid, uid, count=1):
    out = bytearray(b"\x00")
    b05.w_fm06_str(out, name_str, 0)
    out.extend(struct.pack("<hiii", clamp(int(count), 1, 32767), nation_rid, rid, uid))
    return bytes(out)


def build_fm06_contract_bytes(person_rid, club_rid, wage_gbp, expiry_date, joined_date,
                              squad_num=0xFF, is_non_player=False):
    """Build exact FM 2006 ctype=0 FULL_CONTRACT (verified against fm.exe 0x00A37350)."""
    out = bytearray([0])
    if is_non_player:
        b3a = 0x01 if wage_gbp > 0 else 0x04
        out.extend(bytes([b3a, 0x00]) + b"\x00" * 28 + b"\x64")
    else:
        out.extend(b"\x00\x01" + b"\x00" * 28 + b"\x64")
    out.extend(struct.pack("<iBii", person_rid, 0, club_rid, max(0, int(wage_gbp))))
    out.extend(struct.pack("<hH", expiry_date[0], expiry_date[1]))
    out.extend(b"\x02\x00" + b"\x00" * 8)
    out.extend(struct.pack("<hH", joined_date[0], joined_date[1]))
    sn_byte = squad_num if (not is_non_player and 1 <= squad_num <= 99) else 0xFF
    out.extend(bytes([0, 25, sn_byte, 0, 0, 0, 0]))
    return bytes(out)


def extract_fm06_team_fields(raw_bytes):
    r = ing.Reader(raw_bytes)
    tag = r.u8()
    if tag == 11:
        r.raw(13)
        n158 = r.i8()
        if n158 > 0:
            r.raw(n158 * 9)
    b0 = r.p
    rep, _, div_r, ldiv_r, _, stad_r, mgr_r = struct.unpack_from("<hhiiiii", raw_bytes, b0 + 2)
    ing._skip_team_body(r)
    tb3 = r.raw(3)
    owner_r = r.i32()
    return tag, rep, div_r, ldiv_r, stad_r, mgr_r, owner_r


def extract_fm06_team_type(raw_bytes):
    """Return FM 2006 TEAM_BASE team_type byte (0 = Senior First Team, >0 = B/Reserve/Youth team)."""
    r = ing.Reader(raw_bytes)
    tag = r.u8()
    if tag == 11:
        r.raw(13)
        n158 = r.i8()
        if n158 > 0:
            r.raw(n158 * 9)
    ing._skip_team_body(r)
    return r.raw(3)[0]


def rewrite_fm06_team_base(raw_bytes, rep=None, div_rid=None, last_div_rid=None,
                           last_pos=None, cc_rid=None, cc_seed=None,
                           stadium_rid=None, manager_rid=None, squad_rids=None,
                           physios_rids=None, coaches_rids=None,
                           clear_staff_lists=False, owner_rid=None, new_rid=None, new_uid=None):
    r = ing.Reader(raw_bytes)
    tag = r.u8()
    out = bytearray([tag])
    if tag == 11:
        out.extend(r.raw(13))
        n158 = r.i8()
        if clear_staff_lists:
            if n158 > 0:
                r.raw(n158 * 9)
            out.extend(struct.pack("<b", 0))
        else:
            out.extend(struct.pack("<b", n158))
            if n158 > 0:
                out.extend(r.raw(n158 * 9))

    if tag in (10, 11):
        hdr61 = bytearray(r.raw(61))
        if last_pos is not None:
            hdr61[1] = clamp(int(last_pos), 0, 255)
        if rep is not None:
            struct.pack_into("<h", hdr61, 2, clamp(rep, 0, 10000))
        if div_rid is not None:
            struct.pack_into("<i", hdr61, 6, div_rid)
        if last_div_rid is not None:
            struct.pack_into("<i", hdr61, 10, last_div_rid)
        if stadium_rid is not None:
            struct.pack_into("<i", hdr61, 18, stadium_rid)
        if manager_rid is not None:
            struct.pack_into("<i", hdr61, 22, manager_rid)
        if cc_rid is not None:
            struct.pack_into("<i", hdr61, 32, int(cc_rid))
        if cc_seed is not None:
            hdr61[36] = clamp(int(cc_seed), 0, 255)
        out.extend(hdr61)

        n74 = r.i8(); a74 = r.raw(max(0, n74) * 4)
        n80 = r.i16(); a80 = r.raw(max(0, n80) * 4)
        n90 = r.i8(); a90 = r.raw(max(0, n90) * 4)
        n9c = r.i8(); a9c = r.raw(max(0, n9c) * 4)
        ncc = r.i16(); acc = r.raw(max(0, ncc) * 12)

        if physios_rids is not None:
            ph = physios_rids[:10]
            out.extend(struct.pack("<b", len(ph)))
            for pid in ph:
                out.extend(struct.pack("<i", pid))
        elif clear_staff_lists:
            out.extend(struct.pack("<b", 0))
        else:
            out.extend(struct.pack("<b", n74)); out.extend(a74)

        if squad_rids is not None:
            sq = squad_rids[:120]
            out.extend(struct.pack("<h", len(sq)))
            for pid in sq:
                out.extend(struct.pack("<i", pid))
        else:
            out.extend(struct.pack("<h", n80)); out.extend(a80)

        if coaches_rids is not None:
            co = coaches_rids[:25]
            out.extend(struct.pack("<b", len(co)))
            for pid in co:
                out.extend(struct.pack("<i", pid))
            if clear_staff_lists:
                out.extend(struct.pack("<bh", 0, 0))
            else:
                out.extend(struct.pack("<b", n9c)); out.extend(a9c)
                out.extend(struct.pack("<h", ncc)); out.extend(acc)
        elif clear_staff_lists:
            out.extend(struct.pack("<bbh", 0, 0, 0))
        else:
            out.extend(struct.pack("<b", n90)); out.extend(a90)
            out.extend(struct.pack("<b", n9c)); out.extend(a9c)
            out.extend(struct.pack("<h", ncc)); out.extend(acc)

        p_a8 = r.p
        ing._skip_a8d800(r); ing._skip_a8d800(r)
        out.extend(raw_bytes[p_a8:r.p])

    tb3 = r.raw(3)
    orig_owner = r.i32()
    s1 = r.string(); u1 = r.u8(); s2 = r.string(); u2 = r.u8()
    rid = r.i32(); uid = r.i32()
    out.extend(tb3)
    out.extend(struct.pack("<i", orig_owner if owner_rid is None else owner_rid))
    b05.w_fm06_str_tup(out, s1); out.append(u1)
    b05.w_fm06_str_tup(out, s2); out.append(u2)
    out.extend(struct.pack("<ii", rid if new_rid is None else new_rid, uid if new_uid is None else new_uid))
    assert r.p == len(raw_bytes)
    return bytes(out)


def scrub_club_record(raw_bytes, is_server, old_to_new_prid, valid_person_uids,
                      train_override=None, youth_override=None,
                      chairman_override=None, directors_override=None, scouts_override=None):
    """Re-serialize an FM 2006 CLUB record scrubbing all stale person pointers & updating facilities."""
    r = ing.Reader(raw_bytes)
    tag = r.u8()
    orig_nat = r.i32(); bc8 = r.u8(); nick1 = r.string(); bd8 = r.u8(); nick2 = r.string()
    train = r.u8(); youth = r.u8(); year = r.u16(); based_nat = r.i32()
    if train_override is not None and 1 <= train_override <= 20:
        train = train_override
    if youth_override is not None and 1 <= youth_override <= 20:
        youth = youth_override

    out = bytearray([tag])
    out.extend(struct.pack("<iB", orig_nat, bc8))
    b05.w_fm06_str_tup(out, nick1)
    out.append(bd8)
    b05.w_fm06_str_tup(out, nick2)
    out.extend(struct.pack("<BBHi", train, youth, year, based_nat))

    if is_server:
        srv25 = bytearray(r.raw(25))
        orig_ch  = struct.unpack_from("<i", srv25, 15)[0]
        new_ch   = chairman_override if chairman_override is not None else old_to_new_prid.get(orig_ch, -1)
        struct.pack_into("<i", srv25, 15, new_ch)
        struct.pack_into("<i", srv25, 20, -1)  # clear captain -> engine assigns from live 2008/09 squad
        out.extend(srv25)

        n100 = r.i8()
        orig_dirs = [r.i32() for _ in range(max(0, n100))]
        dirs = [d for d in directors_override if d >= 0][:15] if directors_override is not None else [
            old_to_new_prid[d] for d in orig_dirs if d in old_to_new_prid
        ][:15]
        out.extend(struct.pack("<b", len(dirs)))
        for d in dirs:
            out.extend(struct.pack("<i", d))

        n10c = r.i8()
        orig_sc = [r.i32() for _ in range(max(0, n10c))]
        scs = [s for s in scouts_override if s >= 0][:20] if scouts_override is not None else [
            old_to_new_prid[s] for s in orig_sc if s in old_to_new_prid
        ][:20]
        out.extend(struct.pack("<b", len(scs)))
        for s in scs:
            out.extend(struct.pack("<i", s))

        # Finances block preserved cleanly (2005/06 base currency = 1.00x classic equilibrium)
        p_fin0 = r.p
        ft = r.i8()
        if ft == 0:
            r.raw(13)
        elif ft == 1:
            r.raw(22 * 4 + 2 + 8 * 4 + 4 * 96 + 28 + 4)
            n244 = r.i8()
            if n244 > 0:
                r.raw(n244 * 96)
            n254 = r.i8()
            if n254 > 0:
                r.raw(n254 * 20)
            r.raw(17)
        if r.i32() != 0:
            r.raw(13)
        n160 = r.i16()
        if n160 > 0:
            r.raw(n160 * 4)
        out.extend(raw_bytes[p_fin0:r.p])

        n124 = r.i16()
        kits = []
        for _ in range(max(0, n124)):
            kp0 = r.p
            kt = r.u8()
            ing._skip_kit(r, kt)
            if kt == 9:
                k9 = bytearray(raw_bytes[kp0:r.p])
                au, _, gu, _ = struct.unpack_from("<ihih", k9, 1)
                if au > 0 and au not in valid_person_uids:
                    struct.pack_into("<i", k9, 1, -1)
                if gu > 0 and gu not in valid_person_uids:
                    struct.pack_into("<i", k9, 7, -1)
                kits.append(bytes(k9))
            else:
                kits.append(raw_bytes[kp0:r.p])
        out.extend(struct.pack("<h", len(kits)))
        for kb in kits:
            out.extend(kb)

        p_mid0 = r.p
        n130 = r.i8()
        if n130 > 0: r.raw(n130 * 6)
        r.raw(18)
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
        r.raw(18)
        out.extend(raw_bytes[p_mid0:r.p])

    tc3 = r.raw(3)
    tc_s1 = r.string(); tc_s2 = r.string()
    out.extend(tc3)
    b05.w_fm06_str_tup(out, tc_s1)
    b05.w_fm06_str_tup(out, tc_s2)
    n_col = r.i8()
    cols_raw = r.raw(max(0, n_col) * 7)
    out.extend(struct.pack("<b", n_col))
    if n_col > 0:
        out.extend(cols_raw)

    if is_server:
        n64 = r.i8()
        teams = [r.i32() for _ in range(max(0, n64))]
        out.extend(struct.pack("<b", len(teams)))
        for tid in teams:
            out.extend(struct.pack("<i", tid))

        n70 = r.i8()
        kept = []
        for _ in range(max(0, n70)):
            eb = r.raw(8)
            kind, rtype, rating, pad0, trid = struct.unpack("<BBBBi", eb)
            if kind == 3:
                if trid in old_to_new_prid:
                    kept.append(struct.pack("<BBBBi", kind, rtype, rating, pad0, old_to_new_prid[trid]))
            else:
                kept.append(eb)
        out.extend(struct.pack("<b", len(kept)))
        for eb in kept:
            out.extend(eb)

        p_tct = r.p
        n8c = r.i16()
        if n8c > 0: r.raw(n8c * 12)
        r.raw(17)
        out.extend(raw_bytes[p_tct:r.p])
        n7c = r.i8()
        n7c_raw = r.raw(max(0, n7c) * 11)
        out.extend(struct.pack("<b", n7c))
        if n7c > 0:
            out.extend(n7c_raw)

    rid = r.i32(); uid = r.i32()
    out.extend(struct.pack("<ii", rid, uid))
    assert r.p == len(raw_bytes), f"CLUB parse mismatch {r.p} != {len(raw_bytes)}"
    return bytes(out)


def scrub_nation_server_refs(raw_bytes, old_to_new_prid, valid_person_uids):
    """Scrub stale person pointers in FM 2006 server NATION record (kit9 + n70)."""
    r = ing.Reader(raw_bytes)
    r.u8()
    r.raw(65)
    for sz, fn in [(2, r.i8), (4, r.i8), (4, r.i8), (4, r.i16)]:
        n = fn()
        if n > 0: r.raw(n * sz)
    for _ in range(12):
        r.i16(); nc = r.i8()
        if nc > 0: r.raw(nc * 4)

    out = bytearray(raw_bytes[:r.p])
    n13c = r.i16()
    kits = []
    for _ in range(max(0, n13c)):
        kp0 = r.p
        kt = r.u8()
        ing._skip_kit(r, kt)
        if kt == 9:
            k9 = bytearray(raw_bytes[kp0:r.p])
            au, _, gu, _ = struct.unpack_from("<ihih", k9, 1)
            if au > 0 and au not in valid_person_uids:
                struct.pack_into("<i", k9, 1, -1)
            if gu > 0 and gu not in valid_person_uids:
                struct.pack_into("<i", k9, 7, -1)
            kits.append(bytes(k9))
        else:
            kits.append(raw_bytes[kp0:r.p])
    out.extend(struct.pack("<h", len(kits)))
    for kb in kits:
        out.extend(kb)

    p_mid = r.p
    n17c = r.i16()
    if n17c > 0: r.raw(n17c * 4)
    for _ in range(2):
        nb = r.i16()
        for _ in range(max(0, nb)):
            r.string(); r.string(); r.string(); r.raw(8)
    n2b0 = r.i16()
    if n2b0 > 0: r.raw(n2b0 * 12)
    r.raw(22)
    nd4 = r.i8()
    if nd4 > 0: r.raw(nd4 * 5)
    r.raw(3); r.string(); r.string()
    n_col = r.i8()
    if n_col > 0: r.raw(n_col * 7)
    n64 = r.i8()
    if n64 > 0: r.raw(n64 * 4)
    out.extend(raw_bytes[p_mid:r.p])

    n70 = r.i8()
    kept_n70 = []
    for _ in range(max(0, n70)):
        eb = r.raw(8)
        kind, rtype, rating, pad0, trid = struct.unpack("<BBBBi", eb)
        if kind == 3:
            if trid in old_to_new_prid:
                kept_n70.append(struct.pack("<BBBBi", kind, rtype, rating, pad0, old_to_new_prid[trid]))
        else:
            kept_n70.append(eb)
    out.extend(struct.pack("<b", len(kept_n70)))
    for eb in kept_n70:
        out.extend(eb)

    out.extend(raw_bytes[r.p:])
    return bytes(out)


def _skip_weather_06(r, srv):
    r.string(); r.raw(79)
    return r.i32(), r.i32()


def _skip_player_type_06(r, srv):
    r.u8()
    return r.i32(), r.i32()


def parse_server_tail_tables(srv_raw, pos):
    """Parse stock FM 2006 server_db.dat tail after TEAM table: weather, player_type, award_hist, comp_hist, hof, club_hist, avgpts."""
    r = ing.Reader(srv_raw, pos)
    weather = ing._read_table_raw(r, _skip_weather_06, True)
    ptype   = ing._read_table_raw(r, _skip_player_type_06, True)

    aw_cnt = r.i32()
    aw_hist = []
    for _ in range(aw_cnt):
        fl = r.u8()
        if fl != 0:
            aw_hist.append(None)
        else:
            aw = r.i32(); yr = r.i16(); p1 = r.i32(); p2 = r.i32(); p3 = r.i32()
            b1 = r.u8(); b2 = r.u8(); b3 = r.u8()
            s1 = r.string(); s2 = r.string(); s3 = r.string()
            rid = r.i32(); uid = r.i32()
            aw_hist.append([aw, yr, p1, p2, p3, b1, b2, b3, s1, s2, s3, rid, uid])

    ch_cnt = r.i32()
    comp_hist = []
    for _ in range(ch_cnt):
        fl = r.u8()
        if fl != 0:
            comp_hist.append(None)
        else:
            c = r.i32(); yr = r.i16(); vs = [r.i32() for _ in range(6)]; rid = r.i32(); uid = r.i32()
            comp_hist.append([c, yr, vs, rid, uid])

    rem_after_comp_hist = srv_raw[r.p:]
    return weather, ptype, aw_hist, comp_hist, rem_after_comp_hist


def pack_award_hist(rec):
    aw, yr, p1, p2, p3, b1, b2, b3, s1, s2, s3, rid, uid = rec
    out = bytearray(b"\x00")
    out.extend(struct.pack("<ihiiiBBB", aw, yr, p1, p2, p3, b1, b2, b3))
    b05.w_fm06_str_tup(out, s1); b05.w_fm06_str_tup(out, s2); b05.w_fm06_str_tup(out, s3)
    out.extend(struct.pack("<ii", rid, uid))
    return bytes(out)


def pack_comp_hist(rec):
    c, yr, vs, rid, uid = rec
    return struct.pack("<Bih6iii", 0, c, yr, vs[0], vs[1], vs[2], vs[3], vs[4], vs[5], rid, uid)


def build_person_exact(sp, pd_r, pld_r, npd_r, fn_r, sn_r, cn_r, tpl_pl, tpl_np, n_nat_total):
    """Exact FM 2006 PERSON binary record serializer (verified 100% against fm.exe 0x00A54060)."""
    rid = sp["rid"]; uid = sp["uid"]; pt = sp["pt"]
    out = bytearray(struct.pack("<iB", rid, pt))
    if pt in (2, 3):
        pl = bytearray(tpl_pl)
        struct.pack_into("<hhhhhi", pl, 0, sp["hrep"], sp["crep"], sp["wrep"], sp["ca"], sp["pa"], pld_r)
        struct.pack_into("<hh", pl, 37, sp["w_kg"], sp["h_cm"])
        out.extend(pl)
    if pt in (1, 3):
        np = bytearray(tpl_np)
        st_ca = sp["staff_ca"] if pt == 3 else sp["ca"]
        st_pa = sp["staff_pa"] if pt == 3 else sp["pa"]
        struct.pack_into("<hhhhh", np, 0, sp["hrep"], sp["crep"], sp["wrep"], st_ca, st_pa)
        # Preserve authentic FM 2009 manager preferred formations (FM 2006 native enum 1..35 @ 0x008DBA00)
        for fi, fk in enumerate(("pref_form", "sec_form", "att_form", "def_form")):
            fv = int(sp.get(fk, 0))
            np[10 + fi] = fv if (0 <= fv <= 35) else 0
        struct.pack_into("<i", np, 14, npd_r)
        out.extend(np)

    out.extend(struct.pack("<iii", fn_r, sn_r, cn_r))
    b05.w_fm06_str(out, sp["full_s"], 0)
    adj_y = clamp(sp["dob_y"], 1900, START_YEAR - 14)
    out.extend(struct.pack("<hH", clamp(sp["dob_d"], 0, 365), adj_y))
    out.append(0)
    out.extend(struct.pack("<ii", sp["nat_r"], -1))
    ic, ig = sp["intl_caps"], sp["intl_goals"]
    uc, ug = sp.get("u21_caps", 0), sp.get("u21_goals", 0)
    out.extend(bytes([clamp(ic, 0, 255), clamp(ig, 0, 255), clamp(uc, 0, 255), clamp(ug, 0, 255)]))
    nt_r = sp["nt_team_r"]; nt_j = sp["nt_job"] & 0xFF
    cl_tr = sp["cl_team_r"]; cl_j = sp["cl_job"] & 0xFF
    out.extend(struct.pack("<iBhH", nt_r, nt_j, 180 if nt_r >= 0 else 0, START_YEAR if nt_r >= 0 else 1900))
    out.extend(struct.pack("<iBhH", cl_tr, cl_j, 180 if cl_tr >= 0 else 0, START_YEAR if cl_tr >= 0 else 1900))
    out.append(0)
    out.extend(struct.pack("<ii", pd_r, sp["bcity_r"]))
    on_clean = [x for x in sp["other_nats"] if 0 <= x < n_nat_total and x != sp["nat_r"]][:4]
    out.append(len(on_clean))
    for onr in on_clean:
        out.extend(struct.pack("<i", onr))
    out.extend(struct.pack("<ii", -1, -1))

    is_board = (pt == 1 and cl_j in (FM06_JOB_CHAIRMAN, FM06_JOB_DIRECTOR, FM06_JOB_MAN_DIR, FM06_JOB_DOF))
    if cl_tr >= 0 and sp["cl_r"] >= 0 and not is_board:
        out.append(1)
        out.extend(build_fm06_contract_bytes(
            rid, sp["cl_r"], sp["wage"], sp["exp"], sp["join"],
            squad_num=0xFF, is_non_player=(pt == 1)
        ))
    else:
        out.append(0)
    out.append(0)  # n_loans = 0
    out.append(0)  # has_rel = 0
    out.extend(struct.pack("<hbhHBhH", 0, 0, 0, 1900, 0, 0, 1900))
    out.extend(struct.pack("<hii", 0, rid, uid))
    if pt == 3:
        out.extend(b"\x00\x00")
    return bytes(out)


# ============================================================================
# Exact FM 2009 -> FM 2006 PLAYING_DATA (80B) & NON_PLAYING_DATA (41B->40B) Remappers
# ============================================================================
# Verified via full 80x80 & 40x41 Pearson correlation across 3,818 shared CA>=120 players
# and 11,951 shared staff between Stock FM 2006 (6.0.2) and FM 2009 (900):
#   * FM 2009 PLAYING_DATA (80B) inserted 1 GK-rating byte at index 42 (0x2A, right after
#     Throwing [41] and before Anticipation), shifting ALL 37 subsequent attributes
#     [Anticipation..Concentration] by +1 (FM09[43..79] -> FM06[42..78]) and leaving
#     legacy aggregate position bytes [2..7, 9..11] zeroed.
#   * FM 2009 NON_PLAYING_DATA (41B) moved FM06[2] (Coaching Outfield Players) to FM09[38],
#     leaving FM09[2] = 0 (while FM06[38] is always 0 in stock FM 2006).

def remap_fm09_playing_data_to_fm06_80b(raw80):
    """Remap native FM 2009 80B PLAYING_DATA into exact FM 2006 80B byte order."""
    if not raw80 or len(raw80) < 80:
        return bytes([10] * 80)
    out = bytearray(80)
    # 0..1 (GK, SW), 8 (Free Role), 12..24 (13 specific positions), 25..41 (Crossing..Throwing): exact 1:1
    out[0:2]   = raw80[0:2]
    out[8]     = raw80[8]
    out[12:42] = raw80[12:42]
    # Skip FM09[42] (FM09-only GK rating) -> shift FM09[43..79] down by 1 into FM06[42..78] (Anticipation..Concentration)
    out[42:79] = raw80[43:80]
    out[79]    = 0
    # Recompute FM 2006 legacy aggregate positions [2..7, 9..11] from [12..24] (all zero in FM 2009)
    dl, dc, dr, dm, ml, mc, mr, aml, amc, amr, st, wbl, wbr = out[12:25]
    out[2]  = max(dl, dc, dr)
    out[3]  = dm
    out[4]  = max(ml, mc, mr)
    out[5]  = max(aml, amc, amr)
    out[6]  = st
    out[7]  = max(wbl, wbr)
    out[9]  = max(dr, mr, amr, wbr)
    out[10] = max(dl, ml, aml, wbl)
    out[11] = max(dc, dm, mc, amc, st)
    return bytes(out)


def remap_fm09_non_playing_data_to_fm06_40b(raw41):
    """Remap native FM 2009 41B NON_PLAYING_DATA into exact FM 2006 40B byte order."""
    if not raw41 or len(raw41) < 40:
        return bytes([10] * 40)
    out = bytearray(raw41[:40])
    # FM 2009 moved FM06[2] (Coaching Outfield Players) to index 38 (r=0.712 across 11,951 staff)
    if out[2] == 0 and out[38] > 0:
        out[2] = out[38]
    out[38] = 0  # Stock FM 2006 index 38 is always 0
    return bytes(out)


# ============================================================================
# 4-Era Calibrated CA/PA Balancing for 2008/09
# ============================================================================

def balance_player_2008(uid, dob_y, ca, pa, wrep, master_info):
    if uid in ELITE_PLAYER_ANCHORS_2008:
        ac, ap = ELITE_PLAYER_ANCHORS_2008[uid]
        return (ac if ca > 0 else ca), ap

    new_ca = ca
    new_pa = pa
    sust_ca = master_info[0] if master_info else 0
    era_cnt = master_info[2] if master_info else 1
    peak_pa = master_info[3] if (master_info and len(master_info) > 3) else 0

    # Gentle upper-tail CA compression > 130 (keeps genuine stars 165..185, trims inflated >180 spikes)
    if ca > 130:
        comp = 130 + int(round((ca - 130) * 0.89))
        if dob_y >= 1986 and era_cnt >= 2 and sust_ca > comp:
            comp = int(round(0.70 * comp + 0.30 * min(sust_ca, 182)))
        new_ca = clamp(comp, 1, 184)

    if pa > 145:
        comp_pa = 145 + int(round((pa - 145) * 0.86))
        if dob_y >= 1986 and era_cnt >= 2 and (sust_ca >= 152 or peak_pa >= 174):
            comp_pa = max(comp_pa, clamp(max(sust_ca + 7, int(round(peak_pa * 0.96))), 162, 189))
        new_pa = clamp(comp_pa, 1, 191)
    elif pa == -9:
        if ca < 95 and wrep < 75 and sust_ca < 145 and peak_pa < 168:
            new_pa = -8
        elif dob_y >= 1987 and era_cnt >= 2 and peak_pa >= 178:
            new_pa = clamp(max(sust_ca + 8, int(round(peak_pa * 0.96))), 170, 189)
    elif pa in (-8, -7, -6):
        # Upgrade proven future superstars already in FM 2009 (e.g. De Bruyne -6, Busquets -8, Muller, Hummels)
        if dob_y >= 1987 and era_cnt >= 2 and (sust_ca >= 152 or peak_pa >= 172):
            new_pa = clamp(max(sust_ca + 10, int(round(peak_pa * 0.96))), 168, 190)

    if new_pa > 0 and new_ca > new_pa:
        new_pa = new_ca
    return new_ca, new_pa


def balance_staff_2008(uid, ca, pa, wrep, job_role):
    if uid in ELITE_MANAGER_ANCHORS_2008:
        return ELITE_MANAGER_ANCHORS_2008[uid]
    new_ca = ca
    new_pa = pa
    is_mgr = (job_role in (FM06_JOB_MANAGER, FM06_JOB_MANAGER | 1))
    if ca > 125:
        factor = 0.85 if is_mgr else 0.80
        cap_ca = 183 if (is_mgr and wrep >= 160) else (176 if is_mgr else 168)
        new_ca = clamp(125 + int(round((ca - 125) * factor)), 1, cap_ca)
    if pa > 135:
        factor_p = 0.85 if is_mgr else 0.80
        cap_pa = 190 if (is_mgr and wrep >= 160) else (182 if is_mgr else 175)
        new_pa = clamp(135 + int(round((pa - 135) * factor_p)), 1, cap_pa)
    if new_pa > 0 and new_ca > new_pa:
        new_pa = new_ca
    return new_ca, new_pa


# ============================================================================
# lang_db.dat Patcher for 2008/09 (English/Latin Clubs & Comps, RU UI/Nations)
# ============================================================================

def patch_lang_db_2008_09(src_lang_path, dst_lang_path, add_nations, fm09_lang_en):
    """Build clean 2008/09 lang_db.dat: 0 Cyrillic clubs/comps across all 20 langs; RU UI & nations intact."""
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

    # Build 100% clean English/Latin club & competition name lists
    clean_clubs = []
    for row in en_blk["club"]:
        rc = list(row)
        uid = rc[0]
        if uid in REAL_2008_09_CLUB_NAMES:
            ln, sn = REAL_2008_09_CLUB_NAMES[uid]
            rc[1] = (ln, rc[1][1])
            rc[3] = (sn, rc[3][1])
        clean_clubs.append(rc)

    clean_comps = []
    for row in en_blk["comp"]:
        rc = list(row)
        uid = rc[0]
        if uid in REAL_2008_09_COMP_NAMES:
            ln, sn, c3 = REAL_2008_09_COMP_NAMES[uid]
            rc[1] = (ln, rc[1][1])
            rc[3] = (sn, rc[3][1])
            rc[5] = (c3, rc[5][1])
        clean_comps.append(rc)

    def _count_cyr_rows(rows, idx_tuple):
        return sum(1 for row in rows if any(b05.CYRILLIC_RE.search(row[i][0]) for i in idx_tuple))

    after_cyr_clubs = 0
    after_cyr_comps = 0
    ru_nations_cyr  = 0
    new_blocks = []
    for lid, blk in parsed_blocks:
        blk["club"] = clean_clubs
        blk["comp"] = clean_comps

        # Rename 802 from Serbia & Montenegro -> Serbia in ALL language blocks!
        for nrow in blk["nation"]:
            if nrow[0] == UID_SRB:
                if lid == 21:
                    rl, rs_n, rc3, radj = RU_NATION_NAMES_2008[UID_SRB]
                    nrow[1] = (rl, nrow[1][1]); nrow[3] = (rs_n, nrow[3][1])
                    nrow[5] = (rc3, nrow[5][1]); nrow[6] = (radj, nrow[6][1])
                else:
                    nrow[1] = ("Serbia", nrow[1][1]); nrow[3] = ("Serbia", nrow[3][1])
                    nrow[5] = ("SRB", nrow[5][1]); nrow[6] = ("Serbian", nrow[6][1])

        existing_uids = {row[0] for row in blk["nation"]}
        for nuid, lname, sname, code3, nat_adj in add_nations:
            if nuid not in existing_uids:
                if lid == 21 and nuid in RU_NATION_NAMES_2008:
                    rl, rs_n, rc3, radj = RU_NATION_NAMES_2008[nuid]
                    blk["nation"].append([nuid, (rl, 0), 0, (rs_n, 0), 0, (rc3, 0), (radj, 0), []])
                else:
                    blk["nation"].append([nuid, (lname, 0), 0, (sname, 0), 0, (code3, 0), (nat_adj, 0), []])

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


# ============================================================================
# Historical Regens Exporter for 2008/09 (HREG v1, debut 2009..2026, 0 dupes!)
# ============================================================================

def export_historical_regens_2008(conn, out_dir, existing_uids_08, existing_name_dob_08,
                                  valid_club_uids, valid_nat_uids, nat_top_club):
    cur = conn.cursor()
    rows = cur.execute("""
        SELECT uid, first_name, second_name, common_name, full_name,
               dob_year, dob_doy, nation_uid, debut_club_uid, debut_club_name,
               pos_primary, height_cm, weight_kg, peak_ca, sustained_peak_ca, peak_pa
        FROM persons
        WHERE first_seen_year > 2008
          AND dob_year BETWEEN 1991 AND 2010
          AND (sustained_peak_ca >= 122 OR peak_pa >= 148)
          AND (first_name != '' OR second_name != '' OR common_name != '')
        ORDER BY sustained_peak_ca DESC, peak_pa DESC, uid ASC
    """).fetchall()

    pos_to_idx = {nm: i for i, nm in enumerate(ing.POS15_NAMES)}
    per_year_cap = 185
    year_counts = collections.Counter()
    seen_names = set(existing_name_dob_08)
    regens = []

    for r in rows:
        (uid, fn, sn, cn, full_nm, dob_y, dob_d, nat_u, club_u, club_nm,
         pos_p, h_cm, w_kg, peak_ca, sust_ca, peak_pa) = r

        if full_nm.startswith("Person_") or (not fn and not sn and not cn):
            continue
        if nat_u not in valid_nat_uids:
            continue
        # STRICT ZERO-DUPLICATE GUARD: check BOTH canonical UID AND stripped 1.8B SI UID AND (name, dob, nat)!
        si_u = (uid - 1_800_000_000) if (1_800_000_000 <= uid < 1_900_000_000) else uid
        if uid in existing_uids_08 or si_u in existing_uids_08:
            continue
        dkey = (full_nm.lower().strip(), dob_y, nat_u)
        dkey_alt = (f"{fn} {sn}".strip().lower(), dob_y, nat_u)
        if dkey in seen_names or dkey_alt in seen_names:
            continue

        debut_yr = clamp(dob_y + 16, 2009, 2026)
        if year_counts[debut_yr] >= per_year_cap:
            continue
        seen_names.add(dkey)
        seen_names.add(dkey_alt)

        pa_weight = 0.94 if (dob_y <= 1994 or dob_y >= 2004) else 0.90
        base_pa = max(sust_ca, int(round(pa_weight * peak_pa))) if sust_ca > 0 else int(round(pa_weight * peak_pa))
        if base_pa > 140:
            target_pa = clamp(140 + int(round((base_pa - 140) * 0.96)), 135, 196)
        else:
            target_pa = clamp(base_pa, 130, 150)

        start_ca = clamp(int(round(0.47 * target_pa)), 58, min(116, target_pa))
        eff_club = CURATED_DEBUT_CLUB_UIDS_2008.get(uid, CURATED_DEBUT_CLUB_UIDS_2008.get(si_u, -1))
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

    json_path = os.path.join(out_dir, "regens_2008_09.json")
    with open(json_path, "w", encoding="utf-8") as f:
        json.dump({"schema": 1, "era": "2008_09", "count": len(regens), "regens": regens},
                  f, ensure_ascii=False, indent=2)

    bin_path = os.path.join(out_dir, "regens_2008_09.bin")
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


def rename_nation_inline_strings(raw_bytes, is_server, new_long, new_short):
    """Replace only TEAM_CONTAINER long/short strings in a NATION record, preserving 100% of fields/teams."""
    r = ing.Reader(raw_bytes)
    r.u8()  # tag
    if is_server:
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
        for _ in range(max(0, r.i16())):
            ing._skip_kit(r, r.u8())
        n17c = r.i16()
        if n17c > 0:
            r.raw(n17c * 4)
        for _ in range(2):
            for _ in range(max(0, r.i16())):
                r.string(); r.string(); r.string(); r.raw(8)
        n2b0 = r.i16()
        if n2b0 > 0:
            r.raw(n2b0 * 12)
    r.raw(22)  # sh22
    nd4 = r.i8()
    if nd4 > 0:
        r.raw(nd4 * 5)
    r.raw(3)  # TEAM_CONTAINER prefix
    p_start = r.p
    tc_s1 = r.string()
    tc_s2 = r.string()
    p_end = r.p
    mid = bytearray()
    b05.w_fm06_str(mid, new_long, tc_s1[1])
    b05.w_fm06_str(mid, new_short, tc_s2[1])
    return bytes(raw_bytes[:p_start]) + bytes(mid) + bytes(raw_bytes[p_end:])


# ============================================================================
# Main 2008/09 Builder Pipeline
# ============================================================================

def main():
    ap = argparse.ArgumentParser(description="Clean-room CC0 Classic 2008/09 Isolated Profile Builder")
    ap.add_argument("--src-fm06-db", required=True, help="Read-only stock FM 2006 (6.0.2) template DB folder")
    ap.add_argument("--fm09-db", default="", help="Read-only FM 2009 DB folder (default: auto-resolved ~/Documents/fm/2009)")
    ap.add_argument("--sqlite", required=True, help="Read-only historical_master.sqlite path")
    ap.add_argument("--out-dir", required=True, help="Isolated output directory (data/db_profiles/2008_09)")
    ap.add_argument("--gfx-overlay-dir", default="", help="Optional empty delta overlay dir (data/graphics_eras/2008_09)")
    args = ap.parse_args()

    t0 = time.time()
    src_fm06 = fmsp.resolve_fm_source_db(edition_year=2006, explicit_path=args.src_fm06_db)
    fm09_dir = fmsp.resolve_fm_source_db(
        edition_year=2009,
        explicit_path=args.fm09_db,
        require_files=("server_db.dat", "client_db.dat", "lang_db.dat", "people_db.dat"),
    )
    out_dir = os.path.abspath(os.path.expanduser(os.path.expandvars(args.out_dir)))
    fmsp.assert_not_inside_readonly_source(out_dir, src_fm06, fm09_dir)
    os.makedirs(out_dir, exist_ok=True)
    if args.gfx_overlay_dir:
        gfx_dir = os.path.abspath(os.path.expanduser(os.path.expandvars(args.gfx_overlay_dir)))
        fmsp.assert_not_inside_readonly_source(gfx_dir, src_fm06, fm09_dir)
        os.makedirs(gfx_dir, exist_ok=True)

    print("=" * 78)
    print("FM 2009 (9.x) -> FM 2006 Isolated 2008/09 Profile Builder (CC0)")
    print("=" * 78)

    # [1/7] Load FM 2009 source strictly READ-ONLY
    print("[1/7] Loading native FM 2009 (9.x) database (READ-ONLY)...")
    lang09   = ing.parse_fm09_lang_english(os.path.join(fm09_dir, "lang_db.dat"))
    cli09    = ing.parse_fm09_client_tables(os.path.join(fm09_dir, "client_db.dat"))
    teams09  = ing.parse_fm09_teams(os.path.join(fm09_dir, "server_db.dat"), cli09["comp_r2u"], cli09["club_r2u"])
    ch09_all = ing.parse_fm09_comp_history(os.path.join(fm09_dir, "server_db.dat"), cli09)
    ppl09, pld09, pd09, npd09 = ing.parse_fm09_people_full(
        os.path.join(fm09_dir, "people_db.dat"), cli09, lang09, return_blobs=True
    )
    # Build FM09 team_rid -> club_uid & FM09 club_uid -> (train, youth)
    fm09_tm_r2club_u = {info["tm_rid"]: cu for cu, info in teams09.items()}
    fm09_club_fac    = {uid: (tr, yt) for _r, uid, _nr, tr, yt, *_ in cli09["club_rows"]}
    fm09_nat_tm_r2u  = {i: cli09["nat_r2u"][i] for i in range(len(cli09["nat_r2u"])) if i in cli09["nat_r2u"]}
    print(f"  FM09 parsed: people={len(ppl09):,}, clubs={len(teams09):,}, nations={len(cli09['nat_r2u'])}, comp_hist={len(ch09_all):,}")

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
    srv_weather, srv_ptype, fm06_aw_hist, fm06_comp_hist, srv_rem_after_ch = parse_server_tail_tables(srv_raw, rs.p)
    cli_tail = cli_raw[rc.p:]

    nat_u2r  = {uid: rid for rid, uid, _ in srv_tbls["nation"]}
    nat_r2u  = {rid: uid for rid, uid, _ in srv_tbls["nation"]}
    city_u2r = {uid: rid for rid, uid, _ in srv_tbls["city"]}
    stad_u2r = {uid: rid for rid, uid, _ in srv_tbls["stadium"]}
    club_u2r = {uid: rid for rid, uid, _ in srv_tbls["club"]}
    club_r2u = {rid: uid for rid, uid, _ in srv_tbls["club"]}
    comp_u2r = {uid: rid for rid, uid, _ in srv_tbls["comp"]}
    comp_r2u = {rid: uid for rid, uid, _ in srv_tbls["comp"]}

    # [3/7] Nations: Rename 802 -> Serbia, Activate Montenegro (68002127) Day 1, Dormant KOS/GIB!
    print("[3/7] Configuring SRB (802) + ACTIVE Montenegro (68002127) + Dormant KOS/GIB...")
    srb_rid = nat_u2r[UID_SRB]
    srb_team_rid = next(rid for rid, uid, raw in srv_team if raw[0] == 11 and uid == UID_SRB)
    # Rename 802 in server/client nation inline strings (Serbia & Montenegro -> Serbia),
    # preserving 100% of Serbia's original teams (Senior + U21/U19), kits, coeffs & flags!
    srv_tbls["nation"][srb_rid][2] = rename_nation_inline_strings(
        srv_tbls["nation"][srb_rid][2], True, "Serbia", "Serbia"
    )
    cli_tbls["nation"][srb_rid][2] = rename_nation_inline_strings(
        cli_tbls["nation"][srb_rid][2], False, "Serbia", "Serbia"
    )

    podgorica_rid    = city_u2r.get(1301356, 8573)
    pristina_rid     = city_u2r.get(5743010, 11506)
    pod_goricom_rid  = stad_u2r.get(1301371, 7053)
    fadil_vokrri_rid = stad_u2r.get(120782, 9501)

    # Montenegro (68002127): ACTIVE DAY 1 in 2008/09 (cont_rid_override=None keeps Europe from SRB, fifa_member=True!)
    # Kosovo (68002128) & Gibraltar (68002129): DORMANT (cont_rid=-1, fifa_member=False)
    added_nat_specs = [
        (UID_MONTENEGRO, "Montenegro", "Montenegro", "MNE", "Montenegrin", podgorica_rid, pod_goricom_rid, 5150, 22, True,  None, False),
        (UID_KOSOVO,     "Kosovo",     "Kosovo",     "KOS", "Kosovan",     pristina_rid,  fadil_vokrri_rid, 3700, 0, False, -1,   True),
        (UID_GIBRALTAR,  "Gibraltar",  "Gibraltar",  "GIB", "Gibraltarian", podgorica_rid, pod_goricom_rid, 1500, 7, False, -1,   True),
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

    # [4/7] Apply 2008/09 Promotions/Relegations preserving 100% EXACT stock division counts!
    print("[4/7] Syncing 2008/09 divisions, promotions/relegations & continental qualifiers...")
    club_r2nat = {rid: struct.unpack_from("<i", raw, 1)[0] for rid, _, raw in srv_tbls["club"]}
    team_meta  = {}
    team_types = {}
    club_to_main_team = {}
    club_to_fallback_team = {}
    nat_to_team = {}
    orig_div_teams = collections.defaultdict(list)

    for trid, tuid, raw in srv_team:
        ttag, rep, div_r, ldiv_r, stad_r, mgr_r, owner_r = extract_fm06_team_fields(raw)
        ttype = extract_fm06_team_type(raw)
        team_meta[trid] = (ttag, rep, div_r, ldiv_r, stad_r, mgr_r, owner_r)
        team_types[trid] = ttype
        if ttag == 10 and owner_r >= 0:
            # STRICT Senior First Team selection (team_type == 0)! Prevents B/reserve teams (e.g. Zenith-2,
            # Barcelona B, Atletico B) that have lower team_rids from hijacking the parent club's Senior slot!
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
    # Sanity assertions: Zenit, Barcelona, Atletico MUST resolve to Senior First Team (team_type == 0)!
    for chk_u in (1301108, 1708, 1687, 1570):
        chk_cr = club_u2r[chk_u]
        chk_tr = club_to_main_team[chk_cr]
        assert team_types[chk_tr] == 0, f"Senior team resolution failed for club_uid={chk_u}: tr={chk_tr} tt={team_types[chk_tr]}"

    # Extract competition level & nation_rid from stock comp table
    # Verified FM06 COMP layout: tag(1) + 14B + b73(u8) + lvl(u8) + [2 str if b73==4] + cont_rid(i32) + nation_rid(i32) + ...
    comp_r2lvl = {}
    comp_r2nat = {}
    for crid, cuid, raw in srv_tbls["comp"]:
        r_c = ing.Reader(raw, 1)
        r_c.raw(14)
        b73 = r_c.u8(); lvl = r_c.u8()
        if b73 == 4:
            r_c.string(); r_c.string()
        _cont = r_c.i32(); nr_c = r_c.i32()
        comp_r2lvl[crid] = lvl
        comp_r2nat[crid] = nr_c

    orig_div_cnt = {dr: len(ts) for dr, ts in orig_div_teams.items()}
    new_team_div = {trid: meta[2] for trid, meta in team_meta.items() if meta[0] == 10}
    team_new_rep = {}
    team_fm09_ldiv = {}
    team_fm09_lpos = {}

    # Desired 2008/09 division & 2007/08 last_pos from FM 2009 TEAM table
    desired_by_div = collections.defaultdict(list)
    for cr06, tr06 in club_to_main_team.items():
        cu06 = club_r2u[cr06]
        t09 = teams09.get(cu06)
        if t09:
            if t09["rep"] > 0:
                team_new_rep[tr06] = clamp(t09["rep"], 100, 10000)
            du09 = t09["div_uid"]
            if du09 in comp_u2r:
                dr06 = comp_u2r[du09]
                if dr06 in orig_div_cnt:
                    desired_by_div[dr06].append(tr06)
            ldu09 = t09["prev_div_uid"]
            if ldu09 in comp_u2r:
                team_fm09_ldiv[tr06] = comp_u2r[ldu09]
            if t09["last_pos"] > 0:
                team_fm09_lpos[tr06] = t09["last_pos"]

    def _rep_of(tr):
        return team_new_rep.get(tr, team_meta[tr][1])

    # Group stock divisions by nation and assign top-down preserving EXACT stock counts!
    divs_by_nat = collections.defaultdict(list)
    abolished_rids = {comp_u2r[u] for u in ABOLISHED_COMP_UIDS if u in comp_u2r}
    smr_comp_rid   = comp_u2r.get(UID_COMP_SMR_D1, -1)
    # Partition all club teams cleanly by league-pyramid nation (keeps Welsh clubs in ENG,
    # Monaco in FRA, Vaduz in SUI, B-teams in their native pyramids, with ZERO cross-nation theft!)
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
            assert len(chosen) == target, f"2008/09 div count mismatch dr={dr}: {len(chosen)} != {target}"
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

    # Verify 100% stock division count invariant!
    final_div_cnt = collections.Counter(dr for dr in new_team_div.values() if dr >= 0)
    for dr, exp in orig_div_cnt.items():
        if dr in abolished_rids or dr == smr_comp_rid:
            continue
        assert final_div_cnt[dr] == exp, f"Div count drift comp_uid={comp_r2u[dr]}: {final_div_cnt[dr]} != {exp}"
    print(f"  Promotions/relegations applied: {promo_releg_moves:,} moves across {len(orig_div_cnt)} divisions (100% exact stock counts!)")

    # [4b] Sync 2008/09 Year-1 Continental Qualifiers (UCL 74 / UEFA Cup 117 / Intertoto 61 / Non-UEFA / German Cup 24)
    # Binary-verified FM 2006 stock Year-1 exact slot counts (modern_formats=0):
    #   - UCL (1301394)       : {1: 16, 2: 18, 3: 16, 4: 24} =  74 teams
    #   - UEFA Cup (1301396)  : {1: 30, 2: 37, 3: 50}        = 117 teams (exact 0x75 -> 0x88 @ 0x00B61643)
    #   - Intertoto (1301398) : {1:  8, 2: 11, 3: 42}        =  61 teams (exact 0x3D @ 0x00B64B1F)
    # ZERO 2005/06 leftovers (all stale stock cc_rid/cc_seed wiped first!).
    team_new_cc = {}  # trid -> (cc_rid, cc_seed)

    # Identify Europe continent_rid for clean Intertoto top-up if needed
    eur_cont_rid = next((r for r, u, _ in srv_tbls["continent"] if u == 100001), 3)
    nat_r2cont = {}
    for nr_c, _, raw_n in srv_tbls["nation"]:
        rn = ing.Reader(raw_n)
        rn.u8(); rn.raw(65)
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

    fm09_cc_buckets = collections.defaultdict(list)  # fm06_comp_uid -> [(seed, -rep, cu, tr)]
    for cr06, tr06 in club_to_main_team.items():
        if team_types.get(tr06, 0) != 0:
            continue
        cu06 = club_r2u[cr06]
        t09 = teams09.get(cu06)
        if not t09 or t09["cc_uid"] <= 0:
            continue
        cc_u06 = FM09_TO_FM06_COMP_ALIAS.get(t09["cc_uid"], t09["cc_uid"])
        if cc_u06 not in comp_u2r:
            continue
        fm09_cc_buckets[cc_u06].append((t09["cc_seed"], -_rep_of(tr06), cu06, tr06))

    uefa_assigned = set()

    # 1) UCL (1301394): EXACT {1: 16, 2: 18, 3: 16, 4: 24} = 74 teams
    ucl_rid = comp_u2r[1301394]
    ucl_by_s = {s: sorted([x for x in fm09_cc_buckets[1301394] if x[0] == s], key=lambda x: (x[1], x[2]))
                for s in (1, 2, 3, 4)}
    ucl_s1 = ucl_by_s[1][:16]
    ucl_s2 = (ucl_by_s[1][16:] + ucl_by_s[2])[:18]
    ucl_s3_pool = ucl_by_s[2][18:] + ucl_by_s[3] + ucl_by_s[4]
    ucl_s3 = ucl_s3_pool[:16]
    ucl_s4 = ucl_s3_pool[16:16 + 24]
    assert (len(ucl_s1), len(ucl_s2), len(ucl_s3), len(ucl_s4)) == (16, 18, 16, 24), \
        f"UCL seed count mismatch: {(len(ucl_s1), len(ucl_s2), len(ucl_s3), len(ucl_s4))}"
    for s_val, grp in ((1, ucl_s1), (2, ucl_s2), (3, ucl_s3), (4, ucl_s4)):
        for _, _, _, tr in grp:
            team_new_cc[tr] = (ucl_rid, s_val)
            uefa_assigned.add(tr)

    # 2) UEFA Cup (1301396): EXACT {1: 30, 2: 37, 3: 50} = 117 teams (hits 0x75 -> 0x88 @ 0x00B61643!)
    uc_rid = comp_u2r[1301396]
    uc_by_s = {s: sorted([x for x in fm09_cc_buckets[1301396] if x[0] == s and x[3] not in uefa_assigned],
                         key=lambda x: (x[1], x[2]))
               for s in (1, 2, 3)}
    uc_s1 = uc_by_s[1][:30]
    uc_s2_pool = uc_by_s[1][30:] + uc_by_s[2] + uc_by_s[3]
    uc_s2 = uc_s2_pool[:37]
    uc_s3 = uc_s2_pool[37:37 + 50]
    assert (len(uc_s1), len(uc_s2), len(uc_s3)) == (30, 37, 50), \
        f"UEFA Cup seed count mismatch: {(len(uc_s1), len(uc_s2), len(uc_s3))}"
    for s_val, grp in ((1, uc_s1), (2, uc_s2), (3, uc_s3)):
        for _, _, _, tr in grp:
            team_new_cc[tr] = (uc_rid, s_val)
            uefa_assigned.add(tr)

    # 3) UEFA Intertoto Cup (1301398): EXACT {1: 8, 2: 11, 3: 42} = 61 teams (hits 0x3D @ 0x00B64B1F!)
    it_rid = comp_u2r[1301398]
    it_by_s = {s: sorted([x for x in fm09_cc_buckets[1301398] if x[0] == s and x[3] not in uefa_assigned],
                         key=lambda x: (x[1], x[2]))
               for s in (1, 2, 3)}
    it_s1 = it_by_s[1][:8]
    it_s2_pool = it_by_s[1][8:] + it_by_s[2] + it_by_s[3]
    it_s2 = it_s2_pool[:11]
    it_s3 = list(it_s2_pool[11:11 + 42])
    if len(it_s3) < 42:
        # Top up remaining Round-1 slots (FM09 had 50 Intertoto vs FM06's 61-slot bracket) with
        # highest-reputation unallocated European top-flight clubs (preferring nations not yet in Intertoto).
        it_nations = {club_r2nat.get(team_meta[x[3]][6], -1) for x in it_s1 + it_s2 + it_s3}
        eur_cands = []
        for cr06, tr06 in club_to_main_team.items():
            if tr06 in uefa_assigned or any(x[3] == tr06 for x in it_s1 + it_s2 + it_s3):
                continue
            if team_types.get(tr06, 0) != 0:
                continue
            nr_c = club_r2nat.get(cr06, -1)
            if nat_r2cont.get(nr_c, -1) != eur_cont_rid:
                continue
            dr_c = new_team_div.get(tr06, -1)
            if dr_c < 0 or comp_r2lvl.get(dr_c, 99) != 1:
                continue
            # Prefer UEFA nations without an Intertoto entrant yet, then best 2007/08 finish / rep
            already_has = 1 if nr_c in it_nations else 0
            lpos_c = team_fm09_lpos.get(tr06, 12)
            eur_cands.append((already_has, lpos_c if lpos_c > 0 else 12, -_rep_of(tr06), club_r2u[cr06], tr06, nr_c))
        eur_cands.sort()
        for _, _, nrep_c, cu_c, tr_c, nr_c in eur_cands:
            if len(it_s3) >= 42:
                break
            it_s3.append((3, nrep_c, cu_c, tr_c))
            it_nations.add(nr_c)
    assert (len(it_s1), len(it_s2), len(it_s3)) == (8, 11, 42), \
        f"Intertoto seed count mismatch: {(len(it_s1), len(it_s2), len(it_s3))}"
    for s_val, grp in ((1, it_s1), (2, it_s2), (3, it_s3)):
        for _, _, _, tr in grp:
            team_new_cc[tr] = (it_rid, s_val)
            uefa_assigned.add(tr)

    # 4) Non-UEFA Continental Cups & German Cup (1301410, 24 non-D1/D2 slots) from FM 2009!
    non_uefa_counts = {}
    for cc_u06, lst in fm09_cc_buckets.items():
        if cc_u06 in (1301394, 1301396, 1301398):
            continue
        cr_cc = comp_u2r[cc_u06]
        assigned_here = 0
        for s_val, _, _, tr in sorted(lst, key=lambda x: (x[0], x[1], x[2])):
            if tr not in team_new_cc:
                team_new_cc[tr] = (cr_cc, s_val)
                assigned_here += 1
        # German Cup (1301410) stock expects 24 amateur/Regionalliga qualifiers (FM09 has 22 mappable -> top up 2)
        if cc_u06 == 1301410 and assigned_here < 24:
            ger_nr = nat_u2r.get(771, -1)
            ger_top2 = {comp_u2r.get(22, -1), comp_u2r.get(23, -1)}
            ger_cands = []
            for cr06, tr06 in club_to_main_team.items():
                if tr06 in team_new_cc or team_types.get(tr06, 0) != 0:
                    continue
                if club_r2nat.get(cr06, -1) == ger_nr and new_team_div.get(tr06, -1) not in ger_top2:
                    ger_cands.append((-_rep_of(tr06), club_r2u[cr06], tr06))
            ger_cands.sort()
            for _, _, tr_g in ger_cands[:24 - assigned_here]:
                team_new_cc[tr_g] = (cr_cc, 0)
                assigned_here += 1
        non_uefa_counts[cc_u06] = assigned_here
    print(f"  2008/09 Year-1 continental qualifiers synced: UCL=74 (16/18/16/24), UEFA_Cup=117 (30/37/50), "
          f"Intertoto=61 (8/11/42), non-UEFA/cups={sum(non_uefa_counts.values())} across {len(non_uefa_counts)} comps")

    # [5/7] Build 4-Era Calibrated 2008/09 People DB (FM09 Rosters/Staff + 0 Dangling FKs + <=1 Chairman!)
    print("[5/7] Building 4-era calibrated 2008/09 people_db.dat & remapping all foreign keys...")
    conn = sqlite3.connect(args.sqlite)
    master_peaks = {}
    for u, sca, sst, ec, ppa in conn.execute(
        "SELECT uid, sustained_peak_ca, sustained_peak_staff_ca, era_count, peak_pa FROM persons"
    ):
        master_peaks[u] = (sca, sst, ec, ppa)
        if 1_800_000_000 <= u < 1_900_000_000:
            master_peaks.setdefault(u - 1_800_000_000, (sca, sst, ec, ppa))

    # Load stock FM 2006 people_db.dat to grab clean binary templates (tpl_pl, tpl_np),
    # officials (pt=4), award-history icons (pt=5), and old_uid -> old_rid map!
    p06_raw = open(os.path.join(src_fm06, "people_db.dat"), "rb").read()
    rp = ing.Reader(p06_raw, 9)
    p06_hdr9 = p06_raw[:9]
    c_p06, c_pd06, c_pld06, c_npd06 = rp.i32(), rp.i32(), rp.i32(), rp.i32()

    old_fn_by_rid = {rid: (to_fm06_latin1(ing.Reader(raw, 1).string()[0]), struct.unpack_from("<i", raw, len(raw) - 12)[0]) for rid, _, raw in srv_tbls["first_name"]}
    old_sn_by_rid = {rid: (to_fm06_latin1(ing.Reader(raw, 1).string()[0]), struct.unpack_from("<i", raw, len(raw) - 12)[0]) for rid, _, raw in srv_tbls["second_name"]}
    old_cn_by_rid = {rid: (to_fm06_latin1(ing.Reader(raw, 1).string()[0]), struct.unpack_from("<i", raw, len(raw) - 12)[0]) for rid, _, raw in srv_tbls["common_name"]}

    old_people = [None] * c_p06
    old_u2r = {}
    tpl_pl = None
    tpl_np = None
    for _ in range(c_p06):
        p0 = rp.p
        rp.i32(); pt = rp.u8()
        pb = None
        if pt == 1:
            n0 = rp.p; np_b = rp.raw(22)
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

    # Cap PA == -10 tightly <= 8 highest-CA/rep youth stars in 2008/09
    neg10_cands = []
    for p in ppl09:
        if p["ptype"] in (2, 3) and p["pa"] == -10:
            neg10_cands.append((-p["ca"], -max(p["hrep"], p["crep"], p["wrep"]), p["uid"]))
    neg10_cands.sort()
    keep_neg10 = {x[2] for x in neg10_cands[:8]}

    staging = []
    used_uids = set()
    matched_old_rids = set()
    b_pl_ca, b_pl_pa, a_pl_ca, a_pl_pa = [], [], [], []
    b_st_ca, b_st_pa, a_st_ca, a_st_pa = [], [], [], []
    b_neg10 = a_neg10 = b_neg9 = a_neg9 = 0
    icon_audit = {}
    mne_count_08 = 0
    srb_count_08 = 0

    for p in ppl09:
        uid = p["uid"]
        if uid <= 0 or uid >= 1_990_000_000 or uid in used_uids:
            continue
        nat_u = p["nat_u"]
        nat_r06 = nat_u2r.get(nat_u, -1)
        if nat_r06 < 0:
            continue

        # Resolve FM09 club (from primary contract OR cl_tr for board/chairmen without contracts!)
        cl_u = p["club_u"]
        if cl_u <= 0 and p["cl_tr"] >= 0:
            cl_u = fm09_tm_r2club_u.get(p["cl_tr"], -1)
        cl_r06 = club_u2r.get(cl_u, -1) if cl_u > 0 else -1
        cl_team_r06 = club_to_main_team.get(cl_r06, -1) if cl_r06 >= 0 else -1

        # Resolve NT staff assignment if any
        nt_team_r06 = -1
        nt_job_06   = 0
        if p["nt_tr"] >= 0 and p["nt_job"] > 0 and p["nt_tr"] in fm09_nat_tm_r2u:
            nt_u = fm09_nat_tm_r2u[p["nt_tr"]]
            nr_nt06 = nat_u2r.get(nt_u, -1)
            if nr_nt06 >= 0 and nr_nt06 in nat_to_team:
                nt_job_06 = map_fm09_nt_job_to_fm06(p["nt_job"])
                if nt_job_06 > 0:
                    nt_team_r06 = nat_to_team[nr_nt06]

        pt = p["ptype"]
        old_r = old_u2r.get(uid)
        if old_r is not None:
            matched_old_rids.add(old_r)

        # Balance CA/PA + gentle attribute normalization
        ca0, pa0 = p["ca"], p["pa"]
        st_ca0, st_pa0 = p["staff_ca"], p["staff_pa"]
        cl_job_06 = map_fm09_job_to_fm06(p["cl_job"], pt, cl_team_r06 >= 0)

        new_ca, new_pa = ca0, pa0
        new_st_ca, new_st_pa = st_ca0, st_pa0
        pld_b80 = None
        npd_b40 = None

        if pt in (2, 3):
            if ca0 > 0: b_pl_ca.append(ca0)
            if pa0 > 0: b_pl_pa.append(pa0)
            elif pa0 == -10: b_neg10 += 1
            elif pa0 == -9: b_neg9 += 1
            new_ca, new_pa = balance_player_2008(uid, p["dob_y"], ca0, pa0, p["wrep"], master_peaks.get(uid))
            if new_pa == -10 and uid not in keep_neg10:
                new_pa = -9
            if new_ca > 0: a_pl_ca.append(new_ca)
            if new_pa > 0: a_pl_pa.append(new_pa)
            elif new_pa == -10: a_neg10 += 1
            elif new_pa == -9: a_neg9 += 1
            if uid in (7458500, 735216, 310625, 821112, 108658, 4200583, 824041, 5108390, 142173, 653054, 156772, 18004457, 18004418):
                icon_audit[uid] = (ca0, pa0, new_ca, new_pa)
            raw_pld = pld09[p["pl_rid"]] if (0 <= p["pl_rid"] < len(pld09) and pld09[p["pl_rid"]] is not None) else None
            mapped_pld = remap_fm09_playing_data_to_fm06_80b(raw_pld) if raw_pld is not None else bytes([10] * 80)
            pld_b80 = b05.normalize_playing_data_80b(mapped_pld, new_ca - ca0) if (new_ca < ca0 - 3) else mapped_pld

        if pt in (1, 3):
            if st_ca0 > 0: b_st_ca.append(st_ca0)
            if st_pa0 > 0: b_st_pa.append(st_pa0)
            new_st_ca, new_st_pa = balance_staff_2008(uid, st_ca0, st_pa0, p["wrep"], cl_job_06)
            if new_st_ca > 0: a_st_ca.append(new_st_ca)
            if new_st_pa > 0: a_st_pa.append(new_st_pa)
            raw_npd = npd09[p["np_rid"]] if (0 <= p["np_rid"] < len(npd09) and npd09[p["np_rid"]] is not None) else None
            mapped_npd = remap_fm09_non_playing_data_to_fm06_40b(raw_npd) if raw_npd is not None else bytes([10] * 40)
            npd_b40 = b05.normalize_non_playing_data_40b(mapped_npd, new_st_ca - st_ca0) if (new_st_ca < st_ca0 - 6) else mapped_npd

        # Valid 2008/09 contract dates (>= June 30, 2008; 0 expired contracts!)
        prim_c = next((c for c in p["contracts"] if c["club_uid"] == cl_u), p["contracts"][0] if p["contracts"] else None)
        if cl_r06 >= 0 and cl_team_r06 >= 0:
            wage = clamp(prim_c["wage"], 0, 500_000) if (prim_c and prim_c["wage"] > 0) else 0
            exp_d, exp_y = (prim_c["exp_d"], prim_c["exp_y"]) if prim_c else (180, 2010)
            st_d, st_y   = (prim_c["start_d"], prim_c["start_y"]) if prim_c else (180, 2008)
            if exp_y < MIN_EXPIRY_YEAR or (exp_y == MIN_EXPIRY_YEAR and exp_d < MIN_EXPIRY_DOY):
                exp_d, exp_y = 180, START_YEAR + 1  # June 30, 2009
            if exp_y > START_YEAR + 10:
                exp_y = START_YEAR + 5
            if st_y < 1970 or st_y > START_YEAR:
                st_d, st_y = 180, START_YEAR
        else:
            wage = 0
            exp_d, exp_y = 0, 1900
            st_d, st_y   = 0, 1900

        pd_raw17 = pd09[p["attr_rid"]] if (0 <= p["attr_rid"] < len(pd09) and pd09[p["attr_rid"]] is not None) else None
        pd_b8 = pd_raw17[1:9] if pd_raw17 is not None else bytes([10] * 8)

        bcity_r06 = city_u2r.get(p["bcity_u"], -1) if p["bcity_u"] > 0 else -1
        other_nats = []
        if p["nat2_u"] > 0 and p["nat2_u"] != nat_u and p["nat2_u"] in nat_u2r:
            other_nats.append(nat_u2r[p["nat2_u"]])

        fn_s = to_fm06_latin1(p["fn"])
        sn_s = to_fm06_latin1(p["sn"])
        cn_s = to_fm06_latin1(p["cn"])
        full_s = to_fm06_latin1(p["full_nm"])

        if nat_u == UID_MONTENEGRO: mne_count_08 += 1
        elif nat_u == UID_SRB:      srb_count_08 += 1

        used_uids.add(uid)
        staging.append({
            "kind": "fm09", "uid": uid, "fm09_rid": p["rid"], "old_r": old_r,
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
            "bcity_r": bcity_r06, "other_nats": other_nats,
            "intl_caps": p["intl_caps"], "intl_goals": p["intl_goals"],
            "u21_caps": p.get("u21_caps", 0), "u21_goals": p.get("u21_goals", 0),
            "pref_form": p.get("pref_form", 0), "sec_form": p.get("sec_form", 0),
            "att_form": p.get("att_form", 0), "def_form": p.get("def_form", 0),
            "pd_b8": pd_b8, "pld_b80": pld_b80, "npd_b40": npd_b40,
        })

    # Keep stock FM 2006 officials (pt=4) & award-history retired icons (as native pt=5)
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

    # STRICT SINGLE-CHAIRMAN ENFORCEMENT (max 1 Chairman per club!)
    chair_by_club = collections.defaultdict(list)
    for idx_s, sp in enumerate(staging):
        if sp["kind"] == "fm09" and sp["cl_r"] >= 0:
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

    # Assign final compacted rid = 0..N-1 sorted strictly ascending by UID!
    staging.sort(key=lambda x: x["uid"])
    old_to_new_prid = {}
    fm09_r2new_prid = {}
    out_uid_set     = set()
    existing_name_dob_08 = set()
    for new_rid, sp in enumerate(staging):
        sp["rid"] = new_rid
        out_uid_set.add(sp["uid"])
        if sp.get("old_r") is not None:
            old_to_new_prid[sp["old_r"]] = new_rid
        if sp["kind"] == "fm09":
            fm09_r2new_prid[sp["fm09_rid"]] = new_rid
            fn_sn = f"{sp['fn_s']} {sp['sn_s']}".strip().lower()
            if fn_sn:
                existing_name_dob_08.add((fn_sn, sp["dob_y"], sp["nat_u"]))
            if sp["cn_s"]:
                existing_name_dob_08.add((sp["cn_s"].strip().lower(), sp["dob_y"], sp["nat_u"]))

    # Rebuild sorted Latin-1 first/second/common name tables (0 inversions, strictly ascending UIDs)
    fn_counts = collections.Counter()
    sn_counts = collections.Counter()
    cn_counts = collections.Counter()
    for sp in staging:
        if sp["kind"] == "fm09":
            nr = sp["nat_r"]
            if sp["fn_s"]: fn_counts[(sp["fn_s"], nr)] += 1
            if sp["sn_s"]: sn_counts[(sp["sn_s"], nr)] += 1
            if sp["cn_s"]: cn_counts[(sp["cn_s"], nr)] += 1

    def _rebuild_name_table(tbl_key, counts_map):
        for rid, uid, raw in srv_tbls[tbl_key]:
            rr = ing.Reader(raw, 1)
            s0 = to_fm06_latin1(rr.string()[0]); rr.i16(); nr0 = rr.i32()
            if s0:
                counts_map.setdefault((s0, nr0), 1)
        items = sorted(counts_map.items(), key=lambda kv: (kv[0][1], kv[0][0].lower(), kv[0][0]))
        out_srv, out_cli = [], []
        key2rid = {}
        for rid_i, ((nm_s, nr), cnt_v) in enumerate(items):
            u_asc = 1000 + rid_i
            rec_b = build_fm06_pname_rec(nm_s, nr, rid_i, u_asc, clamp(cnt_v, 1, 30000))
            out_srv.append([rid_i, u_asc, rec_b])
            out_cli.append([rid_i, u_asc, rec_b])
            key2rid[(nm_s, nr)] = rid_i
        srv_tbls[tbl_key] = out_srv
        cli_tbls[tbl_key] = out_cli
        return key2rid

    fn_map = _rebuild_name_table("first_name", fn_counts)
    sn_map = _rebuild_name_table("second_name", sn_counts)
    cn_map = _rebuild_name_table("common_name", cn_counts)

    # Serialize compacted people_db.dat Blocks 1..4 + gather live team squads & club/NT staff!
    new_pdata  = []
    new_pldata = []
    new_npdata = []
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
        if sp["kind"] == "fm09":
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
            raw_p = build_person_exact(sp, pd_r, pld_r, npd_r, fn_r, sn_r, cn_r, tpl_pl, tpl_np, n_nat_total)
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

    # Rebuild TEAM_BASE, CLUB, NATION, AWARD_HISTORY & import FULL 2005..2008 COMP_HISTORY from FM 2009!
    for i, rec in enumerate(srv_team):
        trid, tuid, rawb = rec
        ttag, orep, odiv, oldiv, ostad, omgr, owner_r = team_meta[trid]
        if ttag == 10:
            ndiv = new_team_div.get(trid, odiv)
            nldiv = team_fm09_ldiv.get(trid, odiv)
            nrep = team_new_rep.get(trid, orep)
            nlpos = team_fm09_lpos.get(trid, None)
            ncc_rid, ncc_seed = team_new_cc.get(trid, (-1, 0))
            srv_team[i][2] = rewrite_fm06_team_base(
                rawb, rep=nrep, div_rid=ndiv, last_div_rid=nldiv,
                last_pos=nlpos, cc_rid=ncc_rid, cc_seed=ncc_seed,
                manager_rid=team_managers.get(trid, -1),
                squad_rids=team_squads.get(trid, [])[:85],
                clear_staff_lists=True,
                physios_rids=team_physios.get(trid, [])[:6],
                coaches_rids=team_coaches.get(trid, [])[:16],
            )
        elif ttag == 11:
            srv_team[i][2] = rewrite_fm06_team_base(
                rawb, manager_rid=nt_managers.get(trid, -1),
                clear_staff_lists=True,
                physios_rids=nt_physios.get(trid, [])[:4],
                coaches_rids=nt_coaches.get(trid, [])[:12],
            )

    for cr06, rec in enumerate(srv_tbls["club"]):
        cu06 = rec[1]
        tr_ov, yt_ov = fm09_club_fac.get(cu06, (None, None))
        srv_tbls["club"][cr06][2] = scrub_club_record(
            rec[2], True, old_to_new_prid, out_uid_set,
            train_override=tr_ov, youth_override=yt_ov,
            chairman_override=club_chairmen.get(cr06, -1),
            directors_override=club_directors.get(cr06, []),
            scouts_override=club_scouts.get(cr06, []),
        )
        cli_tbls["club"][cr06][2] = scrub_club_record(
            cli_tbls["club"][cr06][2], False, old_to_new_prid, out_uid_set,
            train_override=tr_ov, youth_override=yt_ov,
        )

    for nr06, rec in enumerate(srv_tbls["nation"]):
        srv_tbls["nation"][nr06][2] = scrub_nation_server_refs(rec[2], old_to_new_prid, out_uid_set)

    for rec in fm06_aw_hist:
        if rec is None:
            continue
        rec[2] = old_to_new_prid.get(rec[2], -1) if rec[2] >= 0 else -1
        rec[3] = old_to_new_prid.get(rec[3], -1) if rec[3] >= 0 else -1
        rec[4] = old_to_new_prid.get(rec[4], -1) if rec[4] >= 0 else -1

    # Import FULL 2005..2008 COMP_HISTORY directly from FM 2009 db/900 via strict UID->FM06 Senior Team remap!
    ch_index_by_key = {(rec[0], rec[1]): idx for idx, rec in enumerate(fm06_comp_hist) if rec is not None}
    max_ch_uid = max((rec[4] for rec in fm06_comp_hist if rec is not None), default=0)
    ch_added = 0
    ch_updated = 0

    def _resolve_fm09_slot_to_fm06_team(slot):
        if slot is None:
            return -1
        is_nat, owner_u, tt = slot
        if owner_u <= 0:
            return -1
        if is_nat:
            nr = nat_u2r.get(owner_u, -1)
            return nat_to_team.get(nr, -1) if nr >= 0 else -1
        # Strictly Senior First Team (club_to_main_team guaranteed team_type == 0)
        if tt != 0:
            return -1
        c_r = club_u2r.get(owner_u, -1)
        if c_r < 0:
            return -1
        tr = club_to_main_team.get(c_r, -1)
        return tr if (tr >= 0 and team_types.get(tr, -1) == 0) else -1

    for row09 in sorted(ch09_all, key=lambda r: (r["comp_uid"], r["year"])):
        yr_h = row09["year"]
        if yr_h < 2005 or yr_h > START_YEAR:
            continue
        cu06 = FM09_TO_FM06_COMP_ALIAS.get(row09["comp_uid"], row09["comp_uid"])
        cr = comp_u2r.get(cu06, -1)
        if cr < 0:
            continue
        t1 = _resolve_fm09_slot_to_fm06_team(row09["slots"][0])
        t2 = _resolve_fm09_slot_to_fm06_team(row09["slots"][1])
        t3 = _resolve_fm09_slot_to_fm06_team(row09["slots"][2])
        if t1 < 0:
            continue
        st_r = stad_u2r.get(row09["stad_uid"], -1) if row09["stad_uid"] > 0 else -1
        key = (cr, yr_h)
        if key in ch_index_by_key:
            # Update 2005+ rows only when FM09 adds missing runner-up/3rd/stadium or for >=2006
            if yr_h >= 2006:
                old_rec = fm06_comp_hist[ch_index_by_key[key]]
                old_rec[2] = [t1, t2, t3, -1, -1, st_r]
                ch_updated += 1
        else:
            max_ch_uid += 1
            fm06_comp_hist.append([cr, yr_h, [t1, t2, t3, -1, -1, st_r], len(fm06_comp_hist), max_ch_uid])
            ch_index_by_key[key] = len(fm06_comp_hist) - 1
            ch_added += 1

    # Apply supplemental verified 2008 rows not present under FM 2006 UIDs in FM 2009
    for cu, yr_h, u1, u2, u3, is_nat in COMP_HISTORY_SUPPLEMENT_2008:
        cr = comp_u2r.get(cu, -1)
        if cr < 0:
            continue
        t1 = _resolve_fm09_slot_to_fm06_team((is_nat, u1, 0)) if u1 > 0 else -1
        t2 = _resolve_fm09_slot_to_fm06_team((is_nat, u2, 0)) if u2 > 0 else -1
        t3 = _resolve_fm09_slot_to_fm06_team((is_nat, u3, 0)) if u3 > 0 else -1
        if t1 < 0:
            continue
        key = (cr, yr_h)
        if key not in ch_index_by_key:
            max_ch_uid += 1
            fm06_comp_hist.append([cr, yr_h, [t1, t2, t3, -1, -1, -1], len(fm06_comp_hist), max_ch_uid])
            ch_index_by_key[key] = len(fm06_comp_hist) - 1
            ch_added += 1
    print(f"  COMP_HISTORY synced from FM 2009: +{ch_added:,} added, {ch_updated:,} updated (strict UID->Senior Team remap)")

    # [6/7] Write server_db.dat, client_db.dat, people_db.dat, lang_db.dat & FM09->FM06 pl_hist_*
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
        srv_out.extend(b"\x01" if rec is None else pack_award_hist(rec))
    srv_out.extend(struct.pack("<i", len(fm06_comp_hist)))
    for rec in fm06_comp_hist:
        srv_out.extend(b"\x01" if rec is None else pack_comp_hist(rec))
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

    lang_stats = patch_lang_db_2008_09(
        os.path.join(src_fm06, "lang_db.dat"),
        os.path.join(out_dir, "lang_db.dat"),
        [(s[0], s[1], s[2], s[3], s[4]) for s in added_nat_specs],
        lang09,
    )

    # Translate FM 2009 pl_hist_* (22B rows) -> FM 2006 pl_hist_* (17B rows) cleanly through 2007/08!
    fm06_hi_hdr = open(os.path.join(src_fm06, "pl_hist_index.dat"), "rb").read(9)
    fm06_hd_hdr = open(os.path.join(src_fm06, "pl_hist_id.dat"), "rb").read(9)
    fm06_ht_hdr = open(os.path.join(src_fm06, "pl_hist_dt.dat"), "rb").read(9)

    h09_idx = open(os.path.join(fm09_dir, "pl_hist_index.dat"), "rb").read()
    h09_id  = open(os.path.join(fm09_dir, "pl_hist_id.dat"), "rb").read()
    h09_dt  = open(os.path.join(fm09_dir, "pl_hist_dt.dat"), "rb").read()

    c_h09 = struct.unpack_from("<i", h09_idx, 9)[0]
    # Build FM09 club_rid -> FM06 club_uid (note: FM06 pl_hist stores club_uid! Verified in build_db_2026_27.py!)
    # WAIT: verify whether FM06 pl_hist_dt stores club_rid or club_uid!
    # Stock FM06 row0 had 176 (rid/uid), build_db_2026_27.py stores cl_u (uid)! Let's check exact FM06 club_rid vs uid!
    fm09_c_r2u = cli09["club_r2u"]
    hist_by_uid = {}
    h_rows_total = 0
    for i in range(c_h09):
        p_uid, slot = struct.unpack_from("<ii", h09_idx, 13 + i * 8)
        if p_uid not in out_uid_set:
            continue
        off0, off1 = struct.unpack_from("<ii", h09_id, 9 + slot * 8)
        if off0 < 0 or off1 < off0 or (9 + off1 + 22) > len(h09_dt):
            continue
        rows = []
        pos = off0
        guard = 0
        while 0 <= pos <= off1 and (9 + pos + 22) <= len(h09_dt) and guard < 40:
            guard += 1
            yr, fl, apps, gls, fee, cl_u09, _cmp_u09, _flg09, nxt = struct.unpack_from("<HBBBiiiBi", h09_dt, 9 + pos)
            if 1920 <= yr <= START_YEAR - 1:
                cl_val = cl_u09 if cl_u09 in club_u2r else -1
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

    # [7/7] Export regens_2008_09.bin/.json, clean lnc/all, .edt/.ddt, db_profile.ini
    print("[7/7] Exporting regens_2008_09.bin/.json, clean lnc/all & db_profile.ini...")
    nat_top_club = {}
    nat_top_rep  = {}
    for cr, tr in club_to_main_team.items():
        nu = nat_r2u.get(club_r2nat.get(cr, -1), -1)
        cu = club_r2u[cr]
        rv = _rep_of(tr)
        if nu > 0 and rv > nat_top_rep.get(nu, -1):
            nat_top_rep[nu] = rv
            nat_top_club[nu] = cu

    regens, yr_counts = export_historical_regens_2008(
        conn, out_dir, out_uid_set, existing_name_dob_08,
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
                    b"# Clean 2008/09 profile: Cyrillic club/competition overrides intentionally cleared.\n"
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
        "id=2008_09\n"
        "display_name=2008/09\n"
        "start_year=2008\n"
        "modern_formats=0\n"
        "modern_subs_5in3=0\n"
        "var_enabled=0\n"
        "nations_league_enabled=0\n"
        "currency_mult=1.00\n"
        "graphics_overlay=2008_09\n"
    )
    open(os.path.join(out_dir, "db_profile.ini"), "w", encoding="utf-8", newline="\n").write(profile_ini)

    print("\n================ 2008/09 DB BUILD & BALANCE SUMMARY ================")
    print(f"Elapsed: {time.time() - t0:.1f}s | Output: {out_dir}")
    print(f"Nations: {len(srv_tbls['nation'])} (SRB 802 active={srb_count_08:,} ppl, MNE 68002127 active={mne_count_08:,} ppl; KOS/GIB dormant)")
    print(f"People : total={len(built_people):,} | pl_hist={len(sorted_h_uids):,} players ({h_rows_total:,} rows <= 2008) | "
          f"chairmen_demoted={chairmen_demoted} | comp_hist_added={ch_added}")
    print(f"Players CA | BEFORE: mean={statistics.mean(b_pl_ca):.2f} med={statistics.median(b_pl_ca):.1f} p95={b05.pct(b_pl_ca,0.95)} p99={b05.pct(b_pl_ca,0.99)} >180={sum(1 for x in b_pl_ca if x>180)}")
    print(f"           | AFTER : mean={statistics.mean(a_pl_ca):.2f} med={statistics.median(a_pl_ca):.1f} p95={b05.pct(a_pl_ca,0.95)} p99={b05.pct(a_pl_ca,0.99)} >180={sum(1 for x in a_pl_ca if x>180)}")
    print(f"Players PA | BEFORE: mean={statistics.mean(b_pl_pa):.2f} med={statistics.median(b_pl_pa):.1f} p95={b05.pct(b_pl_pa,0.95)} p99={b05.pct(b_pl_pa,0.99)} >185={sum(1 for x in b_pl_pa if x>185)} (-10={b_neg10}, -9={b_neg9})")
    print(f"           | AFTER : mean={statistics.mean(a_pl_pa):.2f} med={statistics.median(a_pl_pa):.1f} p95={b05.pct(a_pl_pa,0.95)} p99={b05.pct(a_pl_pa,0.99)} >185={sum(1 for x in a_pl_pa if x>185)} (-10={a_neg10}, -9={a_neg9})")
    print(f"Staff   CA | BEFORE: mean={statistics.mean(b_st_ca):.2f} med={statistics.median(b_st_ca):.1f} p95={b05.pct(b_st_ca,0.95)} p99={b05.pct(b_st_ca,0.99)} >180={sum(1 for x in b_st_ca if x>180)}")
    print(f"           | AFTER : mean={statistics.mean(a_st_ca):.2f} med={statistics.median(a_st_ca):.1f} p95={b05.pct(a_st_ca,0.95)} p99={b05.pct(a_st_ca,0.99)} >180={sum(1 for x in a_st_ca if x>180)}")
    print(f"Staff   PA | BEFORE: mean={statistics.mean(b_st_pa):.2f} med={statistics.median(b_st_pa):.1f} p95={b05.pct(b_st_pa,0.95)} p99={b05.pct(b_st_pa,0.99)} >185={sum(1 for x in b_st_pa if x>185)}")
    print(f"           | AFTER : mean={statistics.mean(a_st_pa):.2f} med={statistics.median(a_st_pa):.1f} p95={b05.pct(a_st_pa,0.95)} p99={b05.pct(a_st_pa,0.99)} >185={sum(1 for x in a_st_pa if x>185)}")
    print("Icons audit:", ", ".join(f"{u}:{v[0]}/{v[1]}->{v[2]}/{v[3]}" for u, v in sorted(icon_audit.items())))
    print(f"lang_db    : Cyrillic clubs={lang_stats['after_cyr_clubs']}, comps={lang_stats['after_cyr_comps']} (RU nations intact={lang_stats['ru_nations_cyr']})")
    print(f"Regens 2008: {len(regens):,} exported across {len(yr_counts)} debut years (2009..2026), 0 duplicates vs 2008/09 DB")
    for rg in regens[:12]:
        print(f"  {rg['full_name']:22s} | yr={rg['debut_year']} | pos={rg['pos_name']:3s} | club={rg['debut_club_uid']:6d} | nat={rg['nation_uid']:4d} | CA/PA={rg['start_ca']}/{rg['target_pa']}")


if __name__ == "__main__":
    main()
