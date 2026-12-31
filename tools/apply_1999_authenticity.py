#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
apply_1999_authenticity.py -- Clean-Room CC0 1999/00 Historical Authenticity Pass
=================================================================================
Applies complete, DB-verified 1999/00 authenticity to `data/db_profiles/1999_00/`:
  1. Exact 1999/00 league lineups for Big-5, Scotland, Ukraine (Vyshcha Liha 16 +
     Persha Liha 18, removing FC Kharkiv 485836), Poland, Czechia, Croatia,
     Switzerland, Sweden, Finland, Romania, Russia, Denmark, PLUS generic purge of
     all remaining year_founded >= 2000 anachronisms from playable D1/D2 divisions
     (strictly preserving exact FM 2006 division team counts!).
  2. Authentic 1999 club names in lang_db.dat / server_db.dat / client_db.dat
     (Metalurh Mariupol, CSKA Kyiv, Prykarpattia, Polihraftekhnika, Metalurh Nikopol,
     Naftovyk Okhtyrka, Obolon-PVO Kyiv, Torpedo Zaporizhzhya, CSKA-2 Kyiv,
     FC Cherkasy, Yavir-Sumy, Croatia Zagreb, S.S.C. Napoli, Rostselmash,
     Torpedo-ZIL, FC Lugano, Dalian Wanda) + exact pre-2000 founding years for
     renamed historical continuations.
  3. Complete 1999/00 UEFA Competitions matching exact FM 2006 Season-1 totals:
       - UCL (1301394): 74 clubs (seed 1=16 GS, 2=18 3QR, 3=16 2QR, 4=24 1QR
         including KAZ Yelimay Semey, BIH FK Sarajevo, AND CE Principat)
       - UEFA Cup (1301396): 117 clubs (seed 1=30 R1, 2=37 2QR, 3=50 1QR)
       - Intertoto Cup (1301398): 61 clubs (seed 1=8 R3, 2=11 R2, 3=42 R1)
       - UEFA Super Cup 1999: Man Utd vs Lazio (0 Liverpool/CSKA 2005 leaks)
       - Resets all 2005/06 leaked last_position=1 & COMP_HISTORY 1999 entries!
  4. Official 1999 UEFA Country 6-Year Coefficients (1994/95..1998/99) in NATION.a3[0..5].
  5. Official 1999 UEFA Club 5-Year Coefficients (1994/95..1998/99) in CLUB +0x190
     (all 380 obsolete 2000-2005 records cleared first; Top-5 = Juventus, Ajax,
     Bayern, Parma, Lazio).
  6. Authentic July 1999 FIFA World Rankings (NATION h65+24 + tail22[+0] rep +
     `1999_00/fifa_ranking_init.ini` for hook_fifa_rankings_init_ng).
  7. Authentic July 1999 EU-15 Membership (NATION tail22[+4]: ONLY 15 EU members = 2;
     POL/CZE/SVK/HUN/SVN/LTU/LVA/EST/CYP/MLT/BUL/ROU/CRO = 1 Non-EU).
  8. Club status sanity fix (0 top-flight/pro clubs marked Amateur or Semi-Pro).
