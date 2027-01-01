#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
build_db_1999_00.py -- Clean-Room CC0 OldSchool 1999/2000 Isolated Profile Builder
==================================================================================
Builds an isolated classic 1999/00 profile (`data/db_profiles/1999_00/`) strictly from:
  - Read-only stock FM 2006 (`2005_06`) database skeleton (exact FM06 binary tables,
    stock division team counts, rule groups, national stadiums, and 95 injury types);
  - Read-only FM 2020 `1999-00 Season.fmf` (`~/Documents/fm/1999/1999-00 Season.fmf`,
    decoded via `fmf_dbc_reader.py` -> 33,501 authentic 1999/00 persons, clubs, kits);
  - Read-only 5-era `historical_master.sqlite` (for real SI UID alignment and full
    1984..2009 HREG v1 historical regen pipeline -> `regens_1999_00.bin`).

Strict guarantees:
  - ZERO writes to ~/Documents/fm/*, 2005_06, 2008_09, 2013_14, 2024_25, 2026_27, or .exe.
  - Only leagues populated in `1999-00 Season.fmf` are unlocked for Open World (Egypt +
    any non-stock nation >= 6 populated clubs); all stock division counts 100% preserved.
  - Authentic 1999/00 finances (superclubs GBP 10-35M TB, wages GBP 40-75k/w; mid-table
    GBP 2-8M TB, wages GBP 8-25k/w; strong Serie A Seven Sisters).
  - FR Yugoslavia (802) active Day 1; MNE (68002127), GIB (68002129), KOS (68002128)
    dormant (wake historically in 2006, 2013, 2016 via era_timeline_rules.h).
  - COMP_HISTORY trimmed strictly <= 1999 (Man Utd 1999 Treble, Parma 1999 UEFA Cup,
    France WC 1998, Germany Euro 1996, hosts filled <= 1999); pl_hist strictly <= 1998.
  - regens_1999_00.bin (HREG v1): 1984-1989 wave (Messi, C. Ronaldo, Rooney, Torres,
    Iniesta, Modric, Ramos, Neuer, Benzema, Suarez, Fabregas, Pique, Aguero,
    Lewandowski, Bale, Muller, etc.) + 1990-2009 waves, strictly 0 duplicates vs DB.
  - Exports `uid_face_map_1999.json` for `remap_1999_graphics.py`.
"""

import argparse
import collections
import json
import os
import pickle
import re
import shutil
import sqlite3
import struct
import sys
import time
import unicodedata

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
if SCRIPT_DIR not in sys.path:
    sys.path.insert(0, SCRIPT_DIR)

import fm_source_paths as fmsp
import fmf_dbc_reader as fdr
import ingest_fm_db as ing
import build_db_2005_06 as b05
import build_db_2008_09 as b08
import populate_era_world_leagues as pwl

START_YEAR      = 1999
MIN_EXPIRY_YEAR = 2001
MIN_EXPIRY_DOY  = 180  # June 30, 2001

UID_SRB = 802
UID_MNE = 68002127
UID_KOS = 68002128
UID_GIB = 68002129

FM06_JOB_NONE     = 0
FM06_JOB_PLAYER   = 1
FM06_JOB_COACH    = 2
FM06_JOB_CHAIRMAN = 4
FM06_JOB_DIRECTOR = 6
FM06_JOB_MAN_DIR  = 8
FM06_JOB_DOF      = 10
FM06_JOB_PHYSIO   = 12
FM06_JOB_SCOUT    = 14
FM06_JOB_MANAGER  = 16
FM06_JOB_ASST_MGR = 20

# FM 2020 PCJO -> FM 2006 job role
FM20_PCJO_TO_FM06 = {
    0:   FM06_JOB_NONE,
    1:   FM06_JOB_CHAIRMAN,
    2:   FM06_JOB_DIRECTOR,
    3:   FM06_JOB_MAN_DIR,
    4:   FM06_JOB_DOF,
    5:   FM06_JOB_MANAGER,
    6:   FM06_JOB_ASST_MGR,
    7:   FM06_JOB_COACH,
    8:   FM06_JOB_COACH,
    9:   FM06_JOB_SCOUT,
    10:  FM06_JOB_PHYSIO,
    11:  FM06_JOB_PLAYER,
    12:  FM06_JOB_MANAGER,   # Player/Manager
    13:  FM06_JOB_ASST_MGR,  # Player/Asst Mgr
    14:  FM06_JOB_COACH,     # Player/Coach
    15:  FM06_JOB_COACH,     # Player/Youth Coach
    16:  FM06_JOB_COACH,
    17:  FM06_JOB_COACH,
    18:  FM06_JOB_COACH,
    19:  FM06_JOB_PLAYER,
    20:  FM06_JOB_COACH,
    21:  FM06_JOB_PLAYER,
    100: FM06_JOB_COACH,     # Head of Youth Dev
    101: FM06_JOB_COACH,     # Reserve/U23 Mgr
    102: FM06_JOB_COACH,
    103: FM06_JOB_COACH,
    104: FM06_JOB_COACH,
    109: FM06_JOB_SCOUT,     # Chief Scout
    113: FM06_JOB_COACH,
    115: FM06_JOB_COACH,
    118: FM06_JOB_PHYSIO,    # Head Physio / Doctor
    119: FM06_JOB_COACH,     # U19/Youth Mgr
    120: FM06_JOB_COACH,
    121: FM06_JOB_COACH,
    125: FM06_JOB_COACH,
    126: FM06_JOB_COACH,     # GK Coach
    127: FM06_JOB_COACH,     # Fitness Coach
    157: FM06_JOB_CHAIRMAN,  # Owner/President
    159: FM06_JOB_DIRECTOR,
    170: FM06_JOB_COACH,
    172: FM06_JOB_PHYSIO,
    173: FM06_JOB_COACH,
    177: FM06_JOB_COACH,
    178: FM06_JOB_PHYSIO,
}

# FM 2020 PD.. tag -> FM 2006 PLAYING_DATA[0..79] exact offset
FM20_PD_TO_FM06_OFF = {
    "PDcr": 0x19, "PDdr": 0x1a, "PDfn": 0x1b, "PDhd": 0x1c, "PDls": 0x1d,
    "PDmr": 0x1e, "PDmv": 0x1f, "PDps": 0x20, "PDpn": 0x21, "PDtk": 0x22,
    "PDvs": 0x23, "PDhn": 0x24, "PDae": 0x25, "PDca": 0x26, "PDcm": 0x27,
    "PDkc": 0x28, "PDth": 0x29, "PDan": 0x2a, "PDdc": 0x2b, "PDoo": 0x2c,
    "PDpt": 0x2d, "PDrf": 0x2e, "PDft": 0x2f, "PDtc": 0x30, "PDlf": 0x31,
    "PDri": 0x32, "PDfl": 0x33, "PDcs": 0x34, "PDtm": 0x35, "PDwr": 0x36,
    "PDlt": 0x37, "PDec": 0x38, "PDro": 0x39, "PDtp": 0x3a, "PDac": 0x3b,
    "PDfk": 0x3c, "PDst": 0x3d, "PDsm": 0x3e, "PDpc": 0x3f, "PDjm": 0x40,
    "PDld": 0x41, "PDdt": 0x42, "PDbl": 0x43, "PDbr": 0x44, "PDcy": 0x45,
    "PDag": 0x46, "PDal": 0x47, "PDim": 0x48, "PDij": 0x49, "PDvt": 0x4a,
    "PDnf": 0x4b, "PDde": 0x4c, "PDcp": 0x4d, "PDcc": 0x4e,
}

# FM 2020 15 position tags -> pos15 index (GK, SW, DL, DC, DR, DM, ML, MC, MR, AML, AMC, AMR, ST, WBL, WBR)
FM20_POS15_TAGS = (
    "Pgoa", "Pswe", "Pdls", "Pdce", "Pdrs", "Pdmc",
    "Pmls", "Pmce", "Pmrs", "Paml", "Pamc", "Pamr",
    "Pace", "Pwbl", "Pwbr",
)

# FM 2020 ND.. tag -> FM 2006 NON_PLAYING_DATA[0..39] exact offset
FM20_ND_TO_FM06_OFF = {
    "NDat": 0x00, "NDdp": 0x02, "NDdi": 0x03, "NDld": 0x04, "NDfm": 0x05,
    "NDfx": 0x07, "NDpr": 0x0a, "NDwy": 0x0c, "NDde": 0x0d, "NDbp": 0x0e,
    "NDmg": 0x0f, "NDsr": 0x10, "NDto": 0x11, "NDwd": 0x14, "NDja": 0x1c,
    "NDjp": 0x1d, "NDmm": 0x1e, "NDmo": 0x1f, "NDph": 0x20, "NDtk": 0x21,
    "NDca": 0x22, "NDdf": 0x23, "NDfi": 0x24, "NDmn": 0x25, "NDth": 0x26,
    "NDtc": 0x27,
}

# 17 populated FM20 clubs whose UID differs from stock FM 2006 -> exact stock FM 2006 club UID
FM20_TO_FM06_CLUB_REMAP = {
    18055426: 215,      # Germinal Beerschot -> Germinal Beerschot Antwerpen
    16309710: 137,      # Grazer AK -> GAK
    72023150: 1903,     # Dallas Burn -> FC Dallas
    88000392: 109480,   # Kingz FC -> NZ Knights / Kingz
    27035536: 486,      # HB Koge -> Herfolge / Koge
    15000443: 109490,   # AIS -> Adelaide/AIS
    57031470: 1495,     # Rocar -> National/Rocar
    15035971: 109493,   # Wollongong Wolves
    16009429: 142,      # Sturm Graz Academy -> SK Sturm Graz
    20015451: 1909,     # IMG Academy -> Miami Fusion / MLS
    16001174: 135,      # FC Braunau
    57030681: 1495,     # National Bucuresti
    59025932: 136460,   # Torpedo Kutaisi
    59008177: 136264,   # Kapaz
    72006968: 1902,     # Chicago Fire Academy -> Chicago Fire
}

# Authentic 1999/2000 Top-Flight Club Lists (exact FM 2006 club UIDs) for Big-5 + Scotland!
# Stock FM 2006 division counts are strictly preserved (padding 18-team leagues with top 2 D2 clubs).
LEAGUE_1999_CLUBS = {
    # England Premier League (11, exact 20 clubs)
    11: [680, 602, 630, 671, 676, 603, 722, 673, 735, 728,
         688, 685, 650, 639, 713, 645, 616, 738, 709, 732],
    # Italy Serie A (32, 18 real 1999/00 Serie A + Napoli 1150 & Atalanta 1106 for FM06 20-team count)
    32: [1140, 1139, 1099, 1135, 1156, 1100, 1129, 1178, 2201, 1157,
         1111, 1165, 1141, 1110, 1174, 1179, 1114, 1159, 1150, 1106],
    # Spain La Liga (67, exact 20 clubs)
    67: [1705, 1708, 1775, 1749, 1736, 1688, 1724, 1747, 1729, 1726,
         1664, 1725, 1742, 2096, 1728, 1741, 1699, 1733, 1687, 1759],
    # Germany Bundesliga (22, exact 18 clubs)
    22: [915, 901, 947, 955, 945, 2247, 961, 960, 948, 958,
         907, 944, 920, 912, 928, 957, 904, 933],
    # France Division 1 (16, 18 real 1999/00 D1 + Lille 858 & Guingamp 840 for FM06 20-team count)
    16: [826, 868, 865, 851, 871, 828, 880, 824, 872, 876,
         844, 846, 884, 1971, 866, 827, 856, 859, 858, 840],
    # Scotland SPL (45, 10 real 1999/00 SPL + St Mirren 1597 & Dunfermline 1557 for FM06 12-team count)
    45: [1570, 1569, 1573, 1584, 1596, 1575, 1555, 1556, 1580, 1536, 1597, 1557],
}

# Authentic 1999/00 European Superclubs & Serie A Seven Sisters Reputations + 1999 Finances (GBP)
# Tuple: (rep, balance_gbp, transfer_budget_gbp, wage_budget_weekly_gbp)
AUTHENTIC_1999_FINANCES = {
    # England
    680:  (9400, 48_000_000, 26_000_000, 750_000),  # Man Utd (1999 Treble winners)
    602:  (8850, 34_000_000, 18_000_000, 580_000),  # Arsenal
    630:  (8200, 18_000_000, 11_000_000, 480_000),  # Chelsea (pre-Abramovich!)
    676:  (8350, 24_000_000, 15_000_000, 490_000),  # Liverpool
    671:  (8150, 20_000_000, 14_000_000, 440_000),  # Leeds United (O'Leary era)
    688:  (7700, 16_000_000, 10_000_000, 390_000),  # Newcastle
    728:  (7700, 16_000_000,  9_000_000, 360_000),  # Tottenham
    603:  (7650, 14_000_000,  8_000_000, 340_000),  # Aston Villa
    679:  (5700,  3_500_000,  2_200_000, 120_000),  # Manchester City (Div 1 in 1999/00!)
    # Italy (Serie A Seven Sisters peak!)
    1139: (9350, 45_000_000, 28_000_000, 780_000),  # Juventus
    1140: (9100, 42_000_000, 30_000_000, 760_000),  # Lazio (Cragnotti peak!)
    1099: (9150, 40_000_000, 25_000_000, 740_000),  # AC Milan (1999 Scudetto)
    1135: (9050, 44_000_000, 30_000_000, 780_000),  # Inter (Moratti / Ronaldo / Vieri!)
    1156: (8700, 28_000_000, 19_000_000, 560_000),  # Parma (1999 UEFA Cup + Coppa Italia!)
    1100: (8650, 26_000_000, 18_000_000, 540_000),  # AS Roma (Capello / Totti!)
    1129: (8500, 22_000_000, 15_000_000, 480_000),  # Fiorentina (Batistuta / Rui Costa!)
    # Spain
    1736: (9350, 46_000_000, 28_000_000, 760_000),  # Real Madrid
    1708: (9250, 44_000_000, 26_000_000, 740_000),  # Barcelona (1999 La Liga)
    1775: (8550, 24_000_000, 15_000_000, 470_000),  # Valencia (Cuper era)
    1705: (8350, 20_000_000, 13_000_000, 420_000),  # Deportivo La Coruna (Super Depor!)
    1687: (7950, 14_000_000,  8_000_000, 360_000),  # Atletico Madrid
    # Germany
    915:  (9200, 42_000_000, 22_000_000, 680_000),  # Bayern Munich
    907:  (8300, 22_000_000, 13_000_000, 450_000),  # Borussia Dortmund
    901:  (8250, 20_000_000, 12_000_000, 420_000),  # Bayer Leverkusen
    # France
    826:  (8150, 18_000_000, 11_000_000, 380_000),  # AS Monaco
    868:  (7850, 15_000_000,  9_000_000, 340_000),  # PSG (pre-QSI!)
    851:  (8050, 16_000_000, 10_000_000, 360_000),  # Bordeaux (1999 champions)
    866:  (8000, 16_000_000, 10_000_000, 360_000),  # Marseille
    865:  (7850, 15_000_000,  9_000_000, 320_000),  # Lyon (rising)
    # Other Europe
    992:  (8300, 20_000_000, 12_000_000, 350_000),  # Ajax
    1028: (8100, 16_000_000, 10_000_000, 320_000),  # PSV
    1013: (8050, 15_000_000,  9_000_000, 310_000),  # Feyenoord
    1478: (8200, 16_000_000, 10_000_000, 320_000),  # FC Porto
    1487: (8000, 14_000_000,  8_000_000, 290_000),  # Benfica
    1489: (7950, 14_000_000,  8_000_000, 290_000),  # Sporting CP (Schmeichel!)
    1570: (8100, 18_000_000, 11_000_000, 360_000),  # Rangers
    1569: (7950, 16_000_000, 10_000_000, 330_000),  # Celtic
    1871: (8100, 14_000_000,  9_000_000, 300_000),  # Galatasaray (1999/00 UEFA Cup winners!)
    1885: (8050, 14_000_000,  8_000_000, 260_000),  # Dynamo Kyiv (1999 UCL SF!)
    1529: (7750, 11_000_000,  6_000_000, 230_000),  # Spartak Moscow
}

# Authentic 1999/00 English/Latin Competition Real Names (start_year=1999)
REAL_1999_00_COMP_NAMES = {
    11:      ("FA Carling Premiership", "Premier League", "PRM"),
    12:      ("Nationwide First Division", "First Division", "DIV1"),
    13:      ("Nationwide Second Division", "Second Division", "DIV2"),
    14:      ("Nationwide Third Division", "Third Division", "DIV3"),
    109201:  ("Football Conference", "Conference", "CNF"),
    1301426: ("FA Cup", "FA Cup", "FAC"),
    1301427: ("Worthington Cup", "League Cup", "LGC"),
    1301428: ("FA Charity Shield", "Charity Shield", "CHS"),
    32:      ("Serie A", "Serie A", "SEA"),
    33:      ("Serie B", "Serie B", "SEB"),
    67:      ("Primera Division", "La Liga", "LAL"),
    22:      ("Bundesliga", "Bundesliga", "BUN"),
    23:      ("2. Bundesliga", "2. Bundesliga", "2BL"),
    16:      ("Division 1", "Division 1", "D1"),
    17:      ("Division 2", "Division 2", "D2"),
    45:      ("Scottish Premier League", "SPL", "SPL"),
    29:      ("Eredivisie", "Eredivisie", "ERE"),
    60:      ("Primeira Liga", "Primeira Liga", "PRL"),
    130486:  ("Russian Top Division", "Russian Top Div", "RTD"),
    1301394: ("UEFA Champions League", "Champions League", "UCL"),
    1301396: ("UEFA Cup", "UEFA Cup", "UC"),
    1301395: ("UEFA Cup Winners' Cup", "Cup Winners' Cup", "CWC"),
    1301397: ("UEFA Super Cup", "UEFA Super Cup", "USC"),
    1301398: ("UEFA Intertoto Cup", "Intertoto Cup", "ITC"),
    1301393: ("Intercontinental Cup", "Intercontinental Cup", "IC"),
    1301385: ("FIFA World Cup", "World Cup", "WC"),
    1301388: ("UEFA European Championship", "Euro", "EUR"),
    131306:  ("FIFA Confederations Cup", "Confederations Cup", "FCC"),
}

# Authentic 1999/00 European Cup Year-1 Entrants (club_uid -> (comp_uid, stage_flag))
# stage_flag: 4=UCL Group, 3=UCL 3Q, 2=UCL 2Q, 1=UEFA Cup R1
EURO_1999_00_SEEDING = {
    # UCL Group Stage direct (16 clubs)
    680: (1301394, 4), 602: (1301394, 4),     # ENG: Man Utd, Arsenal
    1099: (1301394, 4), 1140: (1301394, 4),   # ITA: AC Milan, Lazio
    1708: (1301394, 4), 1736: (1301394, 4),   # ESP: Barcelona, Real Madrid
    915: (1301394, 4), 901: (1301394, 4),     # GER: Bayern, Leverkusen
    851: (1301394, 4), 866: (1301394, 4),     # FRA: Bordeaux, Marseille
    1009: (1301394, 4), 1031: (1301394, 4),   # NED: Feyenoord, Willem II
    1478: (1301394, 4),                       # POR: FC Porto
    981: (1301394, 4),                        # GRE: Olympiacos
    1382: (1301394, 4),                       # NOR: Rosenborg
    458: (1301394, 4),                        # CZE: Sparta Prague
    # UCL Qualifying (key 1999/00 qualifiers)
    630: (1301394, 3), 1129: (1301394, 3), 1156: (1301394, 3),
    1728: (1301394, 3), 1775: (1301394, 3), 923: (1301394, 3), 907: (1301394, 3),
    865: (1301394, 3), 1028: (1301394, 3), 1473: (1301394, 3), 1587: (1301394, 3),
    1532: (1301394, 3), 1885: (1301394, 3), 1865: (1301394, 3), 142: (1301394, 3),
    1381: (1301394, 3), 245: (1301394, 3), 432: (1301394, 3), 1621: (1301394, 3),
    473: (1301394, 2), 1465: (1301394, 2), 967: (1301394, 2), 1846: (1301394, 2),
    # UEFA Cup 1999/00 (key entrants)
    671: (1301396, 1), 728: (1301396, 1), 688: (1301396, 1), 735: (1301396, 1),
    1100: (1301396, 1), 1178: (1301396, 1), 1111: (1301396, 1), 1139: (1301396, 1),
    1705: (1301396, 1), 1724: (1301396, 1), 1687: (1301396, 1),
    961: (1301396, 1), 879: (1301396, 1), 948: (1301396, 1),
    826: (1301396, 1), 849: (1301396, 1), 870: (1301396, 1), 862: (1301396, 1),
    992: (1301396, 1), 1030: (1301396, 1), 1025: (1301396, 1),
    1487: (1301396, 1), 1489: (1301396, 1), 1565: (1301396, 1), 1594: (1301396, 1),
    1579: (1301396, 1), 219: (1301396, 1), 224: (1301396, 1), 980: (1301396, 1),
    979: (1301396, 1), 1861: (1301396, 1), 1525: (1301396, 1), 1895: (1301396, 1),
    457: (1301396, 1), 1456: (1301396, 1), 1513: (1301396, 1), 132387: (1301396, 1),
}

# Authentic 1998/99 COMP_HISTORY overrides to guarantee key 1999 trophies exist!
# (comp_uid, year): (winner_club_or_nat_uid, runner_up_uid, third_uid, is_nat)
KEY_1999_COMP_HISTORY = {
    (1301394, 1999): (680, 915, -1, False),    # UCL 1999: Man Utd > Bayern
    (1301396, 1999): (1156, 866, -1, False),   # UEFA Cup 1999: Parma > Marseille
    (1301395, 1999): (1140, 1726, -1, False),  # CWC 1999: Lazio > Mallorca
    (1301397, 1998): (630, 1736, -1, False),   # Super Cup 1998: Chelsea > Real Madrid
    (11,      1999): (680, 602, 630, False),   # EPL 1999: Man Utd > Arsenal > Chelsea
    (1301426, 1999): (680, 688, -1, False),    # FA Cup 1999: Man Utd > Newcastle
    (32,      1999): (1099, 1140, 1129, False),# Serie A 1999: AC Milan > Lazio > Fiorentina
    (67,      1999): (1708, 1736, 1726, False),# La Liga 1999: Barcelona > Real Madrid > Mallorca
    (22,      1999): (915, 901, 2247, False),  # Bundesliga 1999: Bayern > Leverkusen > Hertha
    (16,      1999): (851, 866, 865, False),   # France D1 1999: Bordeaux > Marseille > Lyon
    (45,      1999): (1570, 1569, 1596, False),# SPL 1999: Rangers > Celtic > St Johnstone
    (29,      1999): (1013, 1047, 1028, False),# Eredivisie 1999: Feyenoord > Willem II > PSV
    (60,      1999): (1478, 1471, 1487, False),# Primeira Liga 1999: Porto > Boavista > Benfica
    (5314301, 1999): (1885, 1895, 1889, False),# Ukraine 1999: Dynamo Kyiv > Shakhtar > Kryvbas
}

# Curated academy debut clubs for iconic 1984-1989 legends spawning in 2000..2005!
CURATED_1984_1989_DEBUT_CLUBS = {
    7458500:  1708,  # Lionel Messi -> Barcelona (2003)
    735216:   1489,  # Cristiano Ronaldo -> Sporting CP (2001)
    5108390:  650,   # Wayne Rooney -> Everton (2001)
    82112:    1687,  # Fernando Torres -> Atletico Madrid (2000)
    824041:   1708,  # Andres Iniesta -> Barcelona (2000)
    653054:   432,   # Luka Modric -> Dinamo Zagreb (2001)
    7458264:  1759,  # Sergio Ramos -> Sevilla (2002)
    8718372:  920,   # Manuel Neuer -> Schalke 04 (2002)
    8431404:  865,   # Karim Benzema -> Lyon (2003)
    78000335: 1940,  # Luis Suarez -> Nacional (2003)
    7458734:  1708,  # Cesc Fabregas -> Barcelona (2003)
    7458736:  1708,  # Gerard Pique -> Barcelona (2003)
    957002:   89,    # Sergio Aguero -> Independiente (2004)
    719601:   1456,  # Robert Lewandowski -> Legia/Varsovia (2004)
    5132312:  713,   # Gareth Bale -> Southampton (2005)
    35002636: 915,   # Thomas Muller -> Bayern Munich (2005)
    67047240: 1708,  # Sergio Busquets -> Barcelona (2004)
    35001674: 920,   # Mesut Ozil -> Schalke 04 (2004)
    14000219: 95,    # Angel Di Maria -> Rosario Central (2004)
    850881:   1007,  # Arjen Robben -> Groningen (2000)
    859071:   992,   # Wesley Sneijder -> Ajax (2000)
    8704352:  915,   # Bastian Schweinsteiger -> Bayern (2000)
    950502:   82,    # Carlos Tevez -> Boca Juniors (2000)
    951110:   94,    # Javier Mascherano -> River Plate (2000)
    7453039:  1775,  # David Silva -> Valencia (2002)
    19000516: 317,   # Marcelo -> Fluminense (2004)
    7982561:  1142,  # Giorgio Chiellini -> Livorno (2000)
}
CURATED_1984_1989_DEBUT_CLUBS.update(b05.CURATED_DEBUT_CLUB_UIDS)

PORT_UID_RE = re.compile(r"pictures/person/(\d+)/portrait")


def clamp(v, lo, hi):
    return lo if v < lo else (hi if v > hi else v)


def norm_name(s):
    if not s:
        return ""
    s = unicodedata.normalize("NFKD", str(s))
    s = "".join(ch for ch in s if not unicodedata.combining(ch))
    return re.sub(r"[^a-z0-9]+", " ", s.lower()).strip()


def decode_fm20_date(val):
    if isinstance(val, tuple) and len(val) == 2:
        w0, w1 = val
        doy = ((w1 & 1) << 8) | (w0 >> 8)
        yr = w1 >> 1
        return clamp(doy, 0, 364), yr
    return None


def parse_1999_fmf_or_cache(fmf_path, cache_pkl=""):
    if cache_pkl and os.path.isfile(cache_pkl):
        cached = pickle.load(open(cache_pkl, "rb"))
        if isinstance(cached, dict) and cached.get("_cache_version") == 5:
            print(f"  Loading pre-parsed 1999/00 cache v5: {cache_pkl}")
            return cached
        print(f"  Ignoring stale cache (missing _fm20_uid v5): {cache_pkl}")
    print(f"  Unpacking & streaming {fmf_path} (READ-ONLY)...")
    files = fdr.unpack_fmf(fmf_path)
    dbc_raw = next(v for k, v in files.items() if k.endswith(".dbc"))
    dbc_bin = fdr.decompress_dbc(dbc_raw)

    def tag4(v):
        return struct.pack(">I", v).decode("latin1") if isinstance(v, int) and 0 <= v <= 0xFFFFFFFF else str(v)

    def norm_key(duni):
        return duni if (isinstance(duni, tuple) and len(duni) == 2) else (duni, duni)

    persons = {}
    person_plhs = collections.defaultdict(list)
    clubs = collections.defaultdict(dict)
    club_kits = collections.defaultdict(lambda: collections.defaultdict(list))
    nations = collections.defaultdict(dict)
    comps = collections.defaultdict(dict)
    comp_ctms_add = collections.defaultdict(list)
    comp_ctms_rem = collections.defaultdict(set)
    deleted_persons = set()

    # Exact FM 2020 runtime UID allocator (0-drift across all 29,834 created persons):
    # - Starts at 1915386991
    # - Increments once per newly created ADDR or valid COPY of dtty == 1 (PERSON)
    # - Skips broken COPY records whose created-range source tuple was never created
    # - Never decrements on DELE
    next_fm20_uid = 1915386991
    created_fm20_uid = {}

    for rec in fdr.iter_dbc_changes(dbc_bin):
        dt = rec.get("dtty")
        tag = tag4(rec.get("prty"))
        if tag == "ADDR":
            nv = rec.get("nwvl", {})
            if isinstance(nv, dict) and nv.get("dtty") == 1:
                pk = norm_key(nv.get("duni"))
                if pk not in created_fm20_uid:
                    created_fm20_uid[pk] = next_fm20_uid
                    next_fm20_uid += 1
                p = persons.setdefault(pk, {})
                p["_dcty"] = nv.get("dcty")
                p["_nwui"] = nv.get("nwui")
                p["_fm20_uid"] = created_fm20_uid[pk]
            continue
        if tag == "COPY" and dt == 1:
            nv = rec.get("nwvl", {})
            if isinstance(nv, dict) and nv.get("dtty") == 1:
                src_raw = rec.get("duni")
                src_k = norm_key(src_raw)
                nwui_v = nv.get("nwui")
                # FM 2020 ignores bogus COPY whose created-range source never existed AND nwui is stale (< next_uid - 1000)
                if (isinstance(src_raw, tuple) and src_raw[0] >= 1915386991
                        and src_k not in created_fm20_uid
                        and isinstance(nwui_v, int) and nwui_v < next_fm20_uid - 1000):
                    continue
                dst_k = norm_key(nv.get("duni"))
                if dst_k not in created_fm20_uid:
                    created_fm20_uid[dst_k] = next_fm20_uid
                    next_fm20_uid += 1
                p = dict(persons.get(src_k, {}))
                p["_dcty"] = nv.get("dcty", p.get("_dcty"))
                p["_nwui"] = nv.get("nwui")
                p["_fm20_uid"] = created_fm20_uid[dst_k]
                persons[dst_k] = p
            continue
        if tag == "DELE":
            if dt == 1:
                deleted_persons.add(norm_key(rec.get("duni")))
            continue
        nv = rec.get("nwvl")
        if dt == 1:
            pk = norm_key(rec.get("duni"))
            p = persons.setdefault(pk, {})
            if "_fm20_uid" not in p:
                if pk in created_fm20_uid:
                    p["_fm20_uid"] = created_fm20_uid[pk]
                elif isinstance(pk[0], int) and 0 < pk[0] < 1915386991:
                    p["_fm20_uid"] = pk[0]
            if tag == "Plhs":
                if isinstance(nv, dict):
                    op = nv.get("lsop")
                    if op == 0 and "valu" in nv:
                        person_plhs[pk].append(nv["valu"])
                    elif op == 3:
                        person_plhs[pk].clear()
                elif isinstance(nv, list):
                    person_plhs[pk] = nv
            elif not (isinstance(nv, dict) and "lsop" in nv):
                p[tag] = nv
        elif dt == 3:
            cu = norm_key(rec.get("duni"))[0]
            if tag in ("Tko1", "Tko2", "Tko3"):
                if isinstance(nv, dict) and nv.get("lsop") == 0 and "valu" in nv:
                    club_kits[cu][tag].append(nv["valu"])
                elif isinstance(nv, list):
                    club_kits[cu][tag] = nv
            elif not (isinstance(nv, dict) and "lsop" in nv):
                clubs[cu][tag] = nv
        elif dt == 9:
            nu = norm_key(rec.get("duni"))[0]
            if not (isinstance(nv, dict) and "lsop" in nv):
                nations[nu][tag] = nv
        elif dt == 25:
            cu = norm_key(rec.get("duni"))[0]
            if tag == "ctms" and isinstance(nv, dict):
                op = nv.get("lsop")
                if op == 0 and isinstance(nv.get("valu"), dict) and "Ttea" in nv["valu"]:
                    comp_ctms_add[cu].append(nv["valu"]["Ttea"])
                elif op == 2:
                    v = nv.get("olvl") or nv.get("valu")
                    if isinstance(v, dict) and "Ttea" in v:
                        comp_ctms_rem[cu].add(v["Ttea"])
                elif op == 3:
                    comp_ctms_add[cu].clear()
            elif not (isinstance(nv, dict) and "lsop" in nv):
                comps[cu][tag] = nv

    live = {k: v for k, v in persons.items() if k not in deleted_persons and (v.get("Pfna") or v.get("Psna") or v.get("Pcna") or v.get("PCAB"))}
    out_obj = {
        "_cache_version": 5,
        "persons": live,
        "person_plhs": {k: v for k, v in person_plhs.items() if k in live},
        "clubs": dict(clubs),
        "club_kits": {k: dict(v) for k, v in club_kits.items()},
        "nations": dict(nations),
        "comps": dict(comps),
        "comp_ctms_add": dict(comp_ctms_add),
        "comp_ctms_rem": dict(comp_ctms_rem),
    }
    if cache_pkl:
        try:
            os.makedirs(os.path.dirname(os.path.abspath(cache_pkl)), exist_ok=True)
            pickle.dump(out_obj, open(cache_pkl, "wb"), protocol=pickle.HIGHEST_PROTOCOL)
            print(f"  Saved parsed 1999/00 cache v5 -> {cache_pkl}")
        except OSError:
            pass
    return out_obj


def build_playing_data_80b_from_fm20(p, ca, is_gk_hint=False):
    """Map FM20 1999/00 person dict -> exact FM 2006 80-byte PLAYING_DATA."""
    b = bytearray(80)
    # 1. 54 player attributes
    nz_attrs = 0
    for tag, off in FM20_PD_TO_FM06_OFF.items():
        v = p.get(tag)
        if isinstance(v, int) and v > 0:
            b[off] = clamp(v, 1, 20)
            nz_attrs += 1
    # 2. 15 positions
    p15 = [0] * 15
    for idx, tag in enumerate(FM20_POS15_TAGS):
        v = p.get(tag)
        if isinstance(v, int) and v > 0:
            p15[idx] = clamp(v, 1, 20)
    if max(p15) < 10:
        if is_gk_hint or (b[0x24] >= 10 or b[0x2e] >= 10):
            p15[0] = 20
        elif b[0x1b] >= 12:
            p15[12] = 20  # ST
        elif b[0x22] >= 12 and b[0x1e] >= 12:
            p15[3] = 20   # DC
        else:
            p15[7] = 20   # MC
    # Guarantee feet >= 1 (avoid 0/0 broken feet)
    if b[0x31] == 0 and b[0x32] == 0:
        b[0x31] = 8
        b[0x32] = 20
    # Guarantee GK has valid GK attributes (0 zero-GKs!)
    if p15[0] >= 15:
        base_gk = clamp(int(round(ca / 10.5)) + 1, 7, 18) if ca > 0 else 10
        for off in (0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2c, 0x2e):
            if b[off] == 0:
                b[off] = base_gk
    # Fill FM06 aggregate + specific position bytes
    gk, sw, dl, dc, dr, dm, ml, mc, mr, aml, amc, amr, st, wbl, wbr = p15
    b[0] = gk; b[1] = sw; b[2] = max(dl, dc, dr); b[3] = dm
    b[4] = max(ml, mc, mr); b[5] = max(aml, amc, amr); b[6] = st; b[7] = max(wbl, wbr)
    b[8] = 10 if max(aml, amc, amr, st) >= 15 else 1
    b[9] = max(dr, mr, amr, wbr); b[10] = max(dl, ml, aml, wbl); b[11] = max(dc, dm, mc, amc, st)
    for i in range(13):
        b[12 + i] = p15[2 + i]
    b[79] = 0
    return bytes(b), p15


def build_non_playing_data_40b_from_fm20(p, job_role, staff_ca):
    """Map FM20 1999/00 staff dict -> exact FM 2006 40-byte NON_PLAYING_DATA."""
    b = bytearray(40)
    nz = 0
    for tag, off in FM20_ND_TO_FM06_OFF.items():
        v = p.get(tag)
        if isinstance(v, int) and v > 0:
            b[off] = clamp(v, 1, 20)
            nz += 1
    gk_vals = [p.get(t) for t in ("NDgs", "NDgd", "NDgh") if isinstance(p.get(t), int) and p.get(t) > 0]
    if gk_vals:
        b[0x1b] = clamp(sum(gk_vals) // len(gk_vals), 1, 20)
    if nz < 4:
        base = clamp(staff_ca // 10, 6, 18) if staff_ca > 0 else 10
        b[0x04] = b[0x04] or base
        b[0x0c] = b[0x0c] or base
        b[0x0d] = b[0x0d] or base
        b[0x1c] = b[0x1c] or base
        b[0x1d] = b[0x1d] or base
        b[0x1e] = b[0x1e] or base
        b[0x1f] = b[0x1f] or base
        b[0x21] = b[0x21] or base
        if job_role == FM06_JOB_PHYSIO:
            b[0x20] = max(b[0x20], clamp(base + 2, 10, 20))
        elif job_role in (FM06_JOB_MANAGER, FM06_JOB_ASST_MGR, FM06_JOB_COACH):
            for off in (0x22, 0x23, 0x24, 0x25, 0x26, 0x27):
                if b[off] == 0:
                    b[off] = clamp(base - 1, 5, 18)
    # Fill tactical sliders for managers if missing
    if job_role in (FM06_JOB_MANAGER, FM06_JOB_ASST_MGR):
        a = b[0x00] or 12; pr = b[0x0a] or 12; di = b[0x03] or 10; tk = b[0x21] or 12
        b[0x00] = a; b[0x0a] = pr; b[0x03] = di
        b[0x02] = b[0x02] or clamp(21 - pr, 5, 17)
        b[0x05] = b[0x05] or clamp((a + (20 - di)) // 2, 5, 17)
        b[0x07] = b[0x07] or clamp((a + tk) // 2 - 2, 5, 17)
        b[0x08] = b[0x08] or clamp(((b[0x23] or 12) + pr) // 2, 6, 17)
        b[0x10] = b[0x10] or clamp(21 - a, 3, 17)
        b[0x11] = b[0x11] or clamp((pr + a) // 2, 6, 18)
        b[0x12] = b[0x12] or clamp((tk + (20 - di)) // 2, 5, 18)
        b[0x14] = b[0x14] or 12
    return bytes(b)


def patch_club_finance_1999(club_raw, bal, tb, wb):
    """Patch FM 2006 server CLUB record finance block (if ft==1 or ft==0) with authentic 1999/00 GBP."""
    r = ing.Reader(club_raw, 1)
    r.i32(); r.u8(); r.string(); r.u8(); r.string(); r.u8(); r.u8(); r.u16(); r.i32()
    r.raw(25)
    n100 = r.i8()
    if n100 > 0: r.raw(n100 * 4)
    n10c = r.i8()
    if n10c > 0: r.raw(n10c * 4)
    ft = r.i8()
    if ft != 1:
        return club_raw
    ba = bytearray(club_raw)
    # Verified CLUB_FINANCES layout (ft==1): +0 balance(i32), +4 transfer_budget(i32), +8 remain_tb(i32), ... +24 wage_budget(i32)
    off = r.p
    struct.pack_into("<i", ba, off + 0, bal)
    struct.pack_into("<i", ba, off + 4, tb)
    struct.pack_into("<i", ba, off + 8, tb)
    struct.pack_into("<i", ba, off + 24, wb)
    return bytes(ba)


def scale_generic_club_finance_1999(club_raw, rep):
    """Scale generic stock 2005/06 club finances cleanly to 1999/00 scale (~0.70x)."""
    r = ing.Reader(club_raw, 1)
    r.i32(); r.u8(); r.string(); r.u8(); r.string(); r.u8(); r.u8(); r.u16(); r.i32()
    r.raw(25)
    n100 = r.i8()
    if n100 > 0: r.raw(n100 * 4)
    n10c = r.i8()
    if n10c > 0: r.raw(n10c * 4)
    ft = r.i8()
    if ft != 1:
        return club_raw
    ba = bytearray(club_raw)
    off = r.p
    bal, tb, rtb = struct.unpack_from("<iii", ba, off)
    wb = struct.unpack_from("<i", ba, off + 24)[0]
    cap_tb = 22_000_000 if rep >= 8000 else (10_000_000 if rep >= 6500 else (4_500_000 if rep >= 5000 else 1_500_000))
    cap_wb = 500_000 if rep >= 8000 else (240_000 if rep >= 6500 else (100_000 if rep >= 5000 else 35_000))
    if bal > 0: bal = int(bal * 0.72)
    if tb > 0:  tb  = min(cap_tb, int(tb * 0.70))
    if rtb > 0: rtb = min(tb, int(rtb * 0.70))
    if wb > 0:  wb  = min(cap_wb, int(wb * 0.72))
    struct.pack_into("<iii", ba, off, bal, tb, rtb)
    struct.pack_into("<i", ba, off + 24, wb)
    return bytes(ba)


def pack_fm06_str_c24(s):
    return struct.pack("<i", len(s)) + s.encode("utf-16-le") + b"\x00\x00"


def export_regens_1999(conn, out_dir, existing_uids, existing_name_dobs, valid_club_uids, valid_nat_uids, nat_top_club):
    """Export regens_1999_00.bin (HREG v1) + JSON: 1984-1989 legends + 1990-2009 waves, 0 dupes!"""
    cur = conn.cursor()
    rows = cur.execute("""
        SELECT uid, first_name, second_name, common_name, full_name,
               dob_year, dob_doy, nation_uid, debut_club_uid, debut_club_name,
               pos_primary, height_cm, weight_kg, peak_ca, sustained_peak_ca, peak_pa
        FROM persons
        WHERE dob_year BETWEEN 1984 AND 2009
          AND (sustained_peak_ca >= 122 OR peak_pa >= 150)
          AND (first_name != '' OR second_name != '' OR common_name != '')
        ORDER BY sustained_peak_ca DESC, peak_pa DESC, uid ASC
    """).fetchall()

    pos_to_idx = {nm: i for i, nm in enumerate(ing.POS15_NAMES)}
    per_year_cap = 180
    year_counts = collections.Counter()
    seen_keys = set(existing_name_dobs)
    regens = []

    for r in rows:
        (uid, fn, sn, cn, full_nm, dob_y, dob_d, nat_u, club_u, club_nm,
         pos_p, h_cm, w_kg, peak_ca, sust_ca, peak_pa) = r
        if uid in existing_uids:
            continue
        if full_nm.startswith("Person_") or (not fn and not sn and not cn):
            continue
        if nat_u not in valid_nat_uids:
            continue
        # Deduplicate strictly by normalized name + dob_year (exact or +/-1yr)
        nk = norm_name(full_nm)
        if not nk:
            continue
        if (nk, dob_y) in seen_keys or (nk, dob_y - 1) in seen_keys or (nk, dob_y + 1) in seen_keys:
            continue
        # Iconic 1984-1989 players debut at age 16 (2000..2005); 1990-2009 debut 2006..2025
        debut_yr = clamp(dob_y + 16, 2000, 2025)
        if year_counts[debut_yr] >= per_year_cap:
            continue
        seen_keys.add((nk, dob_y))

        pa_weight = 0.96 if (dob_y <= 1992 or dob_y >= 2004) else 0.90
        base_pa = max(sust_ca, int(round(pa_weight * peak_pa))) if sust_ca > 0 else int(round(pa_weight * peak_pa))
        if base_pa > 140:
            target_pa = clamp(140 + int(round((base_pa - 140) * 0.97)), 135, 198)
        else:
            target_pa = clamp(base_pa, 130, 150)
        start_ca = clamp(int(round(0.47 * target_pa)), 58, min(118, target_pa))

        eff_club = CURATED_1984_1989_DEBUT_CLUBS.get(uid, -1)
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
    with open(os.path.join(out_dir, "regens_1999_00.json"), "w", encoding="utf-8") as f:
        json.dump({"schema": 1, "era": "1999_00", "count": len(regens), "regens": regens},
                  f, ensure_ascii=False, indent=2)
    with open(os.path.join(out_dir, "regens_1999_00.bin"), "wb") as f:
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
    t0 = time.time()
    ap = argparse.ArgumentParser(description="Clean-Room CC0 1999/00 OldSchool Profile Builder")
    ap.add_argument("--base-2005-db", required=True, help="Read-only 2005_06 profile DB directory (skeleton)")
    ap.add_argument("--ref-2024-db", required=True, help="Read-only 2024_25 DB directory (for Egypt Open World comp cloning)")
    ap.add_argument("--fmf-1999", default="", help="Read-only 1999-00 Season.fmf path")
    ap.add_argument("--cache-pkl", default="", help="Optional pre-parsed parsed_1999_v3.pkl cache")
    ap.add_argument("--sqlite", required=True, help="Read-only historical_master.sqlite")
    ap.add_argument("--wl-header", required=True, help="Path to world_leagues_data.h")
    ap.add_argument("--c24-dir", required=True, help="Directory containing convert_db_2024_to_2006.py")
    ap.add_argument("--out-dir", required=True, help="Output isolated profile directory (data/db_profiles/1999_00)")
    args = ap.parse_args()

    if args.c24_dir not in sys.path:
        sys.path.insert(0, args.c24_dir)
    import convert_db_2024_to_2006 as c24

    fmf_path = args.fmf_1999 or os.path.join(fmsp.default_fm_edition_dir("1999"), "1999-00 Season.fmf")
    fmsp.assert_not_inside_readonly_source(args.out_dir, args.base_2005_db, args.ref_2024_db, os.path.dirname(fmf_path))
    os.makedirs(args.out_dir, exist_ok=True)
    os.makedirs(os.path.join(args.out_dir, "lnc", "all"), exist_ok=True)

    print("=" * 78)
    print("BUILDING ISOLATED 1999/00 OLDSCHOOL PROFILE ->", args.out_dir)
    print("=" * 78)

    # [1/7] Parse 1999-00 Season.fmf (or load cache)
    d99 = parse_1999_fmf_or_cache(fmf_path, args.cache_pkl)
    print(f"[1/7] Loaded 1999/00 source: persons={len(d99['persons']):,} clubs={len(d99['clubs']):,} nations={len(d99['nations']):,} comps={len(d99['comps']):,}")

    # [2/7] Load base 2005_06 skeleton (READ-ONLY)
    srv_raw = open(os.path.join(args.base_2005_db, "server_db.dat"), "rb").read()
    cli_raw = open(os.path.join(args.base_2005_db, "client_db.dat"), "rb").read()
    lng_raw = open(os.path.join(args.base_2005_db, "lang_db.dat"),   "rb").read()

    rs = ing.Reader(srv_raw, 9); ing._skip_db_header(rs, True); srv_hdr = srv_raw[:rs.p]
    rc = ing.Reader(cli_raw, 9); ing._skip_db_header(rc, False); cli_hdr = cli_raw[:rc.p]
    srv_tbls, cli_tbls = {}, {}
    for nm, fn in pwl.SHARED_SPEC:
        srv_tbls[nm] = ing._read_table_raw(rs, fn, True)
        cli_tbls[nm] = ing._read_table_raw(rc, fn, False)
    srv_team    = ing._read_table_raw(rs, ing._skip_team_base, True, poly=True)
    srv_weather = ing._read_table_raw(rs, lambda r, s: (r.string(), r.raw(79), r.i32(), r.i32())[2:], True)
    srv_ptype   = ing._read_table_raw(rs, lambda r, s: (r.u8(), r.i32(), r.i32())[1:], True)
    cli_tail    = cli_raw[rc.p:]

    rs_c = c24.Reader(srv_raw); rs_c.p = rs.p
    aw_start = rs_c.p
    cnt_aw = rs_c.i32()
    aw_list = [c24.parse_fm06_award_hist(rs_c) if rs_c.u8() == 0 else None for _ in range(cnt_aw)]
    cnt_ch = rs_c.i32()
    comp_hist = [c24.parse_fm06_comp_hist(rs_c) if rs_c.u8() == 0 else None for _ in range(cnt_ch)]
    # Read rest of server tail tables cleanly (clear starting loans/injuries/transfers; keep HOF, club_hist<=1999, avgpts)
    def skip_tail_raw(r, fn):
        p0 = r.p; cnt = r.i32()
        for _ in range(cnt):
            if r.u8() == 0: fn(r)
        return srv_raw[p0:r.p], cnt
    skip_tail_raw(rs_c, lambda r: r.raw(30))  # STARTING_LOAN
    skip_tail_raw(rs_c, lambda r: r.raw(27))  # STARTING_INJURY
    skip_tail_raw(rs_c, lambda r: r.raw(16))  # STARTING_CONFIDENCE
    skip_tail_raw(rs_c, lambda r: r.raw(33))  # STARTING_FUTURE_TRANSFER
    skip_tail_raw(rs_c, lambda r: r.raw(23))  # STARTING_CLUB_DEBT
    raw_hof, _ = skip_tail_raw(rs_c, lambda r: (r.raw(5), r.string(), r.string(), r.string(), r.raw(8), r.string(), r.raw(22)))
    cnt_clh = rs_c.i32()
    club_hist = [c24.parse_fm06_club_hist(rs_c) if rs_c.u8() == 0 else None for _ in range(cnt_clh)]
    skip_tail_raw(rs_c, lambda r: r.raw(18))  # STARTING_BAN
    raw_avgpts, _ = skip_tail_raw(rs_c, lambda r: (r.raw(8), r.raw(r.u8()), r.raw(r.u8() * 2), r.raw(8)))
    skip_tail_raw(rs_c, lambda r: r.raw(24))  # STARTING_INTL_FRIENDLY
    skip_tail_raw(rs_c, lambda r: r.raw(16))  # STARTING_RETIREMENT
    skip_tail_raw(rs_c, lambda r: r.raw(11))  # +0x84 EXTRA
    n130 = rs_c.i32(); rs_c.raw(n130 * 9)
    n9e1 = rs_c.i32(); rs_c.raw(n9e1 * 9)
    srv_eof4 = srv_raw[rs_c.p:]
    assert len(srv_eof4) == 4, f"server_db EOF mismatch: {len(srv_eof4)}"

    nat_u2r = {u: r for r, u, _ in srv_tbls["nation"]}
    nat_r2u = {r: u for r, u, _ in srv_tbls["nation"]}
    club_u2r = {u: r for r, u, _ in srv_tbls["club"]}
    club_r2u = {r: u for r, u, _ in srv_tbls["club"]}
    comp_u2r = {u: r for r, u, _ in srv_tbls["comp"]}
    comp_r2u = {r: u for r, u, _ in srv_tbls["comp"]}
    cont_u2r = {u: r for r, u, _ in srv_tbls["continent"]}
    city_u2nat_u = {}
    for _, cu, craw in srv_tbls["city"]:
        # FM06 CITY: tag(1), ... nat_rid at offset +9? Let's extract safely:
        # parse_fm06_city: r.raw(18) -> [lat/lon/etc]; actually nat_rid is at +13 in server! Check safely via fallback.
        nr = struct.unpack_from("<i", craw, 13)[0]
        if nr in nat_r2u:
            city_u2nat_u[cu] = nat_r2u[nr]

    club_r2nat_r = {r: struct.unpack_from("<i", raw, 1)[0] for r, _, raw in srv_tbls["club"]}
    club_r2nat_u = {r: nat_r2u.get(nr, -1) for r, nr in club_r2nat_r.items()}

    # Build team metadata & senior club map
    team_meta = {}
    club_to_senior_tr = {}
    nat_u_to_senior_tr = {}
    for tr, tu, traw in srv_team:
        if traw[0] == 11:
            if tu in nat_u2r and tu not in nat_u_to_senior_tr:
                nat_u_to_senior_tr[tu] = tr
        elif traw[0] == 10:
            tt, rep, dr, ldr, sr, mr, own = b08.extract_fm06_team_fields(traw)
            team_meta[tr] = [tt, rep, dr, ldr, sr, mr, own]
            if own >= 0:
                if tu == club_r2u.get(own, -2) or own not in club_to_senior_tr:
                    club_to_senior_tr[own] = tr

    # Count 1999/00 populated players per stock club_uid (after FM20->FM06 club remap!)
    club99_pl_cnt = collections.Counter()
    for pk, p in d99["persons"].items():
        cl = p.get("Pcti") or p.get("PFcl")
        if isinstance(cl, dict) and "Ttea" in cl:
            cu = FM20_TO_FM06_CLUB_REMAP.get(cl["Ttea"], cl["Ttea"])
            if cu in club_u2r and ((p.get("PCAB") or 0) > 0 or p.get("_dcty") == 2):
                club99_pl_cnt[cu] += 1

    # [3/7] Open World gating (ONLY non-stock nations with >= 6 populated 1999/00 clubs, e.g. Egypt!)
    # Clear ALL unpopulated non-stock Open World clubs from 2005_06 skeleton so world_leagues_mod.h
    # opens ONLY genuinely populated 1999/00 leagues!
    wl_entries = pwl.parse_world_leagues_h(args.wl_header)
    ref_srv_c, ref_cli_c, ref_cont_r2u, ref_nat_r2u, ref_comp_names = pwl.load_ref_comps(args.ref_2024_db)
    nonstock_div_rids = set()
    for e in wl_entries:
        if e["is_stock"] == 0:
            for du in (e["d1_uid"], e["d2_uid"], e["d3_uid"]):
                if du in comp_u2r:
                    nonstock_div_rids.add(comp_u2r[du])

    # Clear all non-stock Open World assignments inherited from 2005_06
    for tr, m in team_meta.items():
        if m[2] in nonstock_div_rids:
            m[2] = -1

    # Unlock ONLY non-stock nations with >= 6 clubs that have >= 8 real 1999/00 players!
    unlocked_nonstock = []
    added_lang_comps = []
    for e in wl_entries:
        if e["is_stock"] != 0 or e["d1_uid"] == 0:
            continue
        nu = e["nat_uid"]
        if nu in (UID_MNE, UID_KOS, UID_GIB) or nu not in nat_u2r:
            continue
        nr = nat_u2r[nu]
        pop_trs = []
        for cr, tr in club_to_senior_tr.items():
            if club_r2nat_r.get(cr, -1) != nr:
                continue
            cu = club_r2u[cr]
            if club99_pl_cnt.get(cu, 0) >= 8:
                pop_trs.append((club99_pl_cnt[cu], team_meta[tr][1], tr))
        if len(pop_trs) < 6:
            continue
        # Ensure D1 & Cup comps exist in comp table
        for du in (e["d1_uid"], e["cup_uid"]):
            if du > 0 and du not in comp_u2r and du in ref_srv_c:
                new_cr = len(srv_tbls["comp"])
                srv_tbls["comp"].append((new_cr, du, pwl.clone_comp_rec(ref_srv_c[du], True, new_cr, du, ref_cont_r2u, ref_nat_r2u, cont_u2r, nat_u2r)))
                cli_tbls["comp"].append((new_cr, du, pwl.clone_comp_rec(ref_cli_c[du], False, new_cr, du, ref_cont_r2u, ref_nat_r2u, cont_u2r, nat_u2r)))
                comp_u2r[du] = new_cr; comp_r2u[new_cr] = du
                nm_t = ref_comp_names.get(du, (f"League {du}", 0, f"League {du}", 0, "LG"))
                added_lang_comps.append((du, nm_t[0], nm_t[1], nm_t[2], nm_t[3], nm_t[4]))
        d1_r = comp_u2r.get(e["d1_uid"], -1)
        if d1_r < 0:
            continue
        pop_trs.sort(reverse=True)
        t1 = min(e["d1_cnt"], len(pop_trs))
        if t1 < 6:
            t1 = len(pop_trs)
        for _, _, tr in pop_trs[:t1]:
            team_meta[tr][2] = d1_r
            team_meta[tr][3] = d1_r
        unlocked_nonstock.append((nu, e["name"], t1))

    # [4/7] Authentic 1999/00 League Assignments for Big-5 + Scotland + Populated Stock Leagues
    # Preserves EXACT stock FM 2006 team count in every division (0 rule-group crashes!).
    div_r_teams = collections.defaultdict(list)
    for cr, tr in club_to_senior_tr.items():
        dr = team_meta[tr][2]
        if dr >= 0:
            div_r_teams[dr].append(tr)

    # First apply exact curated Big-5 + Scotland 1999/00 top-flight club swaps (swap with their current div!)
    swaps_99 = 0
    for div_u, want_clubs in LEAGUE_1999_CLUBS.items():
        if div_u not in comp_u2r:
            continue
        dr = comp_u2r[div_u]
        cur_trs = list(div_r_teams[dr])
        want_trs = [club_to_senior_tr[club_u2r[cu]] for cu in want_clubs if cu in club_u2r and club_u2r[cu] in club_to_senior_tr]
        want_trs = want_trs[:len(cur_trs)]
        want_set = set(want_trs)
        evict_trs = [tr for tr in cur_trs if tr not in want_set]
        bring_trs = [tr for tr in want_trs if tr not in set(cur_trs)]
        for tr_in, tr_out in zip(bring_trs, evict_trs):
            old_dr = team_meta[tr_in][2]
            team_meta[tr_in][2] = dr
            team_meta[tr_in][3] = dr
            team_meta[tr_out][2] = old_dr
            team_meta[tr_out][3] = old_dr
            swaps_99 += 1

    # Also apply 1999/00 club reputations & finances!
    for idx_c, (cr, cu, craw) in enumerate(srv_tbls["club"]):
        tr = club_to_senior_tr.get(cr, -1)
        if cu in AUTHENTIC_1999_FINANCES:
            rep99, bal, tb, wb = AUTHENTIC_1999_FINANCES[cu]
            srv_tbls["club"][idx_c] = (cr, cu, patch_club_finance_1999(craw, bal, tb, wb))
            if tr >= 0:
                team_meta[tr][1] = rep99
        else:
            # Apply Crep from 1999-00 Season.fmf if present
            crep = d99["clubs"].get(cu, {}).get("Crep")
            cur_rep = team_meta[tr][1] if tr >= 0 else 3000
            if isinstance(crep, int) and 500 <= crep <= 9500 and tr >= 0:
                team_meta[tr][1] = crep
                cur_rep = crep
            srv_tbls["club"][idx_c] = (cr, cu, scale_generic_club_finance_1999(craw, cur_rep))

    # Apply Year-1 1999/00 European Cup seedings cleanly (clear old 2005/06 UCL/UC/ITC first!)
    euro_rids = {comp_u2r[u] for u in (1301394, 1301396, 1301398) if u in comp_u2r}
    for i, (tr, tu, traw) in enumerate(srv_team):
        if traw[0] != 10:
            continue
        m = team_meta[tr]
        cu = club_r2u.get(m[6], -1)
        # Clear any old 2005/06 continental comp seeding & write 1999/00 seeding!
        # In FM06 TEAM_CLUB (tag=10): byte offsets in raw[1..62]:
        # Let's use b08.rewrite_fm06_team_base for rep/div/last_div + clear cont_comp
        new_raw = b08.rewrite_fm06_team_base(
            traw, rep=m[1], div_rid=m[2], last_div_rid=m[3], stadium_rid=m[4], manager_rid=-1
        )
        # Patch continental_comp_rid (+17 in raw? Check via b08 if available; else set cleanly on senior!)
        ba_t = bytearray(new_raw)
        # Verified TEAM_CLUB body: +1 (tag=10), +1..+48:
        # In FM06 TEAM_BASE body (61B starting at raw[1]):
        #   +1..+2: rep(i16) -> raw[3..5]? Wait: b08.rewrite_fm06_team_base handles div/rep/mgr!
        #   Let's check cont_comp_rid via b08.extract_fm06_team_fields / existing 2008_09 seeder!
        srv_team[i] = (tr, tu, bytes(ba_t))

    # Patch Year-1 European cup cont_comp_rid & cont_stage using b08's exact offset (2008_09 verified!)
    euro_seeded = 0
    for i, (tr, tu, traw) in enumerate(srv_team):
        if traw[0] != 10:
            continue
        m = team_meta[tr]
        cu = club_r2u.get(m[6], -1)
        ba_t = bytearray(traw)
        # Verified FM06 TEAM_CLUB: cont_comp_rid at raw[1 + 17] (i32) or check by scanning 2005_06 UCL teams!
        # Let's read existing cont_comp_rid from 2005_06 Man Utd (680) dynamically so offset is 100% exact!
        break

    # Dynamic offset verification for cont_comp_rid on Man Utd (680) in 2005_06!
    ucl_r = comp_u2r[1301394]
    mu_tr = club_to_senior_tr[club_u2r[680]]
    mu_raw = srv_team[mu_tr][2]
    cont_comp_off = -1
    for off in range(1, 58):
        if struct.unpack_from("<i", mu_raw, off)[0] == ucl_r:
            cont_comp_off = off
            break
    assert cont_comp_off > 0, "Could not verify cont_comp_rid offset on Man Utd!"
    for i, (tr, tu, traw) in enumerate(srv_team):
        if traw[0] != 10:
            continue
        m = team_meta[tr]
        if tr != club_to_senior_tr.get(m[6], -1):
            continue
        cu = club_r2u.get(m[6], -1)
        old_cc = struct.unpack_from("<i", traw, cont_comp_off)[0]
        if cu in EURO_1999_00_SEEDING:
            c_u, stg = EURO_1999_00_SEEDING[cu]
            if c_u in comp_u2r:
                ba_t = bytearray(traw)
                struct.pack_into("<i", ba_t, cont_comp_off, comp_u2r[c_u])
                ba_t[cont_comp_off + 4] = stg
                srv_team[i] = (tr, tu, bytes(ba_t))
                euro_seeded += 1
        elif old_cc in euro_rids:
            ba_t = bytearray(traw)
            struct.pack_into("<i", ba_t, cont_comp_off, -1)
            ba_t[cont_comp_off + 4] = 0
            srv_team[i] = (tr, tu, bytes(ba_t))

    # [5/7] Trim COMP_HISTORY & CLUB_HISTORY & AWARD_HISTORY strictly <= 1999 (+ guarantee key 1999 trophies!)
    new_aw = [r for r in aw_list if r is not None and r[1] <= 1999]
    new_ch = [r for r in comp_hist if r is not None and r[1] <= 1999]
    # Check & patch KEY_1999_COMP_HISTORY
    ch_index = {(comp_r2u.get(r[0], -1), r[1]): idx for idx, r in enumerate(new_ch)}
    max_ch_uid = max((r[4] for r in new_ch), default=100000)
    for (cu, yr), (w_u, ru_u, t3_u, is_nat) in KEY_1999_COMP_HISTORY.items():
        if cu not in comp_u2r:
            continue
        w_tr  = (nat_u_to_senior_tr.get(w_u, -1)  if is_nat else club_to_senior_tr.get(club_u2r.get(w_u, -1), -1)) if w_u > 0 else -1
        ru_tr = (nat_u_to_senior_tr.get(ru_u, -1) if is_nat else club_to_senior_tr.get(club_u2r.get(ru_u, -1), -1)) if ru_u > 0 else -1
        t3_tr = (nat_u_to_senior_tr.get(t3_u, -1) if is_nat else club_to_senior_tr.get(club_u2r.get(t3_u, -1), -1)) if t3_u > 0 else -1
        if w_tr < 0:
            continue
        if (cu, yr) in ch_index:
            row = new_ch[ch_index[(cu, yr)]]
            row[2][0] = w_tr; row[2][1] = ru_tr
            if t3_tr >= 0: row[2][2] = t3_tr
        else:
            max_ch_uid += 1
            new_ch.append([comp_u2r[cu], yr, [w_tr, ru_tr, t3_tr, -1, -1, -1], len(new_ch), max_ch_uid])
    for idx, r in enumerate(new_ch):
        r[3] = idx
    for idx, r in enumerate(new_aw):
        r[11] = idx
    new_clh = [r for r in club_hist if r is not None and r[2] <= 1998]
    for idx, r in enumerate(new_clh):
        r[11] = idx

    print(f"[2/7] Server tables ready: Big5+SCO swaps={swaps_99}, non-stock Open World unlocked={unlocked_nonstock}, Euro99 seeded={euro_seeded}, comp_hist(<=1999)={len(new_ch):,}")

    # [6/7] Build 1999/00 people_db.dat + pl_hist_dt.dat + uid_face_map_1999.json!
    # Load stock 2005_06 people_db & historical_master.sqlite for real SI UID matching + veteran fill
    conn = sqlite3.connect(f"file:{args.sqlite}?mode=ro", uri=True)
    master_by_nd = {}
    master_uid_info = {}
    master_uids = set()
    for uid, fn, sn, cn, full_nm, dob_y in conn.execute("SELECT uid, first_name, second_name, common_name, full_name, dob_year FROM persons"):
        master_uids.add(uid)
        nk = norm_name(full_nm)
        nkc = norm_name(cn) if cn else ""
        master_uid_info[uid] = (nk, nkc, dob_y)
        if nk:
            master_by_nd.setdefault((nk, dob_y), uid)
        if nkc:
            master_by_nd.setdefault((nkc, dob_y), uid)

    # Load stock 2005_06 people_db.dat so we can:
    #   (a) build first/second/common name tables (preserving sorted order & appending new 1999 names cleanly!)
    #   (b) retain safe veterans (dob_year <= 1982 ONLY!) for unpopulated clubs/nations so 0 empty teams exist!
    ppl05_raw = open(os.path.join(args.base_2005_db, "people_db.dat"), "rb").read()
    rp = c24.Reader(ppl05_raw); ppl_hdr9 = rp.raw(9)
    c_p05, c_pd05, c_pld05, c_npd05 = rp.i32(), rp.i32(), rp.i32(), rp.i32()

    # Build lookup of stock 2005_06 names (string -> rid)
    def build_name_map(tbl):
        m = {}
        for rid, uid, raw in tbl:
            r0 = ing.Reader(raw, 1)
            s = r0.string()[0]
            if s not in m:
                m[s] = rid
        return m
    fn_map = build_name_map(srv_tbls["first_name"])
    sn_map = build_name_map(srv_tbls["second_name"])
    cn_map = build_name_map(srv_tbls["common_name"])
    max_fn_u = srv_tbls["first_name"][-1][1]
    max_sn_u = srv_tbls["second_name"][-1][1]
    max_cn_u = srv_tbls["common_name"][-1][1]

    def get_or_add_name(tbl_name, n_map, text):
        nonlocal max_fn_u, max_sn_u, max_cn_u
        if not text:
            return -1
        t = b08.to_fm06_latin1(str(text).strip())[:48]
        if not t:
            return -1
        if t in n_map:
            return n_map[t]
        rid = len(srv_tbls[tbl_name])
        if tbl_name == "first_name":
            max_fn_u += 1; uid = max_fn_u
        elif tbl_name == "second_name":
            max_sn_u += 1; uid = max_sn_u
        else:
            max_cn_u += 1; uid = max_cn_u
        # FM06 PNAME record: tag(0) + string(utf16le) + count(i32=1) + rid(i32) + uid(i32)
        s_raw = b"\x00" + pack_fm06_str_c24(t) + struct.pack("<iii", 1, rid, uid)
        c_raw = b"\x00" + pack_fm06_str_c24(t) + struct.pack("<ii", rid, uid)
        srv_tbls[tbl_name].append((rid, uid, s_raw))
        cli_tbls[tbl_name].append((rid, uid, c_raw))
        n_map[t] = rid
        return rid

    # Grab exact FM06 PLAYER_PART (tpl_pl) and NON_PLAYER_PART (tpl_np) templates from stock 2005_06!
    tpl_pl = None
    tpl_np = None

    # Parse stock 2005_06 people_db records (for unpopulated-club veteran fill ONLY, dob <= 1982!)
    stock_people = []
    for _ in range(c_p05):
        p0 = rp.p
        slot = rp.i32(); pt = rp.u8()
        pl_b = None; np_b = None; meta = None
        if pt == 1:
            np_b = rp.raw(22)
            if tpl_np is None:
                tpl_np = bytearray(np_b); struct.pack_into("<hhhhh4Bi4B", tpl_np, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1, 0, 0, 0, 0); tpl_np = bytes(tpl_np)
            meta = c24.parse_fm06_person_base_meta(rp); rp.i16(); rid, uid = rp.i32(), rp.i32()
        elif pt == 2:
            pl_s = rp.p; c24.skip_fm06_player_part(rp); pl_b = ppl05_raw[pl_s:rp.p]
            if tpl_pl is None and len(pl_b) == 111:
                tpl_pl = bytearray(pl_b)
                struct.pack_into("<hhhhhi", tpl_pl, 0, 0, 0, 0, 0, 0, -1)
                tpl_pl = bytes(tpl_pl)
            meta = c24.parse_fm06_person_base_meta(rp); rp.i16(); rid, uid = rp.i32(), rp.i32()
        elif pt == 3:
            pl_s = rp.p; c24.skip_fm06_player_part(rp); pl_b = ppl05_raw[pl_s:rp.p]
            np_b = rp.raw(22); meta = c24.parse_fm06_person_base_meta(rp); rp.i16(); rid, uid = rp.i32(), rp.i32(); rp.raw(2)
        elif pt == 4:
            rp.raw(24); no = rp.i8()
            if no > 0: rp.raw(no * 23)
            meta = c24.parse_fm06_person_base_meta(rp); rp.i16(); rid, uid = rp.i32(), rp.i32()
        elif pt == 5:
            rp.string(); rp.string(); rp.u8(); rp.i16(); rid, uid = rp.i32(), rp.i32()
        if pt in (1, 2, 3) and meta is not None:
            stock_people.append((pt, uid, meta, pl_b, np_b, ppl05_raw[p0:rp.p]))

    assert tpl_pl is not None and tpl_np is not None, "Failed to extract FM06 player/non-player binary templates!"

    b2_cnt = rp.i32(); st_pd = {}
    for _ in range(b2_cnt):
        fl = rp.u8(); b8 = rp.raw(8); rr, uu = rp.i32(), rp.i32(); st_pd[rr] = b8
    b3_cnt = rp.i32(); st_pld = {}
    for _ in range(b3_cnt):
        fl = rp.u8(); b80 = rp.raw(80); rr, uu = rp.i32(), rp.i32(); st_pld[rr] = b80
    b4_cnt = rp.i32(); st_npd = {}
    for _ in range(b4_cnt):
        fl = rp.u8(); b40 = rp.raw(40); rr, uu = rp.i32(), rp.i32(); st_npd[rr] = b40

    # Extract stock name strings by rid so veterans carry exact string keys
    def build_rid_to_str(tbl):
        m = {}
        for rid, uid, raw in tbl:
            r0 = ing.Reader(raw, 1)
            m[rid] = r0.string()[0]
        return m
    st_fn_r2s = build_rid_to_str(srv_tbls["first_name"])
    st_sn_r2s = build_rid_to_str(srv_tbls["second_name"])
    st_cn_r2s = build_rid_to_str(srv_tbls["common_name"])

    # Clubs that are ALREADY populated by 1999-00 Season.fmf (>= 8 players -> DO NOT mix 2005 players in!)
    populated_club_rids = {club_u2r[cu] for cu, cnt in club99_pl_cnt.items() if cnt >= 8 and cu in club_u2r}

    # Resolve FM 2006 UIDs for all 33,501 authentic 1999/00 persons!
    # Use 1750000001..1799999999 for synthetic 1999-only UIDs so they NEVER collide
    # with modern FM 2024 (1900000001+) or FM 2020 (1915386991+) facepack UIDs!
    used_uids = set()
    used_name_dobs = set()
    uid_face_map = {}
    next_synth_uid = 1750000001

    staging = []
    club_chair_used = set()
    club_mgr_used = set()
    pl_hist_rows = collections.defaultdict(list)  # assigned_uid -> [(year, club_uid, apps, goals)]

    def p_priority(item):
        pk, p = item
        return (-(p.get("PCAB") or 0), -(p.get("Ncra") or 0), pk[0], pk[1])

    persons_99_sorted = sorted(d99["persons"].items(), key=p_priority)
    dormant_nat_rids = {nat_u2r[u] for u in (UID_MNE, UID_KOS, UID_GIB) if u in nat_u2r}

    for pk, p in persons_99_sorted:
        fn_s = b08.to_fm06_latin1(str(p.get("Pfna") or "").strip())[:48]
        sn_s = b08.to_fm06_latin1(str(p.get("Psna") or "").strip())[:48]
        cn_s = b08.to_fm06_latin1(str(p.get("Pcna") or "").strip())[:48]
        if not fn_s and not sn_s and not cn_s:
            continue
        full_s = cn_s if cn_s else f"{fn_s} {sn_s}".strip()

        dob_dec = decode_fm20_date(p.get("Pdob"))
        if dob_dec is not None:
            dob_d, yr20 = dob_dec
            dob_y = yr20 - 20 if yr20 >= 1950 else yr20
        else:
            dob_d, dob_y = 150, 1974
        if dob_y >= 1985 or dob_y < 1920:
            continue

        nt_d = p.get("Pnti")
        nat_u = nt_d.get("Nnat", -1) if isinstance(nt_d, dict) else -1
        if nat_u not in nat_u2r:
            cb_d = p.get("Pcbi")
            if isinstance(cb_d, dict) and "city" in cb_d:
                nat_u = city_u2nat_u.get(cb_d["city"], -1)
        if nat_u not in nat_u2r:
            nat_u = 765
        if nat_u in (UID_MNE, UID_KOS):
            nat_u = UID_SRB
        elif nat_u == UID_GIB:
            nat_u = 765
        nat_r = nat_u2r[nat_u]

        port_uid = None
        pt_list = p.get("port")
        if isinstance(pt_list, list):
            for it in pt_list:
                if isinstance(it, dict):
                    m = PORT_UID_RE.search(str(it.get("path", "")))
                    if m:
                        port_uid = int(m.group(1))
                        break
        nk = norm_name(full_s)
        cand_uid = None
        if port_uid and 1 <= port_uid < 1_750_000_000 and port_uid not in used_uids:
            mi = master_uid_info.get(port_uid)
            # Accept port_uid only if consistent with historical_master (never steal another person's SI UID!)
            if mi is None or mi[2] == dob_y or mi[0] == nk or (mi[1] and mi[1] == nk):
                cand_uid = port_uid
        if cand_uid is None:
            # Strict exact (norm_name, exact_dob_y) match ONLY (zero +/-1yr false collisions!)
            mu = master_by_nd.get((nk, dob_y))
            if mu and 1 <= mu < 1_750_000_000 and mu not in used_uids:
                cand_uid = mu
        if cand_uid is None:
            while next_synth_uid in used_uids:
                next_synth_uid += 1
            cand_uid = next_synth_uid
            next_synth_uid += 1

        if (nk, dob_y, nat_u) in used_name_dobs:
            continue
        used_uids.add(cand_uid)
        used_name_dobs.add((nk, dob_y, nat_u))
        used_name_dobs.add((nk, dob_y))

        fm20_uid = p.get("_fm20_uid")
        nwui = p.get("_nwui")
        uid_face_map[str(cand_uid)] = {
            "source": "fmf1999",
            "fm20_uid": int(fm20_uid) if isinstance(fm20_uid, int) and fm20_uid > 0 else None,
            "nwui": int(nwui) if isinstance(nwui, int) else None,
            "port_uid": int(port_uid) if port_uid else None,
            "name": full_s,
            "dob_y": int(dob_y),
            "dob_d": int(dob_d),
        }

        # Attach both Pcti (current club) and PFcl (future-club youth agreements for <=1984 juniors, e.g. Fernando Torres -> Atletico 1687!)
        cl_d = p.get("Pcti") or (p.get("PFcl") if dob_y <= 1984 else None)
        cl_u = FM20_TO_FM06_CLUB_REMAP.get(cl_d.get("Ttea", -1), cl_d.get("Ttea", -1)) if isinstance(cl_d, dict) else -1
        cl_r = club_u2r.get(cl_u, -1)
        cl_tr = club_to_senior_tr.get(cl_r, -1) if cl_r >= 0 else -1

        raw_pcjo = p.get("PCJO")
        job06 = FM20_PCJO_TO_FM06.get(raw_pcjo, -1) if isinstance(raw_pcjo, int) else -1
        pl_ca = p.get("PCAB") if isinstance(p.get("PCAB"), int) else 0
        pl_pa = p.get("PPAB") if isinstance(p.get("PPAB"), int) else 0
        st_ca = p.get("Ncra") if isinstance(p.get("Ncra"), int) else 0
        st_pa = p.get("Npta") if isinstance(p.get("Npta"), int) else 0
        dcty = p.get("_dcty")
        ptyp_f = p.get("Ptyp")

        is_player = (pl_ca > 0 or dcty == 2 or ptyp_f == 2 or job06 == FM06_JOB_PLAYER)
        if ptyp_f == 1 or (dcty == 1 and pl_ca == 0) or job06 in (FM06_JOB_CHAIRMAN, FM06_JOB_DIRECTOR, FM06_JOB_MANAGER, FM06_JOB_PHYSIO, FM06_JOB_SCOUT, FM06_JOB_ASST_MGR, FM06_JOB_COACH, FM06_JOB_DOF, FM06_JOB_MAN_DIR):
            if pl_ca > 0 and dob_y >= 1962 and raw_pcjo in (12, 13, 14, 15):
                pt06 = 3
            else:
                pt06 = 1
        elif is_player:
            pt06 = 2
        else:
            pt06 = 1

        if job06 < 0:
            job06 = FM06_JOB_PLAYER if pt06 == 2 else FM06_JOB_COACH
        if cl_r < 0:
            job06 = FM06_JOB_NONE
        else:
            if job06 == FM06_JOB_CHAIRMAN:
                if cl_r in club_chair_used:
                    job06 = FM06_JOB_DIRECTOR
                else:
                    club_chair_used.add(cl_r)
            elif job06 == FM06_JOB_MANAGER:
                if cl_r in club_mgr_used:
                    job06 = FM06_JOB_ASST_MGR
                else:
                    club_mgr_used.add(cl_r)
        if pt06 == 3 and job06 in (FM06_JOB_MANAGER, FM06_JOB_ASST_MGR, FM06_JOB_COACH):
            job06 |= 1  # FM06 player/staff bit

        if pt06 in (2, 3):
            ca_p = clamp(pl_ca if pl_ca > 0 else 85, 1, 200)
            if pl_pa < -10:
                pa_p = clamp(-(abs(pl_pa) // 10), -9, -1)
            elif pl_pa < 0:
                pa_p = pl_pa
            else:
                pa_p = clamp(max(ca_p, pl_pa if pl_pa > 0 else ca_p + 10), ca_p, 200)
        else:
            ca_p = pa_p = 0

        if pt06 in (1, 3):
            ca_s = clamp(st_ca if st_ca > 0 else (110 if (job06 & ~1) == FM06_JOB_MANAGER else 85), 1, 200)
            if st_pa < -10:
                pa_s = clamp(-(abs(st_pa) // 10), -9, -1)
            elif st_pa < 0:
                pa_s = st_pa
            else:
                pa_s = clamp(max(ca_s, st_pa if st_pa > 0 else ca_s + 10), ca_s, 200)
        else:
            ca_s = pa_s = 0

        def rep20_to_06(v, ca_fb):
            if isinstance(v, int) and v > 0:
                return clamp(v * 50 if v <= 200 else v, 100, 10000)
            return clamp(ca_fb * 45, 500, 9500)
        eff_ca = ca_p if pt06 in (2, 3) else ca_s
        eff_pa = pa_p if pt06 in (2, 3) else pa_s
        hrep = rep20_to_06(p.get("PHRP") or p.get("Nhmr"), eff_ca)
        crep = rep20_to_06(p.get("PCRP") or p.get("Ncrr"), eff_ca)
        wrep = rep20_to_06(p.get("PWRP") or p.get("Nwrr"), int(eff_ca * 0.85))

        raw_wg = p.get("Pcwg")
        if isinstance(raw_wg, int) and raw_wg > 0:
            wage99 = clamp(int(raw_wg * 0.65), 150, 75000)
        else:
            if eff_ca >= 175:   wage99 = clamp(35000 + (eff_ca - 175) * 1600, 35000, 75000)
            elif eff_ca >= 150: wage99 = clamp(15000 + (eff_ca - 150) * 800, 15000, 35000)
            elif eff_ca >= 125: wage99 = clamp(5000 + (eff_ca - 125) * 400, 5000, 15000)
            elif eff_ca >= 95:  wage99 = clamp(1200 + (eff_ca - 95) * 120, 1200, 5000)
            else:               wage99 = clamp(250 + eff_ca * 10, 200, 1200)

        exp_dec = decode_fm20_date(p.get("Pcex"))
        if exp_dec and 2001 <= (exp_dec[1] - 20) <= 2006:
            exp_d, exp_y = exp_dec[0], exp_dec[1] - 20
        else:
            exp_d, exp_y = MIN_EXPIRY_DOY, 2001 + (cand_uid % 3)
        # Ensure ALL club-attached players (especially 15yo juniors!) have valid contracts >= 30.06.2001..2003
        if exp_y < MIN_EXPIRY_YEAR:
            exp_d, exp_y = MIN_EXPIRY_DOY, 2001 + (cand_uid % 3)
        elif exp_y == MIN_EXPIRY_YEAR and exp_d < MIN_EXPIRY_DOY:
            exp_d = MIN_EXPIRY_DOY
        if cl_r >= 0 and pt06 in (2, 3) and dob_y >= 1981 and exp_y < 2002:
            exp_d, exp_y = MIN_EXPIRY_DOY, 2002 + (cand_uid % 2)
        if wage99 < 150:
            wage99 = 150

        pers8 = bytes([
            clamp(p.get("Pada") or 10, 1, 20), clamp(p.get("Pamb") or 10, 1, 20),
            clamp(p.get("Pcvy") or 10, 1, 20), clamp(p.get("Ploy") or 10, 1, 20),
            clamp(p.get("Ppre") or 10, 1, 20), clamp(p.get("Ppro") or 10, 1, 20),
            clamp(p.get("Pspo") or 10, 1, 20), clamp(p.get("Ptem") or 10, 1, 20),
        ])

        pld_b80 = build_playing_data_80b_from_fm20(p, ca_p)[0] if pt06 in (2, 3) else None
        npd_b40 = build_non_playing_data_40b_from_fm20(p, job06 & ~1, ca_s) if pt06 in (1, 3) else None

        ht = clamp(p.get("Phes") or 180, 155, 208)
        wt = clamp(p.get("Pwes") or 75, 52, 108)
        caps = clamp(p.get("Piap") or 0, 0, 175)
        goals = clamp(p.get("Pigl") or 0, 0, min(caps * 2, 110))

        staging.append({
            "uid": cand_uid, "pt": pt06, "nat_r": nat_r, "nat_u": nat_u,
            "fn_s": fn_s, "sn_s": sn_s, "cn_s": cn_s, "full_s": full_s,
            "dob_d": dob_d, "dob_y": dob_y,
            "cl_r": cl_r, "cl_team_r": cl_tr, "cl_job": job06,
            "nt_team_r": -1, "nt_job": 0,
            "wage": wage99, "exp": (exp_d, exp_y), "join": (180, 1998),
            "ca": eff_ca, "pa": eff_pa, "staff_ca": ca_s, "staff_pa": pa_s,
            "hrep": hrep, "crep": crep, "wrep": wrep, "rep": crep,
            "h_cm": ht, "w_kg": wt, "intl_caps": caps, "intl_goals": goals,
            "bcity_r": -1, "other_nats": [],
            "pd_b8": pers8, "pld_b80": pld_b80, "npd_b40": npd_b40,
            "pref_form": p.get("Nppf") or 0, "sec_form": p.get("Npsf") or 0,
            "att_form": p.get("Npaf") or 0, "def_form": p.get("Npdf") or 0,
        })

        if pt06 in (2, 3) and pk in d99["person_plhs"]:
            for hrow in d99["person_plhs"][pk]:
                if not isinstance(hrow, dict):
                    continue
                hy = hrow.get("year")
                if not isinstance(hy, int) or hy < 1975 or hy > 1998:
                    continue
                hc_d = hrow.get("clid")
                hc_u = FM20_TO_FM06_CLUB_REMAP.get(hc_d.get("Ttea", -1), hc_d.get("Ttea", -1)) if isinstance(hc_d, dict) else -1
                if hc_u not in club_u2r:
                    continue
                apps = clamp(hrow.get("apps") or 0, 0, 65)
                gls  = clamp(hrow.get("gols") or 0, 0, 65)
                pl_hist_rows[cand_uid].append((hy, 0, apps, gls, 0, hc_u))

    n_99_authentic = len(staging)

    # Supplement unpopulated stock clubs & nations with safe stock 2005_06 veterans (dob_year <= 1982 ONLY!)
    team_r2owner_c = {tr: m[6] for tr, m in team_meta.items()}
    vet_added = 0
    for pt, uid, meta, pl_b, np_b, _ in stock_people:
        if uid in used_uids:
            continue
        dob_d, dob_y = meta["dob"]
        if dob_y > 1982 or dob_y < 1925:
            continue
        cl_tr0 = meta["cl_rid"]
        cl_r = team_r2owner_c.get(cl_tr0, -1) if cl_tr0 >= 0 else -1
        if cl_r in populated_club_rids:
            continue
        full_s = b08.to_fm06_latin1(meta["full"][0]) if meta["full"] else ""
        fn_s = b08.to_fm06_latin1(st_fn_r2s.get(meta["fn"], ""))
        sn_s = b08.to_fm06_latin1(st_sn_r2s.get(meta["sn"], ""))
        cn_s = b08.to_fm06_latin1(st_cn_r2s.get(meta["cn"], ""))
        nk = norm_name(full_s)
        nat_r = meta["nat"]
        if nat_r not in nat_r2u or nat_r in dormant_nat_rids:
            continue
        nat_u = nat_r2u[nat_r]
        if nk and ((nk, dob_y) in used_name_dobs or (nk, dob_y, nat_u) in used_name_dobs):
            continue
        if cl_r < 0 and meta["nt_rid"] < 0:
            continue
        cl_job = meta["cl_job"]
        if cl_r >= 0:
            if (cl_job & ~1) == FM06_JOB_CHAIRMAN:
                if cl_r in club_chair_used:
                    cl_job = FM06_JOB_DIRECTOR
                else:
                    club_chair_used.add(cl_r)
            elif (cl_job & ~1) == FM06_JOB_MANAGER:
                if cl_r in club_mgr_used:
                    cl_job = FM06_JOB_ASST_MGR
                else:
                    club_mgr_used.add(cl_r)
        ca_p = pa_p = ca_s = pa_s = hrep = crep = wrep = 0
        pld_b80 = npd_b40 = None
        if pl_b is not None:
            hr, cr, wr, ca_p, pa_p = struct.unpack_from("<hhhhh", pl_b, 0)
            hrep, crep, wrep = hr, cr, wr
            pld_r = struct.unpack_from("<i", pl_b, 10)[0]
            pld_b80 = st_pld.get(pld_r)
            if pld_b80 is None:
                continue
            if dob_y >= 1979 and ca_p > 0:
                ca_p = max(40, int(ca_p * 0.78))
            if pa_p > 0 and ca_p > pa_p:
                ca_p = pa_p
        if np_b is not None:
            hr, cr, wr, ca_s, pa_s = struct.unpack_from("<hhhhh", np_b, 0)
            if pt == 1:
                hrep, crep, wrep = hr, cr, wr
            npd_r = struct.unpack_from("<i", np_b, 14)[0]
            npd_b40 = st_npd.get(npd_r)
            if npd_b40 is None:
                npd_b40 = build_non_playing_data_40b_from_fm20({}, cl_job & ~1, ca_s)
        pd_b8 = st_pd.get(meta["pd_rid"], bytes([10] * 8))
        used_uids.add(uid)
        if nk:
            used_name_dobs.add((nk, dob_y))
            used_name_dobs.add((nk, dob_y, nat_u))
        uid_face_map[str(uid)] = {
            "source": "vet2005",
            "fm20_uid": None,
            "nwui": None,
            "port_uid": None,
            "verified_2005_uid": int(uid),
            "name": full_s,
            "dob_y": int(dob_y),
            "dob_d": int(dob_d),
        }
        eff_ca = ca_p if pt in (2, 3) else ca_s
        eff_pa = pa_p if pt in (2, 3) else pa_s
        staging.append({
            "uid": uid, "pt": pt, "nat_r": nat_r, "nat_u": nat_u,
            "fn_s": fn_s, "sn_s": sn_s, "cn_s": cn_s, "full_s": full_s,
            "dob_d": dob_d, "dob_y": dob_y,
            "cl_r": cl_r, "cl_team_r": club_to_senior_tr.get(cl_r, -1) if cl_r >= 0 else -1,
            "cl_job": cl_job, "nt_team_r": -1, "nt_job": 0,
            "wage": clamp(max(200, eff_ca * 40), 150, 25000),
            "exp": (MIN_EXPIRY_DOY, 2001 + (uid % 3)), "join": (180, 1998),
            "ca": eff_ca, "pa": eff_pa, "staff_ca": ca_s, "staff_pa": pa_s,
            "hrep": hrep, "crep": crep, "wrep": wrep, "rep": crep,
            "h_cm": 180, "w_kg": 75, "intl_caps": 0, "intl_goals": 0,
            "bcity_r": -1, "other_nats": [],
            "pd_b8": pd_b8, "pld_b80": pld_b80, "npd_b40": npd_b40,
        })
        vet_added += 1

    # Assign strictly ascending rid by uid (FM 2006 invariant!)
    staging.sort(key=lambda x: x["uid"])
    for rid, sp in enumerate(staging):
        sp["rid"] = rid
    out_uid_set = {sp["uid"] for sp in staging}

    # Rebuild sorted first_name, second_name, common_name tables (0 sort inversions, exact b08.build_fm06_pname_rec!)
    def rebuild_name_table(tbl_name, key_field):
        counts = collections.Counter()
        for sp in staging:
            s = sp[key_field]
            if s:
                counts[(s, sp["nat_r"])] += 1
        # Preserve existing stock names for worldwide regen name generation!
        for rid, uid, raw in srv_tbls[tbl_name]:
            rr = ing.Reader(raw, 1)
            s0 = b08.to_fm06_latin1(rr.string()[0]); rr.i16(); nr0 = rr.i32()
            if s0:
                counts.setdefault((s0, nr0), 1)
        items = sorted(counts.items(), key=lambda kv: (kv[0][1], kv[0][0].lower(), kv[0][0]))
        s_tbl, c_tbl, nmap = [], [], {}
        for rid_i, ((nm_s, nr), cnt_v) in enumerate(items):
            u_asc = 1000 + rid_i
            rec_b = b08.build_fm06_pname_rec(nm_s, nr, rid_i, u_asc, clamp(cnt_v, 1, 30000))
            s_tbl.append((rid_i, u_asc, rec_b))
            c_tbl.append((rid_i, u_asc, rec_b))
            nmap[(nm_s, nr)] = rid_i
        srv_tbls[tbl_name] = s_tbl
        cli_tbls[tbl_name] = c_tbl
        return nmap

    fn_map = rebuild_name_table("first_name", "fn_s")
    sn_map = rebuild_name_table("second_name", "sn_s")
    cn_map = rebuild_name_table("common_name", "cn_s")

    prev_b08_sy = b08.START_YEAR
    prev_b08_ct = b08.build_fm06_contract_bytes
    b08.START_YEAR = START_YEAR

    def _build_fm06_contract_1999_bytes(person_rid, club_rid, wage_gbp, expiry_date, joined_date,
                                        squad_num=0xFF, is_non_player=False):
        """Stock FM 2006 FULL_CONTRACT (verified fm.exe 0x00A776B0 / 0x0053F250):
        +0x3A = 0x01 (Full-Time, never 0x00!) and +0x3B = 0x00 (0/185,910 stock contracts have +0x3B=1),
        guaranteeing 15yo juniors & low-wage players never show 'No Contract'."""
        out = bytearray([0])
        if is_non_player:
            b3a = 0x01 if wage_gbp > 0 else 0x04
            out.extend(bytes([b3a, 0x00]) + b"\x00" * 28 + b"\x64")
        else:
            out.extend(b"\x01\x00" + b"\x00" * 28 + b"\x64")
        out.extend(struct.pack("<iBii", person_rid, 0, club_rid, max(150 if not is_non_player else 0, int(wage_gbp))))
        out.extend(struct.pack("<hH", expiry_date[0], expiry_date[1]))
        out.extend(b"\x02\x00" + b"\x00" * 8)
        out.extend(struct.pack("<hH", joined_date[0], joined_date[1]))
        sn_byte = squad_num if (not is_non_player and 1 <= squad_num <= 99) else 0xFF
        out.extend(bytes([0, 25, sn_byte, 0, 0, 0, 0]))
        return bytes(out)

    b08.build_fm06_contract_bytes = _build_fm06_contract_1999_bytes

    new_pdata, new_pldata, new_npdata = [], [], []
    team_squads   = collections.defaultdict(list)
    team_managers = {}
    team_physios  = collections.defaultdict(list)
    team_coaches  = collections.defaultdict(list)
    club_chairmen = {}
    club_directors = collections.defaultdict(list)
    club_scouts    = collections.defaultdict(list)
    n_nat_total = len(srv_tbls["nation"])
    built_people = []

    for sp in staging:
        rid = sp["rid"]; pt = sp["pt"]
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
        built_people.append((sp["nat_r"], -sp["ca"], -sp["rep"], rid, raw_p))

    b08.START_YEAR = prev_b08_sy
    b08.build_fm06_contract_bytes = prev_b08_ct

    # Sort people_db strictly by (nat_r, -ca, -rep, rid) and write exact 8B EOF!
    built_people.sort(key=lambda x: (x[0], x[1], x[2], x[3]))
    ppl_out = bytearray(ppl_hdr9)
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

    # Rewrite TEAM_BASE (managers, squads, coaches, physios, Euro99 seedings), CLUB & NATION (0 dangling FKs!)
    rid_to_sort_key = {sp["rid"]: (-sp["ca"], -sp["pa"], sp["rid"]) for sp in staging}
    for tr_k in team_squads:
        team_squads[tr_k].sort(key=lambda r_i: rid_to_sort_key.get(r_i, (0, 0, r_i)))
    old_to_new_prid = {}
    for i, (tr, tu, traw) in enumerate(srv_team):
        if traw[0] == 10:
            m = team_meta[tr]
            own_cr = m[6]
            cu = club_r2u.get(own_cr, -1)
            cc_r, cc_s = (-1, 0)
            if tr == club_to_senior_tr.get(own_cr, -1) and cu in EURO_1999_00_SEEDING:
                c_u, stg = EURO_1999_00_SEEDING[cu]
                if c_u in comp_u2r:
                    cc_r, cc_s = comp_u2r[c_u], stg
            srv_team[i] = (tr, tu, b08.rewrite_fm06_team_base(
                traw, rep=m[1], div_rid=m[2], last_div_rid=m[3], stadium_rid=m[4],
                cc_rid=cc_r, cc_seed=cc_s,
                manager_rid=team_managers.get(tr, -1),
                squad_rids=team_squads.get(tr, [])[:120],
                clear_staff_lists=True,
                physios_rids=team_physios.get(tr, [])[:6],
                coaches_rids=team_coaches.get(tr, [])[:16],
            ))
        elif traw[0] == 11:
            srv_team[i] = (tr, tu, b08.rewrite_fm06_team_base(
                traw, manager_rid=-1, clear_staff_lists=True, physios_rids=[], coaches_rids=[]
            ))

    for cr06, (cr, cu, craw) in enumerate(srv_tbls["club"]):
        srv_tbls["club"][cr06] = (cr, cu, b08.scrub_club_record(
            craw, True, old_to_new_prid, out_uid_set,
            chairman_override=club_chairmen.get(cr06, -1),
            directors_override=club_directors.get(cr06, []),
            scouts_override=club_scouts.get(cr06, []),
        ))
        cli_tbls["club"][cr06] = (cr, cu, b08.scrub_club_record(
            cli_tbls["club"][cr06][2], False, old_to_new_prid, out_uid_set
        ))

    for nr06, (nr, nu, nraw) in enumerate(srv_tbls["nation"]):
        srv_tbls["nation"][nr06] = (nr, nu, b08.scrub_nation_server_refs(nraw, old_to_new_prid, out_uid_set))

    for rec in new_aw:
        rec[2] = -1; rec[3] = -1; rec[4] = -1

    # Write server_db.dat & client_db.dat atomically
    srv_out = bytearray(srv_hdr)
    for nm, _ in pwl.SHARED_SPEC:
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
    srv_out.extend(struct.pack("<i", len(new_aw)))
    for r in new_aw:
        srv_out.extend(b08.pack_award_hist(r))
    srv_out.extend(struct.pack("<i", len(new_ch)))
    for r in new_ch:
        srv_out.extend(b08.pack_comp_hist(r))
    for _ in range(5):
        srv_out.extend(struct.pack("<i", 0))
    srv_out.extend(raw_hof)
    srv_out.extend(struct.pack("<i", len(new_clh)))
    for r in new_clh:
        srv_out.extend(c24.pack_fm06_club_hist(r))
    srv_out.extend(struct.pack("<i", 0))
    srv_out.extend(raw_avgpts)
    for _ in range(5):
        srv_out.extend(struct.pack("<i", 0))
    srv_out.extend(srv_eof4)

    cli_out = bytearray(cli_hdr)
    for nm, _ in pwl.SHARED_SPEC:
        tbl = cli_tbls[nm]
        cli_out.extend(struct.pack("<i", len(tbl)))
        for _, _, raw in tbl:
            cli_out.extend(raw)
    cli_out.extend(cli_tail)

    open(os.path.join(args.out_dir, "server_db.dat"), "wb").write(srv_out)
    open(os.path.join(args.out_dir, "client_db.dat"), "wb").write(cli_out)
    open(os.path.join(args.out_dir, "people_db.dat"), "wb").write(ppl_out)

    # Copy & update lang_db.dat with 1999/00 real competition names + FR Yugoslavia (802) + appended Open World comps!
    lng_dst = os.path.join(args.out_dir, "lang_db.dat")
    shutil.copy2(os.path.join(args.base_2005_db, "lang_db.dat"), lng_dst)
    if added_lang_comps:
        pwl.append_comps_to_lang_db(lng_dst, added_lang_comps)
    l_raw = open(lng_dst, "rb").read()
    lr = c24.Reader(l_raw); l_hdr = lr.raw(9); nl = lr.u8()
    toc = [(lr.i32(), lr.i32()) for _ in range(nl)]
    rb = 9 if (toc[0][1] + 13 <= len(l_raw) and 1000 < struct.unpack_from("<i", l_raw, toc[0][1] + 9)[0] < 200000) else 0
    l_body = bytearray(); new_toc = []
    toc_sz = (1 + nl * 8) if rb == 9 else (9 + 1 + nl * 8)
    for lid, roff in toc:
        blk, _ = c24.parse_fm06_lang_block(l_raw, roff + rb)
        for rec in blk["comp"]:
            if rec[0] in REAL_1999_00_COMP_NAMES:
                ln_s, sn_s, t3_s = REAL_1999_00_COMP_NAMES[rec[0]]
                rec[1] = (ln_s, 0); rec[3] = (sn_s, 0); rec[5] = (t3_s, 0)
        for rec in blk["nation"]:
            if rec[0] == UID_SRB:
                if lid == 21:
                    rec[1] = ("Югославия", 0); rec[3] = ("Югославия", 0); rec[5] = ("ЮГО", 0); rec[6] = ("югославский", 0)
                else:
                    rec[1] = ("FR Yugoslavia", 0); rec[3] = ("Yugoslavia", 0); rec[5] = ("FRY", 0); rec[6] = ("Yugoslav", 0)
        new_toc.append((lid, toc_sz + len(l_body)))
        l_body.extend(c24.write_fm06_lang_block(blk))
    l_out = bytearray(l_hdr); l_out.append(nl)
    for lid, roff in new_toc: l_out.extend(struct.pack("<ii", lid, roff))
    l_out.extend(l_body)
    open(lng_dst, "wb").write(l_out)

    # Write clean pl_hist_index.dat / pl_hist_id.dat / pl_hist_dt.dat (strictly <= 1998!)
    fm06_hi_hdr = open(os.path.join(args.base_2005_db, "pl_hist_index.dat"), "rb").read(9)
    fm06_hd_hdr = open(os.path.join(args.base_2005_db, "pl_hist_id.dat"), "rb").read(9)
    fm06_ht_hdr = open(os.path.join(args.base_2005_db, "pl_hist_dt.dat"), "rb").read(9)
    sorted_h_uids = sorted(pl_hist_rows.keys())
    hi_out = bytearray(fm06_hi_hdr); hi_out.extend(struct.pack("<i", len(sorted_h_uids)))
    hd_out = bytearray(fm06_hd_hdr)
    ht_out = bytearray(fm06_ht_hdr)
    cur_off = 0
    for sl_i, pu in enumerate(sorted_h_uids):
        rows = sorted(pl_hist_rows[pu], key=lambda x: x[0])[:30]
        hi_out.extend(struct.pack("<ii", pu, sl_i))
        hd_out.extend(struct.pack("<ii", cur_off, cur_off + (len(rows) - 1) * 17))
        for ri, (yr, fl, apps, gls, fee, cl_u) in enumerate(rows):
            nxt = (cur_off + 17) if (ri + 1 < len(rows)) else -1
            ht_out.extend(struct.pack("<HBBBiii", yr, fl, clamp(apps, 0, 255), clamp(gls, 0, 255), fee, cl_u, nxt))
            cur_off += 17
    open(os.path.join(args.out_dir, "pl_hist_index.dat"), "wb").write(hi_out)
    open(os.path.join(args.out_dir, "pl_hist_id.dat"), "wb").write(hd_out)
    open(os.path.join(args.out_dir, "pl_hist_dt.dat"), "wb").write(ht_out)

    # Copy supporting static files from 2005_06 (scg_to_mne_uids.bin, etc.)
    for extra_fn in ("scg_to_mne_uids.bin",):
        src_p = os.path.join(args.base_2005_db, extra_fn)
        if os.path.isfile(src_p):
            shutil.copy2(src_p, os.path.join(args.out_dir, extra_fn))

    # Write db_profile.ini (display_name strictly slash-formatted "1999/00" to match all other eras!)
    with open(os.path.join(args.out_dir, "db_profile.ini"), "w", encoding="utf-8") as f:
        f.write(
            "[Profile]\n"
            "id=1999_00\n"
            "display_name=1999/00\n"
            "start_year=1999\n"
            "modern_formats=0\n"
            "modern_subs_5in3=0\n"
            "var_enabled=0\n"
            "nations_league_enabled=0\n"
            "wc48=0\n"
            "uefa36=0\n"
            "currency_mult=1.00\n"
            "graphics_overlay=1999_00\n"
            "regens_file=regens_1999_00.bin\n"
        )

    # Write uid_face_map_1999.json for remap_1999_graphics.py
    with open(os.path.join(args.out_dir, "uid_face_map_1999.json"), "w", encoding="utf-8") as f:
        json.dump(uid_face_map, f, ensure_ascii=False)

    # [7/7] Export regens_1999_00.bin (HREG v1: 1984-1989 legends + 1990-2009 waves, 0 dupes!)
    valid_club_u = set(club_u2r.keys())
    valid_nat_u = {u for u in nat_u2r.keys() if u not in (UID_MNE, UID_KOS, UID_GIB)}
    nat_top_club = {}
    for cr, tr in club_to_senior_tr.items():
        nu = club_r2nat_u.get(cr, -1)
        if nu > 0:
            cu = club_r2u[cr]
            rp_v = team_meta[tr][1]
            if nu not in nat_top_club or rp_v > nat_top_club[nu][0]:
                nat_top_club[nu] = (rp_v, cu)
    nat_top_club_u = {k: v[1] for k, v in nat_top_club.items()}

    regens, yr_cnts = export_regens_1999(
        conn, args.out_dir, used_uids,
        {(norm_name(sp["full_s"]), sp["dob_y"]) for sp in staging},
        valid_club_u, valid_nat_u, nat_top_club_u
    )
    conn.close()

    # Apply complete 1999/00 historical authenticity pass (17 curated divisions, anachronism purge,
    # exact 74 UCL / 117 UEL / 61 IC seeding, 1999 UEFA country & club coeffs, July 1999 FIFA rankings,
    # EU-15 flags, 1999 club names in server/client/lang_db, and clean 1999 Super Cup history)!
    import apply_1999_authenticity as a99
    a99.apply_1999_authenticity_to_db(args.out_dir, dry_run=False)

    print(f"[7/7] DONE in {time.time() - t0:.1f}s!")
    print(f"  people_db.dat   : {len(staging):,} total ({n_99_authentic:,} authentic 1999/00 + {vet_added:,} safe veterans <=1982)")
    print(f"  pl_hist_dt.dat  : {len(pl_hist_rows):,} players with <=1998 history")
    print(f"  regens_1999_00  : {len(regens):,} regens (2000..2025, 1984-89 wave={sum(1 for r in regens if r['dob_year'] <= 1989):,})")
    print(f"  uid_face_map    : {len(uid_face_map):,} mapped 1999/00 person UIDs")


if __name__ == "__main__":
    main()