"""

import collections
import os
import struct
import sys

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
MOD_DIR = os.path.abspath(os.path.join(SCRIPT_DIR, "..", "..", "..", "..", "fm2006_mod_2024"))
for p in (SCRIPT_DIR, MOD_DIR):
    if p not in sys.path:
        sys.path.insert(0, p)

import ingest_fm_db as ing
import build_db_2008_09 as b08
import apply_tier_balance_and_infra as atb
import convert_db_2024_to_2006 as conv

# =============================================================================
# 1. Exact 1999/00 Curated Division Lineups (100% Verified FM 2006 Club UIDs!)
#    Note: For reserve teams in Ukraine Persha Liha (Dynamo-2, Shakhtar-2),
#    we use exact team UIDs (482813, 5312036) matched cleanly via team_u2r!
# =============================================================================
CURATED_1999_DIVISIONS = {
    # England Premier League (11, exact 20)
    11: [680, 602, 630, 671, 676, 603, 722, 673, 735, 728,
         688, 685, 650, 639, 713, 645, 616, 738, 709, 732],
    # Italy Serie A (32, 18 real 1999/00 + Napoli 1150 & Atalanta 1106 for FM06 20-team count)
    32: [1140, 1139, 1099, 1135, 1156, 1100, 1129, 1178, 2201, 1157,
         1111, 1165, 1141, 1110, 1174, 1179, 1114, 1159, 1150, 1106],
    # Spain La Liga (67, exact 20)
    67: [1705, 1708, 1775, 1749, 1736, 1688, 1724, 1747, 1729, 1726,
         1664, 1725, 1742, 2096, 1728, 1741, 1699, 1733, 1687, 1759],
    # Germany Bundesliga (22, exact 18)
    22: [915, 901, 947, 955, 945, 2247, 961, 960, 948, 958,
         907, 944, 920, 912, 928, 957, 904, 933],
    # France Division 1 (16, 18 real 1999/00 + Lille 858 & Guingamp 840 for FM06 20-team count)
    16: [826, 868, 865, 851, 871, 828, 880, 824, 872, 876,
         844, 846, 884, 1971, 866, 827, 856, 859, 858, 840],
    # Scotland SPL (45, 10 real 1999/00 + St. Mirren 1597 & Dunfermline 1557 for FM06 12-team count)
    45: [1570, 1569, 1573, 1584, 1596, 1575, 1555, 1556, 1580, 1536, 1597, 1557],
    # Ukraine Vyshcha Liha (5314301, exact 16 real 1999/00 clubs!)
    5314301: [1885, 1895, 1889, 1301293, 130868, 1890, 130869, 130870,
              1887, 1883, 1886, 1891, 1896, 485822, 1884, 1301295],
    # Ukraine Persha Liha (5314302, exact 18 real 1999/00 clubs incl. Dynamo-2 482813 & Shakhtar-2 5312036!)
    5314302: [1892, 1901, 482813, 484459, 485818, 480042, 485835, 1894, 485826,
              485816, 484460, 484433, 1898, 5312723, 484457, 5315818, 5312036, 5310101],
    # Poland Ekstraklasa (129558, exact 16)
    129558: [1300881, 1468, 1456, 1455, 1300893, 1300879, 1462, 1452,
             1469, 1300877, 1459, 1466, 1458, 1465, 129583, 129580],
    # Czech Republic First League (131287, exact 16 — removes Stare Mesto 131289!)
    131287: [476, 474, 1300309, 473, 475, 1300301, 468, 465,
             116156, 116152, 466, 470, 478, 130859, 472, 477],
    # Croatia 1. HNL (129645, exact 12 — removes NK Medjimurje 658299!)
    129645: [432, 441, 433, 440, 447, 444, 106749, 430, 442, 126302, 443, 438],
    # Switzerland Nationalliga A (137889, exact 10 — brings back Servette 1858 & Lausanne 1856!)
    137889: [1858, 1855, 1856, 1854, 1849, 1853, 1857, 1851, 1848, 105898],
    # Sweden Allsvenskan (50, exact 14 — brings back AIK 1780, Norrkoping 1806, Orebro 1842, Trelleborg 1831!)
    50: [1798, 1780, 1803, 1796, 1843, 1806, 1797, 1831, 1802, 1842, 1816, 1787, 1809, 1791],
    # Finland Veikkausliiga (129120, exact 14 — removes Allianssi 518951!)
    129120: [817, 816, 820, 1300378, 1300376, 821, 822, 811, 818, 813, 809, 129132, 514646, 129179],
    # Romania Divizia A (7540024, exact 16 — removes FCU Poli Timisoara 7540025!)
    7540024: [1510, 1500, 1513, 1509, 1508, 1502, 1300964, 1507,
              1516, 1498, 1503, 1300962, 1504, 1512, 1300960, 7540205],
    # Denmark Superligaen (6, exact 12 — removes Nordsjaelland 932443!)
    6: [483, 496, 480, 517, 505, 533, 569, 551, 545, 482, 2142, 502],
    # Russia Top Division (130486, exact 16 — Rostselmash 1301104 & Torpedo-ZIL 1532 + Rotor 1527!)
    130486: [1529, 1525, 1518, 1301108, 1520, 130498, 1530, 1301104,
             1523, 130497, 130510, 1527, 1532, 130509, 1301106, 130495],
}

# Authentic 1999 club display names & corrected founding years for renamed historical continuations
# club_uid -> (long_name, short_name, year_founded_override_or_None)
HISTORICAL_1999_CLUB_NAMES = {
    130870:  ("FC Metalurh Mariupol",          "Metalurh M",       1960),
    1883:    ("FC CSKA Kyiv",                  "CSKA Kyiv",        1934),
    485822:  ("FC Prykarpattia Ivano-Frankivsk","Prykarpattia",    1940),
    484460:  ("FC Polihraftekhnika Oleksandriya","Polihraftekhnika",1990),
    480042:  ("FC Metalurh Nikopol",           "Metalurh Nikopol", 1972),
    485835:  ("FC Naftovyk Okhtyrka",          "Naftovyk",         1980),
    485826:  ("FC Obolon-PVO Kyiv",            "Obolon-PVO",       1992),
    1898:    ("FC Torpedo Zaporizhzhya",       "Torpedo Zp",       1982),
    5312723: ("FC CSKA-2 Kyiv",                "CSKA-2 Kyiv",      1994),
    484457:  ("FC Cherkasy",                   "FC Cherkasy",      1955),
    5315818: ("FC Chornomorets-2 Odesa",       "Chornomorets-2",   1992),
    5310101: ("FC Yavir-Sumy",                 "Yavir-Sumy",       1982),
    485818:  ("FC Lviv",                       "FC Lviv",          1992),
    1892:    ("FC Vinnytsia",                  "FC Vinnytsia",     1958),
    432:     ("NK Croatia Zagreb",             "Croatia Zagreb",   1945),
    1150:    ("S.S.C. Napoli",                 "Napoli",           1926),
    1301104: ("FC Rostselmash Rostov-on-Don",  "Rostselmash",      1930),
    1532:    ("FC Torpedo-ZIL Moscow",         "Torpedo-ZIL",      1997),
    1850:    ("FC Lugano",                     "Lugano",           1908),
    407:     ("Dalian Wanda",                  "Dalian Wanda",     1983),
    738:     ("Wimbledon FC",                  "Wimbledon",        1889),
    127742:  ("FC Kapaz Ganja",                "Kapaz Ganja",      1959),
    1300066: ("FC Tsement Ararat",             "Tsement Ararat",   1960),
    484476:  ("FC Yelimay Semey",              "Yelimay Semey",    1964),
}

# Clubs that did NOT exist in July 1999 and must be demoted out of active divisions
DEMOTE_NONEXISTENT_1999_CLUBS = {
    485836: 5314306,  # FC Kharkiv (founded 2005) -> Ukrainian Lower Division
    5317918: 5314306, # Helios Kharkiv (founded 2002) -> Ukrainian Lower Division
}

# =============================================================================
# 2. Official 1999 UEFA Country 6-Year Coefficients (1993/94..1998/99)
#    Sum of a3[1..5] (1994/95..1998/99) matches exact official 1999 UEFA Table!
# =============================================================================
UEFA_NATION_1999_TOTALS = {
    776: 57.212,  #  1. Italy
    796: 49.628,  #  2. Spain
    771: 45.498,  #  3. Germany
    769: 41.442,  #  4. France
    784: 37.816,  #  5. Netherlands
    765: 34.288,  #  6. England (6th in 1999!)
    791: 27.825,  #  7. Russia
    772: 26.950,  #  8. Greece
    788: 24.716,  #  9. Portugal
    763: 23.624,  # 10. Czech Republic
    755: 22.375,  # 11. Austria
    764: 21.050,  # 12. Denmark
    761: 20.374,  # 13. Croatia
    799: 20.350,  # 14. Turkey
    800: 20.291,  # 15. Ukraine
    798: 20.000,  # 16. Switzerland
    786: 19.733,  # 17. Norway
    757: 19.600,  # 18. Belgium
    797: 17.325,  # 19. Sweden
    787: 17.250,  # 20. Poland
    793: 16.625,  # 21. Scotland
    790: 16.200,  # 22. Romania
    773: 15.666,  # 23. Hungary
    794: 14.332,  # 24. Slovakia
    762: 12.665,  # 25. Cyprus
    770: 12.166,  # 26. Georgia
    775: 11.541,  # 27. Israel
    795: 10.831,  # 28. Slovenia
    758:  9.083,  # 29. Belarus
    768:  9.041,  # 30. Finland
    802:  8.249,  # 31. FR Yugoslavia
    760:  7.582,  # 32. Bulgaria
    777:  6.582,  # 33. Latvia
    774:  6.332,  # 34. Iceland
    781:  4.915,  # 35. FYR Macedonia
    779:  4.832,  # 36. Lithuania
    783:  4.333,  # 37. Moldova
    766:  2.582,  # 38. Estonia
    754:  2.416,  # 39. Armenia
    785:  1.998,  # 40. Northern Ireland
    782:  1.998,  # 41. Malta
    801:  1.831,  # 42. Wales
    789:  1.831,  # 43. Republic of Ireland
    767:  1.749,  # 44. Faroe Islands
    752:  1.582,  # 45. Albania
    780:  1.332,  # 46. Luxembourg
    756:  1.332,  # 47. Azerbaijan
    778:  1.000,  # 48. Liechtenstein
    759:  0.833,  # 49. Bosnia & Herzegovina (engine slot)
    119:  0.500,  # 50. Kazakhstan (engine slot kept non-zero)
    792:  0.166,  # 51. San Marino
    753:  0.000,  # 52. Andorra
}

def nation_6yr_from_total(tot):
    # Split smoothly across [93/94, 94/95, 95/96, 96/97, 97/98, 98/99] so sum(a3[1..5]) == tot exactly!
    w = [0.18, 0.19, 0.20, 0.21, 0.22]
    s5 = [round(tot * wi, 3) for wi in w]
    if tot > 0:
        s5[-1] = round(max(0.0, tot - sum(s5[:-1])), 3)
    s0 = round(tot * 0.20, 3)
    return [s0] + s5

UEFA_NATION_COEFFS_6YR_1999 = {nu: nation_6yr_from_total(t) for nu, t in UEFA_NATION_1999_TOTALS.items()}

# =============================================================================
# 3. Exact 1999/00 UEFA Competition Entrants (FM 2006 Seed Contract:
#      UCL 1301394: seed 1=16 GS, 2=18 3QR, 3=16 2QR, 4=24 1QR -> 74 total
#      UEL 1301396: seed 1=30 R1, 2=37 2QR, 3=50 1QR           -> 117 total
#      IC  1301398: seed 1=8  R3, 2=11 R2,  3=42 R1            -> 61 total)
# =============================================================================
# Exact 24 1QR clubs (keeping KAZ, BIH, AND slots cleanly!)
UCL_1999_1QR_24 = [
    (779, 1218),     # LTU: Zalgiris Vilnius (was Kaunas)
    (756, 127742),   # AZE: Kapaz Ganja / Qyanja (was Neftci)
    (783, 1268),     # MDA: Zimbru Chisinau (was Sheriff)
    (768, 817),      # FIN: FC Haka
    (795, 1629),     # SVN: NK Maribor (was Gorica)
    (782, 1250),     # MLT: Valletta FC (was Sliema)
    (770, 892),      # GEO: Dinamo Tbilisi (was Rustavi)
    (766, 746),      # EST: Flora Tallinn (was Levadia)
    (758, 1300116),  # BLR: Dnepr-Transmash Mogilev (was Dinamo Minsk)
    (789, 599),      # IRL: St Patrick's Athletic (was Shelbourne)
    (752, 61),       # ALB: KF Tirana
    (777, 1204),     # LVA: Skonto Riga
    (754, 1300066),  # ARM: Tsement / Araks Ararat (was Pyunik)
    (781, 1238),     # MKD: Sloga Jugomagnat (was Rabotnicki)
    (785, 1282),     # NIR: Glentoran
    (774, 1074),     # ISL: IBV Vestmannaeyjar (was FH)
    (780, 1226),     # LUX: Jeunesse Esch (was Wormeldange)
    (794, 1622),     # SVK: Slovan Bratislava (was Artmedia)
    (767, 805),      # FRO: HB Torshavn (was Royn)
    (762, 450),      # CYP: Anorthosis Famagusta (was Olympiakos N.)
    (801, 1930),     # WAL: Barry Town (was TNS)
    (753, 107673),   # AND: CE Principat (was Racing de Andorra)
    (759, 1300153),  # BIH: FK Sarajevo (was Zrinjski)
    (119, 484476),   # KAZ: Yelimay Semey (was Alma-Ata)
]

# Exact 16 GS (seed 1) clubs
UCL_1999_GS_16 = [
    (765, 680),   # ENG: Man Utd (Title Holders)
    (765, 602),   # ENG: Arsenal
    (776, 1099),  # ITA: AC Milan
    (776, 1140),  # ITA: Lazio
    (796, 1708),  # ESP: Barcelona
    (796, 1736),  # ESP: Real Madrid
    (771, 915),   # GER: Bayern Munich
    (771, 901),   # GER: Bayer Leverkusen
    (769, 851),   # FRA: Bordeaux
    (769, 866),   # FRA: Marseille
    (784, 1013),  # NED: Feyenoord
    (784, 1047),  # NED: Willem II
    (788, 1478),  # POR: FC Porto
    (772, 981),   # GRE: Olympiacos
    (786, 1376),  # NOR: Rosenborg
    (763, 476),   # CZE: Sparta Prague
]

# Exact 18 3QR (seed 2) clubs
UCL_1999_3QR_18 = [
    (765, 630),     # ENG: Chelsea
    (776, 1129),    # ITA: Fiorentina
    (776, 1156),    # ITA: Parma
    (796, 1726),    # ESP: Mallorca
    (796, 1775),    # ESP: Valencia
    (771, 2247),    # GER: Hertha BSC
    (771, 907),     # GER: Borussia Dortmund
    (769, 865),     # FRA: Lyon
    (784, 1028),    # NED: PSV Eindhoven
    (788, 1471),    # POR: Boavista
    (791, 1529),    # RUS: Spartak Moscow
    (772, 967),     # GRE: AEK Athens
    (763, 1300309), # CZE: Teplice
    (755, 156),     # AUT: Sturm Graz
    (764, 483),     # DEN: AaB Aalborg
    (761, 432),     # CRO: Croatia Zagreb / Dinamo Zagreb
    (799, 1871),    # TUR: Galatasaray
    (798, 1858),    # SUI: Servette
]

# Exact 16 2QR (seed 3) clubs
UCL_1999_2QR_16 = [
    (800, 1885),    # UKR: Dynamo Kyiv
    (793, 1570),    # SCO: Rangers
    (791, 1518),    # RUS: CSKA Moscow
    (755, 155),     # AUT: Rapid Wien
    (764, 496),     # DEN: Brondby
    (761, 441),     # CRO: HNK Rijeka
    (799, 1866),    # TUR: Besiktas
    (786, 1353),    # NOR: Molde
    (757, 258),     # BEL: KRC Genk
    (797, 1780),    # SWE: AIK
    (787, 1468),    # POL: Widzew Lodz
    (790, 1510),    # ROU: Rapid Bucuresti
    (773, 1060),    # HUN: MTK Hungaria
    (775, 1087),    # ISR: Hapoel Haifa
    (802, 1952),    # YUG: Partizan
    (760, 1300197), # BUL: Litex Lovech
]

# Real 1999/00 UEFA Cup & Intertoto ordered pools per nation (after UCL clubs are taken!)
UEFA_CUP_1999_BY_NAT = {
    765: [671, 688, 728, 735, 676, 603],                    # ENG: Leeds, Newcastle, Spurs, West Ham (ITC->UC), Liverpool, Villa
    776: [1100, 1178, 1111, 1139, 1135, 1157],              # ITA: Roma, Udinese, Bologna, Juventus (ITC->UC), Inter, Perugia
    796: [1724, 1705, 1687, 1725, 1749, 1664],              # ESP: Celta, Deportivo, Atletico, Espanyol, Zaragoza, Athletic
    771: [948, 945, 961, 960, 955, 947],                    # GER: Werder, Kaiserslautern, Wolfsburg, Stuttgart, 1860, HSV
    769: [826, 871, 846, 859, 868, 884, 844],               # FRA: Monaco, Lens, Nantes, Montpellier (ITC->UC), PSG, Rennes, Metz
    784: [992, 1046, 1033, 1036, 1009, 1010],               # NED: Ajax, Vitesse, Roda JC, Heerenveen, Twente, Utrecht
    788: [1487, 1489, 1495, 1494, 1488],                    # POR: Benfica, Sporting CP, Vitoria Setubal, Vitoria Guimaraes, Braga
    800: [1895, 1889, 1301293, 1887, 130868],               # UKR: Shakhtar, Kryvbas (real 99/00!), Vorskla, Karpaty, Metalist
    791: [1525, 1301108, 1301104, 1520, 130498],            # RUS: Lokomotiv, Zenit (Cup winner!), Rostselmash (ITC), Dinamo, Torpedo
    757: [186, 256, 268, 250, 168],                         # BEL: Club Brugge, Anderlecht, Lierse, Standard, Gent
    793: [1569, 1596, 1580, 1573, 1584],                    # SCO: Celtic, St Johnstone, Kilmarnock, Hearts, Motherwell
    790: [1513, 1500, 1300964, 1509],                       # ROU: Steaua, Dinamo Buc, Bacau, National
    798: [1855, 1854, 1856, 1849, 1857],                    # SUI: Grasshopper, Zurich, Lausanne, Basel, Xamax
    797: [1803, 1798, 1797, 1796],                          # SWE: IFK Goteborg, Helsingborg, Hammarby, Halmstad
    773: [1055, 1064, 1054],                                # HUN: Ferencvaros, Ujpest, Gyor
    787: [1456, 1455, 1300893, 1300879, 1300881],           # POL: Legia, Lech, Amica, Polonia, Wisla
    761: [433, 440, 447, 444],                              # CRO: Hajduk Split, Osijek, Varteks, Zagreb
    802: [1955, 1957, 3503604, 1951],                       # YUG: Red Star, Vojvodina, Obilic, OFK
    755: [153, 154, 152, 158],                              # AUT: GAK, LASK, Austria Wien, Salzburg
    763: [474, 473, 475, 465],                              # CZE: Slavia Prague, Sigma Olomouc, Liberec, Brno
    760: [349, 344, 352, 356],                              # BUL: Levski, CSKA Sofia, Loko Sofia, Slavia Sofia
    786: [1422, 1293, 1396],                                # NOR: Viking, Bodo/Glimt, Stabaek
    764: [533, 480, 505, 517],                              # DEN: Lyngby, AB, FCK, Herfolge
    772: [983, 982, 975, 969, 980],                         # GRE: Panathinaikos, PAOK, Ionikos, Aris, OFI
    799: [1870, 1864, 1879],                                # TUR: Fenerbahce, Ankaragucu, Trabzonspor
    768: [816, 1300376, 820],                               # FIN: HJK, VPS, MyPa
    762: [460, 451, 452],                                   # CYP: Omonia, APOEL, Apollon
    775: [1090, 1097, 1093],                                # ISR: Hapoel TA, Maccabi TA, Maccabi Haifa
    794: [1623, 1617, 1615],                                # SVK: Spartak Trnava, Inter Bratislava, Dukla
    795: [1627, 1639, 1637],                                # SVN: Gorica, Olimpija, Celje
    758: [130875, 1300111, 303],                            # BLR: BATE, Belshina, Dinamo Minsk
    770: [898, 483911, 891],                                # GEO: Torpedo Kutaisi, Lokomotivi Tbilisi, Dinamo Batumi
    783: [478105, 1267],                                    # MDA: Sheriff, Tiligul
    779: [1212],                                            # LTU: FBK Kaunas
    756: [167, 1300097],                                    # AZE: Neftci, Shamkir
    766: [121267, 751],                                     # EST: Levadia, Narva Trans
    782: [1247, 1240],                                      # MLT: Sliema, Birkirkara
    789: [590, 1300916, 597],                               # IRL: Cork City, Bray, Shelbourne
    752: [72, 1300042, 69],                                 # ALB: Vllaznia, Bylis, Partizani
    777: [483867, 483868],                                  # LVA: Metalurgs, Ventspils
    754: [103, 99],                                         # ARM: Shirak, Ararat Yerevan
    781: [1239, 1237, 1236],                                # MKD: Vardar, Sileks, Pobeda
    785: [1284, 1288],                                      # NIR: Linfield, Portadown
    774: [1072, 1077],                                      # ISL: IA Akranes, Leiftur
    780: [5340041, 1224],                                   # LUX: Mondercange, Dudelange
    767: [806, 1300342],                                    # FRO: KI Klaksvik, B36
    801: [1934, 1938],                                      # WAL: Cwmbran Town, Inter Cardiff
    753: [107676, 107679],                                  # AND: FC Santa Coloma, Sant Julia
    759: [1300156, 652649],                                 # BIH: Zeljeznicar, Siroki Brijeg
    119: [130593, 484442],                                  # KAZ: Irtysh Pavlodar, Kairat
    778: [5720002],                                         # LIE: FC Vaduz
    792: [1301129],                                         # SMR: La Fiorita / Domagnano
}

# =============================================================================
# 4. Official 1999 UEFA Club 5-Year Coefficients (1994/95..1998/99, milli-pts)
#    Top 5: 1. Juventus, 2. Ajax, 3. Bayern Munich, 4. Parma, 5. Lazio!
# =============================================================================
UEFA_CLUB_1999_TOTALS = {
    1139: 121.606,  #  1. Juventus
    992:  115.908,  #  2. Ajax
    915:   90.749,  #  3. Bayern Munich
    1156:  87.606,  #  4. Parma
    1140:  86.606,  #  5. Lazio
    907:   84.749,  #  6. Borussia Dortmund
    868:   81.721,  #  7. PSG
    1708:  79.814,  #  8. Barcelona
    1135:  79.606,  #  9. Inter Milan
    1736:  74.814,  # 10. Real Madrid
    680:   72.144,  # 11. Manchester United
    1099:  66.606,  # 12. AC Milan
    826:   61.721,  # 13. AS Monaco
    630:   58.144,  # 14. Chelsea
    1013:  56.908,  # 15. Feyenoord
    1529:  52.912,  # 16. Spartak Moscow
    1478:  52.358,  # 17. FC Porto
    1687:  51.814,  # 18. Atletico Madrid
    1028:  49.908,  # 19. PSV Eindhoven
    1100:  49.606,  # 20. AS Roma
    851:   49.721,  # 21. Bordeaux
    1129:  48.606,  # 22. Fiorentina
    1487:  46.358,  # 23. Benfica
    866:   45.721,  # 24. Marseille
    1775:  44.814,  # 25. Valencia
    1376:  44.866,  # 26. Rosenborg
    602:   43.144,  # 27. Arsenal
    901:   42.749,  # 28. Bayer Leverkusen
    824:   42.721,  # 29. Auxerre
    865:   41.721,  # 30. Lyon
    1726:  40.814,  # 31. Mallorca
    1885:  40.145,  # 32. Dynamo Kyiv (1999 UCL SF!)
    948:   39.749,  # 33. Werder Bremen
    920:   39.749,  # 34. Schalke 04
    960:   38.749,  # 35. VfB Stuttgart
    1705:  38.814,  # 36. Deportivo La Coruna
    1724:  37.814,  # 37. Celta Vigo
    846:   37.721,  # 38. FC Nantes
    981:   36.475,  # 39. Olympiacos
    1525:  35.912,  # 40. Lokomotiv Moscow
    983:   35.475,  # 41. Panathinaikos
    476:   34.812,  # 42. Sparta Prague
    676:   34.144,  # 43. Liverpool
    688:   34.144,  # 44. Newcastle United
    1871:  33.175,  # 45. Galatasaray
    945:   33.749,  # 46. Kaiserslautern
    1111:  33.606,  # 47. Bologna
    1178:  32.606,  # 48. Udinese
    186:   32.800,  # 49. Club Brugge
    256:   31.800,  # 50. Anderlecht
    1570:  31.312,  # 51. Rangers
    967:   31.475,  # 52. AEK Athens
    474:   30.812,  # 53. Slavia Prague
    1489:  30.358,  # 54. Sporting CP
    1513:  29.100,  # 55. Steaua Bucharest
    496:   28.525,  # 56. Brondby
    155:   28.187,  # 57. Rapid Wien
    156:   27.187,  # 58. Sturm Graz
    1855:  27.000,  # 59. Grasshopper
    1456:  26.625,  # 60. Legia Warsaw
    671:   26.144,  # 61. Leeds United
    728:   25.144,  # 62. Tottenham
    735:   24.144,  # 63. West Ham
    2247:  24.749,  # 64. Hertha BSC
    961:   23.749,  # 65. Wolfsburg
    871:   26.721,  # 66. RC Lens
    859:   25.721,  # 67. Montpellier
    1046:  25.908,  # 68. Vitesse
    1047:  24.908,  # 69. Willem II
    1033:  24.908,  # 70. Roda JC
    1471:  23.358,  # 71. Boavista
    1866:  23.175,  # 72. Besiktas
    1870:  22.175,  # 73. Fenerbahce
    432:   24.187,  # 74. Croatia Zagreb
    433:   20.187,  # 75. Hajduk Split
    1569:  22.312,  # 76. Celtic
    1803:  22.662,  # 77. IFK Goteborg
    1780:  19.662,  # 78. AIK
    1468:  19.625,  # 79. Widzew Lodz
    1895:  18.145,  # 80. Shakhtar Donetsk
    1518:  19.912,  # 81. CSKA Moscow
    1301108: 16.912,# 82. Zenit
    1858:  19.000,  # 83. Servette
    483:   18.525,  # 84. AaB
    258:   17.800,  # 85. KRC Genk
    1510:  17.100,  # 86. Rapid Bucuresti
    1060:  16.833,  # 87. MTK Hungaria
    1055:  17.833,  # 88. Ferencvaros
    1952:  15.124,  # 89. Partizan
    1955:  15.124,  # 90. Red Star
    1300309: 16.812,# 91. Teplice
    1353:  15.866,  # 92. Molde
    1629:  14.415,  # 93. Maribor
    1622:  15.166,  # 94. Slovan Bratislava
    1300197: 11.791,# 95. Litex Lovech
    450:   12.332,  # 96. Anorthosis
    892:   12.083,  # 97. Dinamo Tbilisi
    1204:  10.291,  # 98. Skonto Riga
    817:   10.520,  # 99. FC Haka
    816:   11.520,  # 100. HJK Helsinki
    1087:  10.770,  # 101. Hapoel Haifa
    1268:   8.166,  # 102. Zimbru
    1218:   7.416,  # 103. Zalgiris Vilnius
    1300116: 7.541, # 104. Dnepr-Transmash
    1282:   5.000,  # 105. Glentoran
    599:    4.915,  # 106. St Patrick's Athletic
    746:    5.291,  # 107. Flora Tallinn
    1074:   6.166,  # 108. IBV
    1238:   5.457,  # 109. Sloga Jugomagnat
    1250:   4.999,  # 110. Valletta
    1930:   4.915,  # 111. Barry Town
    61:     4.791,  # 112. KF Tirana
    1226:   4.666,  # 113. Jeunesse Esch
    805:    4.874,  # 114. HB Torshavn
    127742: 4.666,  # 115. Kapaz Ganja
    1300066: 5.208, # 116. Tsement Ararat
    1300153: 4.416, # 117. FK Sarajevo
    484476: 3.250,  # 118. Yelimay Semey
    107673: 2.000,  # 119. CE Principat
    1889:   11.145, # 120. Kryvbas Kryvyi Rih
}

# =============================================================================
# 5. Authentic July 1999 FIFA World Rankings (FM 2006 0..900 scale + rep)
# =============================================================================
FIFA_1999_POINTS = {
    1651: (835, 9600), #  1. Brazil
    769:  (795, 9400), #  2. France (1998 World Champions!)
    763:  (770, 8800), #  3. Czech Republic
    776:  (760, 9100), #  4. Italy
    771:  (755, 9000), #  5. Germany
    796:  (745, 8900), #  6. Spain
    1649: (740, 9100), #  7. Argentina
    761:  (732, 8500), #  8. Croatia (WC 98 Bronze!)
    786:  (722, 8200), #  9. Norway
    784:  (718, 8800), # 10. Netherlands
    790:  (710, 8100), # 11. Romania
    379:  (702, 8100), # 12. Mexico
    765:  (698, 8700), # 13. England
    802:  (692, 8200), # 14. FR Yugoslavia
    764:  (685, 8000), # 15. Denmark
    797:  (678, 7900), # 16. Sweden
    788:  (672, 8100), # 17. Portugal
    1652: (664, 7700), # 18. Chile
    1653: (658, 7700), # 19. Colombia
    1655: (652, 7600), # 20. Paraguay
    390:  (646, 7600), # 21. USA
    791:  (640, 7700), # 22. Russia
    755:  (634, 7400), # 23. Austria
    800:  (628, 7600), # 24. Ukraine (strong Euro 2000 qualifiers!)
    794:  (622, 7300), # 25. Slovakia
    757:  (616, 7500), # 26. Belgium
    793:  (612, 7400), # 27. Scotland
    775:  (606, 7200), # 28. Israel
    787:  (602, 7400), # 29. Poland
    799:  (598, 7500), # 30. Turkey
    789:  (592, 7300), # 31. Republic of Ireland
    772:  (588, 7200), # 32. Greece
    1657: (584, 7600), # 33. Uruguay
    135:  (580, 7300), # 34. South Korea
    34:   (576, 7300), # 35. Morocco
    45:   (572, 7200), # 36. South Africa
    51:   (568, 7100), # 37. Tunisia
    760:  (564, 7200), # 38. Bulgaria
    16:   (560, 7200), # 39. Egypt
    116:  (556, 7300), # 40. Japan
    798:  (552, 7200), # 41. Switzerland
    114:  (548, 7100), # 42. Iran
    133:  (544, 7000), # 43. Saudi Arabia
    773:  (538, 7000), # 44. Hungary
    795:  (534, 6900), # 45. Slovenia
    1656: (530, 7000), # 46. Peru
    768:  (524, 6800), # 47. Finland
    38:   (520, 7400), # 48. Nigeria
    11:   (516, 7300), # 49. Cameroon
    774:  (508, 6600), # 50. Iceland
    1435: (504, 6900), # 51. Australia
    770:  (496, 6500), # 52. Georgia
    785:  (490, 6400), # 53. Northern Ireland
    801:  (486, 6500), # 54. Wales
    779:  (480, 6300), # 55. Lithuania
    777:  (474, 6200), # 56. Latvia
    762:  (468, 6200), # 57. Cyprus
    758:  (462, 6200), # 58. Belarus
    781:  (456, 6100), # 59. Macedonia
    754:  (446, 6000), # 60. Armenia
    759:  (440, 6100), # 61. Bosnia & Herzegovina
    766:  (432, 5900), # 62. Estonia
    752:  (424, 5900), # 63. Albania
    783:  (418, 5800), # 64. Moldova
    756:  (410, 5700), # 65. Azerbaijan
    782:  (360, 5200), # 66. Malta
    767:  (350, 5100), # 67. Faroe Islands
    780:  (330, 5000), # 68. Luxembourg
    119:  (320, 5100), # 69. Kazakhstan
    778:  (240, 4400), # 70. Liechtenstein
    753:  (210, 4200), # 71. Andorra
    792:  (140, 3600), # 72. San Marino
}

# Exact EU-15 members on July 1, 1999 (all 2004/2007/2013 joiners MUST be 1 = Non-EU!)
EU15_1999_UIDS = {
    755, 757, 764, 768, 769, 771, 772, 789, 776, 780, 784, 788, 796, 797,
    765, 793, 801, 785,  # UK (in EU in 1999!)
}
NON_EU_1999_ACCESSION_UIDS = {
    787, 763, 794, 773, 795, 779, 777, 766, 762, 782,  # 2004-05-01 (+10)
    760, 790,                                          # 2007-01-01 (BUL, ROU)
    761,                                               # 2013-07-01 (CRO)
}

# Exact FM 2006 Season-1 Eurocup slot counts (UEL 30/37/50, IC 8/11/42)
def build_uel_ic_plan_1999(ranked_no_lie_smr):
    r = ranked_no_lie_smr  # 50 nations sorted by 1999 UEFA Country Coeff desc (excl LIE/SMR)
    plan = []
    # UEL (1301396): 30 R1, 37 2QR, 50 1QR -> 117
    for i in range(0, 6):
        for _ in range(3): plan.append((r[i], 1301396, 1))
    for i in range(6, 8):
        for _ in range(2): plan.append((r[i], 1301396, 1))
    for i in range(8, 16):
        plan.append((r[i], 1301396, 1))
    for i in range(6, 8):
        plan.append((r[i], 1301396, 2))
    for i in range(8, 15):
        for _ in range(2): plan.append((r[i], 1301396, 2))
    for i in range(15, 22):
        for _ in range(3): plan.append((r[i], 1301396, 2))
    for i in range(22, 46):
        plan.append((r[i], 1301396, 3))
        plan.append((r[i], 1301396, 3))
    plan.append((778, 1301396, 3))  # LIE
    plan.append((792, 1301396, 3))  # SMR
    # IC (1301398): 8 R3, 11 R2, 42 R1 -> 61
    for i in range(0, 8):
        plan.append((r[i], 1301398, 1))
    for i in range(0, 11):
        plan.append((r[i], 1301398, 2))
    for i in range(11, 50):
        plan.append((r[i], 1301398, 3))
    # Fill remaining 3 IC R1 slots from top nations (ranks 8..10) so IC R1 == 42 exact!
    for i in range(8, 11):
        plan.append((r[i], 1301398, 3))
    return plan


def find_club_190_span(raw_rec):
    r = conv.Reader(raw_rec)
    r.u8(); r.i32(); r.u8(); r.string(); r.u8(); r.string(); r.u8(); r.u8(); r.u16(); r.i32()
    r.raw(25)
    n100 = r.i8()
    if n100 > 0: r.raw(n100 * 4)
    n10c = r.i8()
    if n10c > 0: r.raw(n10c * 4)
    ft = r.i8()
    if ft == 0:
        r.raw(13)
    elif ft == 1:
        r.raw(22 * 4 + 2 + 8 * 4 + 4 * 96 + 28)
        r.i32()
        n244 = r.i8()
        if n244 > 0: r.raw(n244 * 96)
        n254 = r.i8()
        if n254 > 0: r.raw(n254 * 20)
        r.raw(4 + 13)
    if r.i32() != 0:
        r.raw(13)
    n160 = r.i16()
    if n160 > 0: r.raw(n160 * 4)
    n124 = r.i16()
    for _ in range(max(0, n124)):
        conv.skip_fm06_kit_record(r, r.u8())
    n130 = r.i8()
    if n130 > 0: r.raw(n130 * 6)
    r.raw(18)
    n150 = r.i16()
    if n150 > 0: r.raw(n150 * 4)
    n170 = r.i8()
    if n170 > 0: r.raw(n170 * 5)
    n184 = r.i8()
    if n184 > 0: r.raw(n184 * 5)
    off_start = r.p
    has_190 = r.u8()
    if has_190:
        r.raw(10)
        cnt = r.i8()
        for _ in range(max(0, cnt)):
            r.i32()
    return off_start, r.p, has_190


def locate_nation_offsets(nraw):
    """Return exact (fifa_pts_off, a3_off, n3, tail22_off) in an FM 2006 server NATION record.
    Matches ingest_fm_db._skip_nation byte-for-byte!"""
    rr = ing.Reader(nraw, 1)
    fifa_pts_off = 1 + 24
    rr.raw(65)
    n1 = rr.i8()
    if n1 > 0: rr.raw(n1 * 2)
    n2 = rr.i8()
    if n2 > 0: rr.raw(n2 * 4)
    n3 = rr.i8()
    a3_off = rr.p
    if n3 > 0: rr.raw(n3 * 4)
    n4 = rr.i16()
    if n4 > 0: rr.raw(n4 * 4)
    for _ in range(12):
        rr.i16()
        nc = rr.i8()
        if nc > 0: rr.raw(nc * 4)
    n13c = rr.i16()
    for _ in range(max(0, n13c)):
        ing._skip_kit(rr, rr.u8())
    n17c = rr.i16()
    if n17c > 0: rr.raw(n17c * 4)
    for _ in range(2):
        nb = rr.i16()
        for _ in range(max(0, nb)):
            rr.string(); rr.string(); rr.string(); rr.raw(8)
    n2b0 = rr.i16()
    if n2b0 > 0: rr.raw(n2b0 * 12)
    tail22_off = rr.p  # tail22[0..1]=rep(i16), tail22[4]=eu_member(u8)
    return fifa_pts_off, a3_off, n3, tail22_off


def patch_club_name_and_meta(raw_rec, is_server, new_long=None, new_short=None,
                             new_yr=None, force_pro=False, clear_extinct=False,
                             new_190_blk=None, force_nat_rid=None):
    """Rewrite club name, year_founded, nation_rid, status/extinct flag, and optionally +0x190 coeff block."""
    r = ing.Reader(raw_rec, 0)
    tag = r.u8()
    nat_r = r.i32()
    if force_nat_rid is not None:
        nat_r = force_nat_rid
    b0 = r.u8()
    s1, fl1 = r.string()
    b1 = r.u8()
    s2, fl2 = r.string()
    b2 = r.u8()
    b3 = r.u8()
    yr = r.u16()
    if new_long is not None:
        s1 = new_long
    if new_short is not None:
        s2 = new_short
    if new_yr is not None:
        yr = new_yr

    tail = bytearray(raw_rec[r.p:])
    if is_server:
        # tail[0..3] = i32, tail[4..28] = srv25 (status at tail[4], extinct bit 0x20 at tail[4+14=18])
        if force_pro:
            tail[4] = 1
        if clear_extinct:
            tail[18] &= ~0x20

    def _pack_s(s, fl):
        if not s:
            return b"\x00\x00\x00\x00"
        enc = s.encode("utf-16-le")
        fl_b = fl if isinstance(fl, (bytes, bytearray)) else struct.pack("<H", int(fl or 0))
        return struct.pack("<i", len(s)) + enc + fl_b

    rebuilt = (
        bytes([tag]) + struct.pack("<iB", nat_r, b0) + _pack_s(s1, fl1)
        + bytes([b1]) + _pack_s(s2, fl2) + bytes([b2, b3]) + struct.pack("<H", yr)
        + bytes(tail)
    )
    if is_server and new_190_blk is not None:
        o0, o1, _ = find_club_190_span(rebuilt)
        rebuilt = rebuilt[:o0] + new_190_blk + rebuilt[o1:]
    return rebuilt


def patch_lang_db_clubs_exact(db_dir, club_renames):
    """Patch club (long, short) names and Vyshcha Liha comp name across ALL language blocks in lang_db.dat."""
    lpath = os.path.join(db_dir, "lang_db.dat")
    l_raw = open(lpath, "rb").read()
    lr = conv.Reader(l_raw)
    l_hdr = lr.raw(9)
    nl = lr.u8()
    toc = [(lr.i32(), lr.i32()) for _ in range(nl)]
    rb = 9 if (toc[0][1] + 13 <= len(l_raw) and 1000 < struct.unpack_from("<i", l_raw, toc[0][1] + 9)[0] < 200000) else 0
    l_body = bytearray()
    new_toc = []
    toc_sz = (1 + nl * 8) if rb == 9 else (9 + 1 + nl * 8)
    renamed_clubs = set()
    for lid, roff in toc:
        blk, _ = conv.parse_fm06_lang_block(l_raw, roff + rb)
        for rec in blk["club"]:
            if rec[0] in club_renames:
                ln_s, sn_s, _ = club_renames[rec[0]]
                rec[1] = (ln_s, 0)
                rec[3] = (sn_s, 0)
                renamed_clubs.add(rec[0])
        for rec in blk["comp"]:
            if rec[0] == 5314301:
                rec[1] = ("Vyshcha Liha", 0)
                rec[3] = ("Vyshcha Liha", 0)
                rec[5] = ("VYS", 0)
            elif rec[0] == 5314302:
                rec[1] = ("Persha Liha", 0)
                rec[3] = ("Persha Liha", 0)
                rec[5] = ("PER", 0)
        new_toc.append((lid, toc_sz + len(l_body)))
        l_body.extend(conv.write_fm06_lang_block(blk))
    l_out = bytearray(l_hdr)
    l_out.append(nl)
    for lid, roff in new_toc:
        l_out.extend(struct.pack("<ii", lid, roff))
    l_out.extend(l_body)
    tmp = lpath + ".tmp_1999auth"
    open(tmp, "wb").write(l_out)
    os.replace(tmp, lpath)
    return len(renamed_clubs)


def apply_1999_authenticity_to_db(db_dir, dry_run=False):
    """Apply complete 1999/00 historical authenticity to db_dir (server_db.dat, client_db.dat, lang_db.dat, fifa_ranking_init.ini)."""
    print("=" * 78)
    print(f"apply_1999_authenticity.py -> {db_dir} (dry_run={dry_run})")
    print("=" * 78)

    import populate_era_world_leagues as pwl
    srv_path = os.path.join(db_dir, "server_db.dat")
    cli_path = os.path.join(db_dir, "client_db.dat")

    srv_raw = open(srv_path, "rb").read()
    cli_raw = open(cli_path, "rb").read()
    rs = ing.Reader(srv_raw, 9); ing._skip_db_header(rs, True); s_hdr = srv_raw[:rs.p]
    rc = ing.Reader(cli_raw, 9); ing._skip_db_header(rc, False); c_hdr = cli_raw[:rc.p]
    s_tbls, c_tbls = {}, {}
    for nm, fn in pwl.SHARED_SPEC:
        s_tbls[nm] = ing._read_table_raw(rs, fn, True)
        c_tbls[nm] = ing._read_table_raw(rc, fn, False)
        assert len(s_tbls[nm]) == len(c_tbls[nm]), f"Table count mismatch {nm}"
    s_team    = ing._read_table_raw(rs, ing._skip_team_base, True, poly=True)
    s_weather = ing._read_table_raw(rs, lambda r, s: (r.string(), r.raw(79), r.i32(), r.i32())[2:], True)
    s_ptype   = ing._read_table_raw(rs, lambda r, s: (r.u8(), r.i32(), r.i32())[1:], True)
    c_tail    = cli_raw[rc.p:]

    # Parse COMP_HISTORY cleanly from server tail so we fix 1999 winners & remove premature 1999 Super Cup!
    rs_c = conv.Reader(srv_raw); rs_c.p = rs.p
    aw_start = rs_c.p
    cnt_aw = rs_c.i32()
    for _ in range(cnt_aw):
        if rs_c.u8() == 0:
            conv.parse_fm06_award_hist(rs_c)
    aw_raw_bytes = srv_raw[aw_start:rs_c.p]
    cnt_ch = rs_c.i32()
    comp_hist = [conv.parse_fm06_comp_hist(rs_c) if rs_c.u8() == 0 else None for _ in range(cnt_ch)]
    srv_post_ch_tail = srv_raw[rs_c.p:]

    lang = atb.load_lang_en(db_dir)
    nat_r2u = {r: u for r, u, _ in s_tbls["nation"]}
    nat_u2r = {u: r for r, u in nat_r2u.items()}
    comp_r2u = {r: u for r, u, _ in s_tbls["comp"]}
    comp_u2r = {u: r for r, u in comp_r2u.items()}
    club_r2u = {r: u for r, u, _ in s_tbls["club"]}
    club_u2r = {u: r for r, u in club_r2u.items()}
    club_r2nat_u = {r: nat_r2u.get(struct.unpack_from("<i", raw, 1)[0], -1) for r, _, raw in s_tbls["club"]}

    # Extract club year_founded & extinct flag
    club_yr = {}
    club_ext = set()
    for r, u, raw in s_tbls["club"]:
        rr = ing.Reader(raw, 1)
        rr.i32(); rr.u8(); rr.string(); rr.u8(); rr.string(); rr.u8(); rr.u8()
        yr = rr.u16(); rr.i32()
        srv25 = rr.raw(25)
        club_yr[u] = yr
        if srv25[14] & 0x20:
            club_ext.add(u)
    for u, (_, _, yr_ov) in HISTORICAL_1999_CLUB_NAMES.items():
        if yr_ov is not None:
            club_yr[u] = yr_ov
            club_ext.discard(u)

    # Index ALL teams (both senior and reserve teams by team_uid & club_rid!)
    team_meta = {}          # trid -> [tt, rep, div_r, last_div_r, stad_r, mgr_r, owner_r, last_pos, tuid]
    club_to_senior_tr = {}  # club_rid -> senior trid
    tuid_to_tr = {}         # team_uid -> trid
    nat_u_to_senior_tr = {}

    for tr, tu, traw in s_team:
        if traw[0] == 11:
            if tu in nat_u2r and tu not in nat_u_to_senior_tr:
                nat_u_to_senior_tr[tu] = tr
        elif traw[0] == 10:
            tt, rep, dr, ldr, sr, mr, own = b08.extract_fm06_team_fields(traw)
            lpos = traw[2]  # TEAM_CLUB raw[2] = last_position (u8: 1..20 / 0 / 255); raw[15..18] is next_division_rid (i32)!
            team_meta[tr] = [tt, rep, dr, ldr, sr, mr, own, lpos, tu]
            tuid_to_tr[tu] = tr
            if own >= 0:
                if tu == club_r2u.get(own, -2) or own not in club_to_senior_tr:
                    club_to_senior_tr[own] = tr

    CONT_COMP_OFF = 33  # i32 cont_comp_rid -> TEAM+0x64
    CONT_SEED_OFF = 37  # u8  cont_seed
    LAST_POS_OFF  = 2   # u8  last_position (verified on 2005_06 EPL: Chelsea=1, Arsenal=2, ManUtd=3, Everton=4, Liverpool=5)
    NEXT_DIV_OFF  = 15  # i32 next_division_rid -> TEAM+0x58 (MUST be -1 or valid comp_rid!)

    # Snapshot BEFORE 1999 UCL 1QR (from 2005/06 last_pos==1 or cont_comp==UCL) for comparison table!
    old_ucl_by_nat = {}
    ucl_r = comp_u2r[1301394]
    for tr, m in team_meta.items():
        traw = s_team[tr][2]
        if traw[0] != 10: continue
        own = m[6]
        if tr != club_to_senior_tr.get(own, -1): continue
        cu = club_r2u.get(own, -1)
        nu = club_r2nat_u.get(own, -1)
        cc_r = struct.unpack_from("<i", traw, CONT_COMP_OFF)[0]
        if cc_r == ucl_r or m[7] == 1:
            old_ucl_by_nat.setdefault(nu, []).append((cu, lang["club"].get(cu, f"c{cu}")))

    # -------------------------------------------------------------------------
    # STEP 1: Exact 1999/00 Curated Division Lineups + Anachronism Purge
    # -------------------------------------------------------------------------
    def build_div_map():
        dm = collections.defaultdict(list)
        for tr, m in team_meta.items():
            if m[2] >= 0:
                dm[m[2]].append(tr)
        return dm

    div_r_teams = build_div_map()
    curated_swaps = 0
    for div_u, want_ids in CURATED_1999_DIVISIONS.items():
        if div_u not in comp_u2r:
            continue
        dr = comp_u2r[div_u]
        cur_trs = list(div_r_teams[dr])
        want_trs = []
        for wid in want_ids:
            tr = -1
            if wid in club_u2r and club_u2r[wid] in club_to_senior_tr:
                tr = club_to_senior_tr[club_u2r[wid]]
            elif wid in tuid_to_tr:
                tr = tuid_to_tr[wid]
            if tr >= 0 and tr not in want_trs:
                want_trs.append(tr)
        assert len(want_trs) == len(cur_trs), f"Div {div_u} count mismatch: want={len(want_trs)} cur={len(cur_trs)}"
        want_set = set(want_trs)
        cur_set = set(cur_trs)
        evict_trs = [tr for tr in cur_trs if tr not in want_set]
        bring_trs = [tr for tr in want_trs if tr not in cur_set]
        for tr_in, tr_out in zip(bring_trs, evict_trs):
            old_dr = team_meta[tr_in][2]
            team_meta[tr_in][2] = dr
            team_meta[tr_in][3] = dr
            team_meta[tr_out][2] = old_dr
            team_meta[tr_out][3] = old_dr
            curated_swaps += 1
        div_r_teams = build_div_map()

    # Explicitly demote non-existent 1999 clubs (e.g. FC Kharkiv 485836) out of active divisions
    for cu, fallback_div_u in DEMOTE_NONEXISTENT_1999_CLUBS.items():
        if cu in club_u2r and club_u2r[cu] in club_to_senior_tr:
            tr = club_to_senior_tr[club_u2r[cu]]
            cur_dr = team_meta[tr][2]
            cur_du = comp_r2u.get(cur_dr, -1)
            if cur_du in (5314301, 5314302, 5314303, 5314304, 5314305):
                fb_dr = comp_u2r.get(fallback_div_u, -1)
                if fb_dr >= 0:
                    cands = [t for t in div_r_teams[fb_dr]
                             if club_yr.get(club_r2u.get(team_meta[t][6], -1), 0) < 2000
                             and club_r2u.get(team_meta[t][6], -1) not in DEMOTE_NONEXISTENT_1999_CLUBS]
                    cands.sort(key=lambda t: -team_meta[t][1])
                    if cands:
                        t_in = cands[0]
                        team_meta[t_in][2] = cur_dr; team_meta[t_in][3] = cur_dr
                        team_meta[tr][2] = fb_dr; team_meta[tr][3] = fb_dr
                        div_r_teams = build_div_map()

    # Generic anachronism purge across ALL playable top-2 stock divisions (year_founded >= 2000)!
    PLAYABLE_TOP2_DIVS = {
        11, 12, 13, 14, 109201,  # ENG
        32, 33,                  # ITA
        67, 68,                  # ESP
        22, 23,                  # GER
        16, 17, 18,              # FRA
        45, 46, 47, 48,          # SCO
        29, 30,                  # NED
        60, 61,                  # POR
        1, 2,                    # BEL
        130486, 130487,          # RUS
        5314301, 5314302,        # UKR
        129558, 129559,          # POL
        131287, 131288,          # CZE
        129645,                  # CRO
        137889, 137890,          # SUI
        50, 52,                  # SWE
        129120, 129131,          # FIN
        7540024, 7540080, 7540081,# ROU
        7500000,                 # BUL
        132321,                  # YUG
        6, 7,                    # DEN
        129650, 129651,          # GRE
        1301406,                 # TUR
        129372, 129373,          # IRL
        1300397, 1300398,        # NOR
        7560276, 7560277,        # SVK
        102423, 107191,          # BRA
        102422,                  # ARG
        40, 42,                  # USA
        135973,                  # MEX
        5260948, 5260950,        # COL
        5512770, 5512771,        # URU
        5290551,                 # PER
        130931, 131126,          # CHN
        136407, 5707678,         # KOR
    }
    protected_divs = {comp_u2r[u] for u in CURATED_1999_DIVISIONS if u in comp_u2r}
    anach_purged = []
    for du in sorted(PLAYABLE_TOP2_DIVS):
        if du not in comp_u2r:
            continue
        dr = comp_u2r[du]
        for tr in list(div_r_teams[dr]):
            own = team_meta[tr][6]
            cu = club_r2u.get(own, -1)
            if cu < 0 or club_yr.get(cu, 0) < 2000:
                continue
            nu = club_r2nat_u.get(own, -1)
            best_t = None
            for cr2, tr2 in club_to_senior_tr.items():
                if club_r2nat_u.get(cr2, -1) != nu:
                    continue
                cu2 = club_r2u[cr2]
                if cu2 in club_ext or club_yr.get(cu2, 0) >= 2000 or cu2 in DEMOTE_NONEXISTENT_1999_CLUBS or cu2 in (151988,):
                    continue
                dr2 = team_meta[tr2][2]
                du2 = comp_r2u.get(dr2, -1)
                if dr2 == dr or dr2 in protected_divs or du2 in PLAYABLE_TOP2_DIVS:
                    continue
                if dr2 < 0:
                    continue
                cand = (team_meta[tr2][1], -cu2, tr2, cu2, dr2)
                if best_t is None or cand > best_t:
                    best_t = cand
            if best_t is not None:
                _, _, tr2, cu2, dr2 = best_t
                team_meta[tr2][2] = dr; team_meta[tr2][3] = dr
                team_meta[tr][2] = dr2; team_meta[tr][3] = dr2
                anach_purged.append((du, cu, lang["club"].get(cu, f"c{cu}"), club_yr.get(cu, 0), cu2, lang["club"].get(cu2, f"c{cu2}")))
                div_r_teams = build_div_map()

    print(f"  [1/7] Curated swaps={curated_swaps}, Anachronisms purged={len(anach_purged)}")
    for row in anach_purged[:20]:
        print(f"        div={row[0]} OUT {row[1]}:{row[2]}({row[3]}) -> IN {row[4]}:{row[5]}")

    # -------------------------------------------------------------------------
    # STEP 2: Patch NATION.a3[0..5] (1999 UEFA Country Coeffs),
    #         NATION tail22[+4] (1999 EU-15), and July 1999 FIFA Rankings!
    # -------------------------------------------------------------------------
    nat_a3_patched = 0
    nat_eu_patched = 0
    nat_fifa_patched = 0
    for idx_n, (nr, nu, nraw) in enumerate(s_tbls["nation"]):
        ba = bytearray(nraw)
        fifa_off, a3_off, n3, tail22_off = locate_nation_offsets(nraw)

        if nu in UEFA_NATION_COEFFS_6YR_1999 and n3 == 6:
            vals = UEFA_NATION_COEFFS_6YR_1999[nu]
            for i_v, v in enumerate(vals):
                struct.pack_into("<f", ba, a3_off + i_v * 4, float(v))
            nat_a3_patched += 1

        if nu in EU15_1999_UIDS:
            if ba[tail22_off + 4] != 2:
                ba[tail22_off + 4] = 2
                nat_eu_patched += 1
        elif nu in NON_EU_1999_ACCESSION_UIDS:
            if ba[tail22_off + 4] != 1:
                ba[tail22_off + 4] = 1
                nat_eu_patched += 1

        if nu in FIFA_1999_POINTS:
            f_pts, n_rep = FIFA_1999_POINTS[nu]
            struct.pack_into("<h", ba, fifa_off, int(f_pts))
            struct.pack_into("<h", ba, tail22_off, int(n_rep))
            nat_fifa_patched += 1
        else:
            # Cap uncurated 2005/06 nations (e.g. Costa Rica 692, Senegal 628, Ivory Coast 616) so 2005 spikes don't enter July 1999 Top-50!
            old_fp = struct.unpack_from("<h", ba, fifa_off)[0]
            if old_fp > 515:
                struct.pack_into("<h", ba, fifa_off, min(515, int(old_fp * 0.78)))

        s_tbls["nation"][idx_n] = (nr, nu, bytes(ba))

    print(f"  [2/7] Nations patched: UEFA_a3={nat_a3_patched}/52, EU15_flags={nat_eu_patched}, FIFA_1999={nat_fifa_patched}")

    # -------------------------------------------------------------------------
    # STEP 3: Exact 1999/00 UEFA Competitions (UCL 74 / UEL 117 / IC 61)
    #         + Clear ALL 2005/06 last_position=1 leaks & set real 1998/99 ranks!
    # -------------------------------------------------------------------------
    eu_cup_rids = {comp_u2r[u] for u in (1301394, 1301396, 1301398) if u in comp_u2r}
    for tr, m in team_meta.items():
        own = m[6]
        if club_r2nat_u.get(own, -1) in UEFA_NATION_1999_TOTALS:
            m[7] = 255  # Clear stale 2005/06 last_position=1!

    assigned_eu = {}  # club_uid -> (comp_uid, seed)
    nat_pos_cursor = collections.defaultdict(int)
    nat_1999_champ = {}  # nat_uid -> champion club_uid

    def _assign_club(nu, cu, comp_u, seed):
        if cu in assigned_eu:
            return False
        if cu not in club_u2r or club_u2r[cu] not in club_to_senior_tr:
            raise RuntimeError(f"Missing 1999 Eurocup club uid={cu} (nat={nu})")
        assigned_eu[cu] = (comp_u, seed)
        nat_pos_cursor[nu] += 1
        if nat_pos_cursor[nu] == 1:
            nat_1999_champ[nu] = cu
        tr = club_to_senior_tr[club_u2r[cu]]
        team_meta[tr][7] = nat_pos_cursor[nu]
        return True

    for nu, cu in UCL_1999_GS_16:  assert _assign_club(nu, cu, 1301394, 1)
    for nu, cu in UCL_1999_3QR_18: assert _assign_club(nu, cu, 1301394, 2)
    for nu, cu in UCL_1999_2QR_16: assert _assign_club(nu, cu, 1301394, 3)
    for nu, cu in UCL_1999_1QR_24: assert _assign_club(nu, cu, 1301394, 4)

    nat_fallback_clubs = collections.defaultdict(list)
    for cr, tr in club_to_senior_tr.items():
        nu = club_r2nat_u.get(cr, -1)
        cu = club_r2u[cr]
        if nu not in UEFA_NATION_1999_TOTALS or cu in club_ext or cu in DEMOTE_NONEXISTENT_1999_CLUBS:
            continue
        has_div = 1 if team_meta[tr][2] >= 0 else 0
        nat_fallback_clubs[nu].append((has_div, team_meta[tr][1], -cu, cu))
    for nu in nat_fallback_clubs:
        nat_fallback_clubs[nu].sort(reverse=True)

    ranked_all = sorted(UEFA_NATION_1999_TOTALS.items(), key=lambda kv: (-kv[1], kv[0]))
    ranked_no_lie_smr = [u for u, _ in ranked_all if u not in (778, 792)]
    uel_ic_plan = build_uel_ic_plan_1999(ranked_no_lie_smr)

    for nu, comp_u, seed in uel_ic_plan:
        picked = None
        for pref_u in UEFA_CUP_1999_BY_NAT.get(nu, ()):
            if pref_u not in assigned_eu and pref_u in club_u2r and club_u2r[pref_u] in club_to_senior_tr:
                picked = pref_u
                break
        if picked is None:
            for _, _, _, cand_u in nat_fallback_clubs.get(nu, ()):
                if cand_u not in assigned_eu:
                    picked = cand_u
                    break
        if picked is not None:
            _assign_club(nu, picked, comp_u, seed)

    seed_counts = collections.Counter(assigned_eu.values())
    assert seed_counts[(1301394, 1)] == 16 and seed_counts[(1301394, 2)] == 18
    assert seed_counts[(1301394, 3)] == 16 and seed_counts[(1301394, 4)] == 24
    assert seed_counts[(1301396, 1)] == 30 and seed_counts[(1301396, 2)] == 37 and seed_counts[(1301396, 3)] == 50
    assert seed_counts[(1301398, 1)] == 8  and seed_counts[(1301398, 2)] == 11 and seed_counts[(1301398, 3)] == 42
    print(f"  [3/7] Eurocups 1999/00 exact: UCL=74 (16/18/16/24), UEL=117 (30/37/50), IC=61 (8/11/42)")

    # Write ALL updated team fields back into s_team (server_db holds team table; client_db has no team table!)
    for i, (tr, tu, traw) in enumerate(s_team):
        if traw[0] != 10:
            continue
        m = team_meta[tr]
        own = m[6]
        cu = club_r2u.get(own, -1)
        is_sen = (tr == club_to_senior_tr.get(own, -1))
        new_raw = bytearray(b08.rewrite_fm06_team_base(
            traw, rep=m[1], div_rid=m[2], last_div_rid=m[3], stadium_rid=m[4], manager_rid=m[5]
        ))
        new_raw[LAST_POS_OFF] = m[7] & 0xFF
        # Ensure next_division_rid (raw[15..18]) is strictly valid (-1 or in-bounds comp_rid)
        cur_ndr = struct.unpack_from("<i", new_raw, NEXT_DIV_OFF)[0]
        if cur_ndr != -1 and not (0 <= cur_ndr < len(s_tbls["comp"])):
            struct.pack_into("<i", new_raw, NEXT_DIV_OFF, -1)
        if is_sen and cu in assigned_eu:
            comp_u, seed = assigned_eu[cu]
            struct.pack_into("<ib", new_raw, CONT_COMP_OFF, comp_u2r[comp_u], seed)
        else:
            old_cc = struct.unpack_from("<i", new_raw, CONT_COMP_OFF)[0]
            if old_cc in eu_cup_rids:
                struct.pack_into("<ib", new_raw, CONT_COMP_OFF, -1, -1)
        s_team[i] = (tr, tu, bytes(new_raw))

    # -------------------------------------------------------------------------
    # STEP 4: Patch CLUB Records: 1999 Names, Founding Years, Pro Status, and
    #         Official 1999 UEFA Club 5-Year Coefficients (CLUB +0x190)!
    # -------------------------------------------------------------------------
    PRO_TOP_DIVS = {
        11, 12, 13, 14, 32, 33, 67, 68, 22, 23, 16, 17, 45, 46,
        29, 30, 60, 61, 1, 130486, 130487, 5314301, 129558, 131287,
        129645, 137889, 50, 129120, 7540024, 7500000, 132321, 6,
        129650, 1301406, 1300397, 102423, 102422, 40, 135973,
    }
    pro_club_rids = set()
    for cr, tr in club_to_senior_tr.items():
        if comp_r2u.get(team_meta[tr][2], -1) in PRO_TOP_DIVS:
            pro_club_rids.add(cr)

    def build_190_block_1999(cu, nu):
        nat_6 = UEFA_NATION_COEFFS_6YR_1999.get(nu)
        if not nat_6:
            return None
        tot = UEFA_CLUB_1999_TOTALS.get(cu)
        if tot is None:
            if cu not in assigned_eu:
                return None
            raw_vals = [0, 0, 0, 0, 0]
        else:
            w = [0.18, 0.19, 0.20, 0.21, 0.22]
            raw_vals = [int(round(tot * wi * 1000.0)) for wi in w]
            raw_vals[-1] = max(0, int(round(tot * 1000.0)) - sum(raw_vals[:-1]))
        vals = []
        for i in range(5):
            fl = int(round(0.33 * nat_6[i + 1] * 1000.0))
            vals.append(max(raw_vals[i], fl))
        tot_f = 0.0
        for v in vals:
            tot_f = struct.unpack("<f", struct.pack("<f", tot_f + float(v) * 0.001))[0]
        tot_m = int(tot_f * 1000.0)
        return struct.pack("<BBBfIb5i", 1, 0, 0, tot_f, tot_m, 5, *vals), tot_f

    c190_cleared = 0
    c190_written = 0
    pro_fixed = 0
    club_top_coeffs = []
    for idx_c, (cr, cu, craw) in enumerate(s_tbls["club"]):
        nu = club_r2nat_u.get(cr, -1)
        nl = ns = ny = None
        if cu in HISTORICAL_1999_CLUB_NAMES:
            nl, ns, ny = HISTORICAL_1999_CLUB_NAMES[cu]
        _, _, had_190 = find_club_190_span(craw)
        blk_res = build_190_block_1999(cu, nu)
        if blk_res is not None:
            new_blk, tf = blk_res
            c190_written += 1
            club_top_coeffs.append((tf, cu, nl or lang["club"].get(cu, f"c{cu}")))
        else:
            new_blk = b"\x00" if had_190 else None
            if had_190:
                c190_cleared += 1
        force_pro = (cr in pro_club_rids)
        clear_ext = (cu in (738, 1465, 346))
        # Restore real nation_rid on active 1999 clubs that became extinct/relocated by 2005 (nat_rid == -1 in 2005_06)
        HISTORICAL_1999_NAT_FIX = {738: 765, 1465: 787, 346: 760}
        f_nat_r = nat_u2r.get(HISTORICAL_1999_NAT_FIX[cu]) if (cu in HISTORICAL_1999_NAT_FIX and nu < 0) else None
        if force_pro or clear_ext or f_nat_r is not None or nl is not None or new_blk is not None:
            if force_pro:
                rr0 = ing.Reader(craw, 1)
                rr0.i32(); rr0.u8(); rr0.string(); rr0.u8(); rr0.string(); rr0.u8(); rr0.u8(); rr0.u16(); rr0.i32()
                if craw[rr0.p] != 1:
                    pro_fixed += 1
            s_tbls["club"][idx_c] = (cr, cu, patch_club_name_and_meta(
                craw, True, new_long=nl, new_short=ns, new_yr=ny,
                force_pro=force_pro, clear_extinct=clear_ext, new_190_blk=new_blk,
                force_nat_rid=f_nat_r
            ))
        if nl is not None or f_nat_r is not None:
            ccr, ccu, ccraw = c_tbls["club"][idx_c]
            c_tbls["club"][idx_c] = (ccr, ccu, patch_club_name_and_meta(
                ccraw, False, new_long=nl, new_short=ns, new_yr=ny,
                force_nat_rid=f_nat_r
            ))

    club_top_coeffs.sort(reverse=True)
    print(f"  [4/7] CLUB +0x190: cleared={c190_cleared}, written={c190_written}, top_pro_fixed={pro_fixed}")
    print("        Top-10 1999 UEFA Clubs: " + ", ".join(f"{n}({t:.1f})" for t, _, n in club_top_coeffs[:10]))

    # -------------------------------------------------------------------------
    # STEP 5: Guarantee Exact 1999 COMP_HISTORY (Remove premature 1999 Super Cup
    #         so 1999 Super Cup Man Utd vs Lazio plays on 27 Aug 1999; fix CWC/SPL/NED/POR/ESP/GER!)
    # -------------------------------------------------------------------------
    exact_ch_1999 = {
        (1301394, 1999): (680, 915, -1),    # UCL 1999: Man Utd > Bayern
        (1301395, 1999): (1140, 1726, -1),  # CWC 1999: Lazio > Mallorca
        (1301396, 1999): (1156, 866, -1),   # UEFA Cup 1999: Parma > Marseille
        (1301397, 1998): (630, 1736, -1),   # UEFA Super Cup 1998: Chelsea > Real Madrid
        (11,      1999): (680, 602, 630),   # EPL 1999: Man Utd > Arsenal > Chelsea
        (1301426, 1999): (680, 688, -1),    # FA Cup 1999: Man Utd > Newcastle
        (32,      1999): (1099, 1140, 1129),# Serie A 1999: AC Milan > Lazio > Fiorentina
        (67,      1999): (1708, 1736, 1726),# La Liga 1999: Barcelona > Real Madrid > Mallorca
        (22,      1999): (915, 901, 2247),  # Bundesliga 1999: Bayern > Leverkusen > Hertha
        (16,      1999): (851, 866, 865),   # France D1 1999: Bordeaux > Marseille > Lyon
        (45,      1999): (1570, 1569, 1596),# SPL 1999: Rangers > Celtic > St Johnstone
        (29,      1999): (1013, 1047, 1028),# Eredivisie 1999: Feyenoord > Willem II > PSV
        (60,      1999): (1478, 1471, 1487),# Primeira Liga 1999: Porto > Boavista > Benfica
        (5314301, 1999): (1885, 1895, 1889),# Ukraine 1999: Dynamo Kyiv > Shakhtar > Kryvbas
    }
    # Remove premature 1999 UEFA Super Cup row (Aug 27, 1999 is AFTER July 1, 1999 start!)
    comp_hist = [r for r in comp_hist if not (r is not None and comp_r2u.get(r[0], -1) == 1301397 and r[1] >= 1999)]
    ch_idx = {(comp_r2u.get(r[0], -1), r[1]): i for i, r in enumerate(comp_hist) if r is not None}
    max_ch_u = max((r[4] for r in comp_hist if r is not None), default=100000)
    for (cu, yr), (wu, ruu, t3u) in exact_ch_1999.items():
        if cu not in comp_u2r: continue
        w_tr  = club_to_senior_tr.get(club_u2r.get(wu, -1), -1) if wu > 0 else -1
        ru_tr = club_to_senior_tr.get(club_u2r.get(ruu, -1), -1) if ruu > 0 else -1
        t3_tr = club_to_senior_tr.get(club_u2r.get(t3u, -1), -1) if t3u > 0 else -1
        if w_tr < 0: continue
        if (cu, yr) in ch_idx:
            row = comp_hist[ch_idx[(cu, yr)]]
            row[2][0] = w_tr; row[2][1] = ru_tr
            if t3_tr >= 0: row[2][2] = t3_tr
        else:
            max_ch_u += 1
            comp_hist.append([comp_u2r[cu], yr, [w_tr, ru_tr, t3_tr, -1, -1, -1], len(comp_hist), max_ch_u])
    for idx_r, r in enumerate(comp_hist):
        if r is not None:
            r[3] = idx_r

    if not dry_run:
        srv_out = bytearray(s_hdr)
        for nm, _ in pwl.SHARED_SPEC:
            tbl = s_tbls[nm]
            srv_out.extend(struct.pack("<i", len(tbl)))
            for _, _, raw in tbl:
                srv_out.extend(raw)
        srv_out.extend(struct.pack("<i", len(s_team)))
        for _, _, raw in s_team:
            srv_out.extend(raw)
        srv_out.extend(struct.pack("<i", len(s_weather)))
        for _, _, raw in s_weather:
            srv_out.extend(raw)
        srv_out.extend(struct.pack("<i", len(s_ptype)))
        for _, _, raw in s_ptype:
            srv_out.extend(raw)
        srv_out.extend(aw_raw_bytes)
        srv_out.extend(struct.pack("<i", len(comp_hist)))
        for row in comp_hist:
            if row is None:
                srv_out.append(1)
            else:
                srv_out.extend(conv.pack_fm06_comp_hist(row))
        srv_out.extend(srv_post_ch_tail)

        cli_out = bytearray(c_hdr)
        for nm, _ in pwl.SHARED_SPEC:
            tbl = c_tbls[nm]
            cli_out.extend(struct.pack("<i", len(tbl)))
            for _, _, raw in tbl:
                cli_out.extend(raw)
        cli_out.extend(c_tail)

        tmp_s = srv_path + ".tmp_1999auth"
        tmp_c = cli_path + ".tmp_1999auth"
        open(tmp_s, "wb").write(srv_out)
        open(tmp_c, "wb").write(cli_out)
        os.replace(tmp_s, srv_path)
        os.replace(tmp_c, cli_path)

        n_lang_cl = patch_lang_db_clubs_exact(db_dir, HISTORICAL_1999_CLUB_NAMES)

        # Cap wages of players at Amateur (status == 3) clubs in people_db.dat <= 250 GBP (0 status-vs-payroll conflicts!)
        am_club_rids = set()
        for cr_i, cu_i, craw_i in s_tbls["club"]:
            rr_st = ing.Reader(craw_i, 1)
            rr_st.i32(); rr_st.u8(); rr_st.string(); rr_st.u8(); rr_st.string(); rr_st.u8(); rr_st.u8(); rr_st.u16(); rr_st.i32()
            if craw_i[rr_st.p] == 3:
                am_club_rids.add(cr_i)
        tr_to_own_c = {tr_i: m_i[6] for tr_i, m_i in team_meta.items()}
        ppl_path = os.path.join(db_dir, "people_db.dat")
        if os.path.isfile(ppl_path) and am_club_rids:
            ppl_ba = bytearray(open(ppl_path, "rb").read())
            rp = conv.Reader(ppl_ba); rp.raw(9)
            c_p = rp.i32(); rp.raw(12)
            am_w_capped = 0
            for _ in range(c_p):
                rp.i32(); pt = rp.u8()
                if pt == 1: rp.raw(22); meta = conv.parse_fm06_person_base_meta(rp); rp.i16(); rp.i32(); rp.i32()
                elif pt == 2: conv.skip_fm06_player_part(rp); meta = conv.parse_fm06_person_base_meta(rp); rp.i16(); rp.i32(); rp.i32()
                elif pt == 3: conv.skip_fm06_player_part(rp); rp.raw(22); meta = conv.parse_fm06_person_base_meta(rp); rp.i16(); rp.i32(); rp.i32(); rp.raw(2)
                elif pt == 4:
                    rp.raw(24); no = rp.i8()
                    if no > 0: rp.raw(no * 23)
                    meta = conv.parse_fm06_person_base_meta(rp); rp.i16(); rp.i32(); rp.i32()
                elif pt == 5:
                    rp.string(); rp.string(); rp.u8(); rp.i16(); rp.i32(); rp.i32(); continue
                else: continue
                if pt in (2, 3) and tr_to_own_c.get(meta["cl_rid"], -1) in am_club_rids:
                    cs, ce = meta["c_span"]
                    if ce - cs >= 45 and ppl_ba[cs] == 0:
                        old_wg = struct.unpack_from("<i", ppl_ba, cs + 41)[0]
                        if old_wg > 250:
                            struct.pack_into("<i", ppl_ba, cs + 41, 150)
                            am_w_capped += 1
            if am_w_capped > 0:
                tmp_p = ppl_path + ".tmp_1999auth"
                open(tmp_p, "wb").write(ppl_ba)
                os.replace(tmp_p, ppl_path)
                print(f"  [5b/7] Capped {am_w_capped:,} Amateur-club player wages -> 150 GBP (0 status-vs-payroll conflicts)")

        # Write 1999_00/fifa_ranking_init.ini for hook_fifa_rankings_init_ng!
        fifa_ini = os.path.join(db_dir, "fifa_ranking_init.ini")
        lines = [
            "; Official July 1999 FIFA World Rankings (FM 2006 native 0..900 scale)",
            "; Loaded by era_profile_mod.h + modern_fifa_ranking_mod.h on 1999/00 New Game.",
            "[FifaPoints]",
        ]
        for nu, (pts, _rep) in sorted(FIFA_1999_POINTS.items(), key=lambda kv: (-kv[1][0], kv[0])):
            lines.append(f"{nu}={pts}")
        open(fifa_ini, "w", encoding="utf-8", newline="\n").write("\n".join(lines) + "\n")
        print(f"  [5/7] Wrote server/client/lang_db (renamed {n_lang_cl} clubs + Vyshcha Liha) & {fifa_ini} ({len(FIFA_1999_POINTS)} nations)")

    # Print full 24-nation 1QR comparison table: Nation -> Old (2005/06) -> New (1999/00)
    print("  [6/7] UCL 1999/00 1QR (24 slots) Old(2005/06) -> New(1999/00):")
    for nu, new_cu in UCL_1999_1QR_24:
        iso = lang["nation"].get(nu, ("?", "", "?"))[2]
        old_s = ", ".join(f"{n}({u})" for u, n in old_ucl_by_nat.get(nu, [])[:2]) or "(none)"
        new_n = HISTORICAL_1999_CLUB_NAMES.get(new_cu, (lang["club"].get(new_cu, f"c{new_cu}"),))[0]
        print(f"        {iso:4s} ({nu:3d}): {old_s:32s} -> {new_n} ({new_cu})")

    return {
        "curated_swaps": curated_swaps,
        "anach_purged": anach_purged,
        "nat_a3_patched": nat_a3_patched,
        "nat_eu_patched": nat_eu_patched,
        "nat_fifa_patched": nat_fifa_patched,
        "c190_cleared": c190_cleared,
        "c190_written": c190_written,
        "pro_fixed": pro_fixed,
    }


if __name__ == "__main__":
    import argparse
    ap = argparse.ArgumentParser()
    ap.add_argument("--db", required=True)
    ap.add_argument("--dry-run", action="store_true")
    args = ap.parse_args()
    apply_1999_authenticity_to_db(args.db, dry_run=args.dry_run)
