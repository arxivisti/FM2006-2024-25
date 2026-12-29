# FM 2006 (2024/25) - Modern Conversion Mod (`v0.6.3` Full Ecosystem + Pixel 2.5D v2 | `v0.4.5` Base)

> English | Русский: [README_RU.md](README_RU.md) | Install: [INSTALL_EN.md](INSTALL_EN.md) | Changelog: [CHANGELOG_EN.md](CHANGELOG_EN.md) | Open Source (CC0 1.0): [`src/speedup/`](src/speedup/), [`src/pixel25d_viewer/`](src/pixel25d_viewer/) & [`src/patcher/`](src/patcher/)

A total-conversion mod that brings **Football Manager 2006** into the **2024/25** era and beyond: an expanded, audited modern world database (**+48 new playable divisions**, **204/204 playable nations** including England D1-D6 and 23 Brazilian states, **193,762** FM24 player heights/weights, **245,182** FM24 places of birth, **455** verified B-team/U23 links with native parent-club logo fallback, **445 multi-Chairman club boards normalized** so every club has strictly 1 Chairman, **full 230-nation national team stadium audit** with 32 fixes including Belgium at Stade Roi Baudouin and 55/55 UEFA nations verified, **authentic Season 1 2024/25 UEFA qualifiers** and **synchronized 55-nation 3-tier UEFA Coefficient Table & Access List**, modernized **France** and **Spain** formats, **15,023-club** FM24 Youth/Training sync, **375** cross-border Reserve Stadiums cleaned, and playable **5-tier Italy** pyramid with multi-season promotion/relegation), a clean-room **CC0 1.0** local executable patcher (`create_fm2006_2024_exe.exe` that creates Large-Address-Aware `fm2006_2024.exe` from your own `fm.exe` without distributing any third-party `.exe`), an open-source **CC0 1.0** C++ engine extension (`fm2006_speedup.dll`) with **freeze-free Huge-DB & Save/Load Performance Acceleration (Module 45A+45B)**, the **Pixel 2.5D v2 Broadcast Match Viewer (`F10`)** alongside smooth **60 FPS HD 2D++ (`F9`)** with fuller goals, **World Cup 2026 / 2030 / 2034 (48 teams)** with full AFC vs OFC playoff advancement and locked Final stadiums, **June odd-year UEFA Euro U-21**, calibrated **xG v2**, **5-in-3 / Extra Time / Friendly** substitution rules, **Native Modern Wide v3.2 UI**, and the **100% opt-in Club & Career Ecosystem**.

---

## Choose Your Separate Release Track: `v0.6.3` (Full) vs `v0.4.5` (Base)

Both releases share the updated **2024/25 world database** (`server_db.dat` updated with full national team stadiums audit; **Part 2 `lang_db.dat` and Part 3 `people_db.dat` are unchanged from `v0.6.2` / `v0.4.4`** - so upgrading from `v0.6.2` or `v0.4.4` only requires **Part 1**!), **fm2006_speedup.dll** (full 55-nation UEFA Coefficient Table & 3-tier UCL/UEL/UECL Access List fix + Season 2+ dynamic allocator alignment + automatic save-load refresh, plus all `v0.6.2` freeze fixes, WC-48 IPO #2 & locked Final stadiums, and Module 45A+45B speedups), full fixed `fm2006_modern_wide` v3.2 skin + safe `data/settings/settings.xml`, clean-room `create_fm2006_2024_exe.exe`, and **100% opt-in vanilla-safe defaults** (`Mode=manager`, all 5 optional Ecosystem modules `Enabled=0`, `throttle_ui_on_continue=0`, `include_russia_in_europe=0`, `unlock_chairman_click=1` in `fm2006_speedup.ini`):

| Release Track | Status | What's Inside | Best For |
|---|---|---|---|
| **[`v0.6.3`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.6.3)** *(Full Ecosystem + Pixel 2.5D v2 + UEFA Access List Fix + National Stadiums Audit)* | **Latest - Full** | **Everything in `v0.4.5` (Base) plus Pixel 2.5D v2 (`F10`) and the complete opt-in Career Ecosystem:** 16 body types (6 heights x 3 widths driven by real FM24 height/weight), 13 hairstyles, 5 facial hair styles, 8 skin tones, 9 hair colors, compact 1.9 MB `pixel25d_player_traits.bin` (232,408 players), 8-frame run/sprint cycles + 8 animation groups (0.5-0.8 ms per 1080p frame), plus opt-in DoF 2.0, Club Owner 2.0 + Financial Cockpit, Club Campus CAD, Personal Life 2.0, Merch & Sponsors 2.0, Training Studio live writeback, Medical Center, Scouting Center 2.0, and Save Armor | Players who want the full modern conversion with Pixel 2.5D v2 (`F10`), HD 2D++ (`F9`), freeze-free Huge-DB acceleration, the 2024/25 world database, and the optional Career Ecosystem (`100%` vanilla parity when left off) |
| **[`v0.4.5`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.4.5)** *(Base - UEFA Access List Fix + National Stadiums Audit + Freeze Fix + Huge-DB Speedup + HD 2D++ `F9`)* | **Stable - Base** | **Focused Base release (no Ecosystem catalogs or Pixel 2.5D viewer payload):** Full 55-nation UEFA Coefficient Table & 3-tier UCL/UEL/UECL Access List fix (eliminating false 0 Conference League / legacy 2-3 Europa League slots for ranks 16-33), full 230-nation national team stadium audit (32 nations fixed incl. Belgium at Stade Roi Baudouin, 55/55 UEFA valid), plus all freeze fixes, WC-48 IPO #2 & locked Final stadiums, normalized Chairmen, Huge-DB speedups, xG v2, and 5-in-3/ET substitution rules | Players who want the classic Manager experience with smooth Huge-DB performance, the full 2024/25 world database, HD 2D++ (`F9`), modern tournaments, and every engine fix |
| **[`Beta 0.1.33`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1.33)** *(Legacy Classic Formats)* | **Classic Formats** | Traditional 2006 UCL/UEL group stages, 32-team WC, 16-team Euro with the 2024/25 DB and speedups | Players who prefer traditional 2006 tournament structures |

---

## What's New in `v0.6.3` (Full) & `v0.4.5` (Base)

- **UEFA Coefficient Table & 3-Tier Access List Synchronized Across All 55 Associations (UCL | UEL | UECL):**
  - Fixed the bug where mid-ranked UEFA associations (ranks 16-33: Denmark, Israel, Ukraine, Serbia, Croatia, Poland, Cyprus, Hungary, Sweden, Romania, Bulgaria, etc.) showed **0 clubs in UEFA Conference League** and **2-3 clubs in UEFA Europa League** in the Coefficients table. The root cause was twofold: legacy vanilla 2005/06 UCL/UEFA Cup slots were not overwritten for ranks 1-50, and a legacy Intertoto Q2 cap of 11 ran out before rank 16 while vanilla end-of-season allocators also decremented slot bytes in place during rollover.
  - Synchronized **both** the displayed UEFA Coefficients/Quotas table (plus domestic league European qualification zones) **and** Season 2+ dynamic 3-tier slot allocation to the exact 2024/25+ UEFA Access List across all 55 ranks:
    - Ranks 1-4: `4 UCL | 2 UEL | 1 UECL` (plus +1 direct UCL EPS for top-2 single-season associations)
    - Rank 5: `4 UCL (3+1) | 2 UEL | 1 UECL`
    - Rank 6: `3 UCL | 2 UEL | 1 UECL`
    - Ranks 7-12: `2 UCL | 2 UEL | 1 UECL`
    - Ranks 13-15: `2 UCL | 1 UEL | 2 UECL`
    - Ranks 16-33: `1 UCL | 1 UEL | 2 UECL`
    - Ranks 34-50: `1 UCL | 0 UEL | 3 UECL`
    - Ranks 51-55: `1 UCL | 0 UEL | 2 UECL`
    - Liechtenstein: `0 | 0 | 1`; Russia: `0 | 0 | 0` with `include_russia_in_europe=0` and exact rank-based quotas with `include_russia_in_europe=1`.
  - Automatically restores exact quotas right after season rollover and refreshes them on save load, so **existing saves** also show the fixed UEFA Coefficients table immediately with zero changes to `.fm` save format.
- **Full Audit & Fix of National Team Stadiums Across All 230 Nations (`server_db.dat`, 0-Byte Delta):**
  - Diagnosed why Belgium hosted a World Cup Qualifier against Poland at the amateur 1,479-seat Complex Halsesteenweg in Ninove: Belgium (along with 5 other major UEFA nations and 9 non-UEFA active nations) had an empty (`-1`) national stadium in both the nation record and senior national team record, causing FM 2006's international venue fallback to pick an arbitrary small domestic ground.
  - Audited all 230 nations in `server_db.dat` and patched **32 national teams** in place (exact 0-byte size delta, 186 bytes changed, 100% parity between nation and senior national team records):
    - **14 UEFA nations fixed:** Belgium -> **Stade Roi Baudouin** (50,000), France -> **Stade de France** (81,338), Spain -> **Santiago Bernabeu** (81,044), Portugal -> **Estadio da Luz** (65,000), Italy -> **Olimpico** (69,110), Czechia -> **Eden** (20,232), Sweden -> **Friends Arena** (53,000, replacing demolished Rasunda), Andorra -> **Estadi Nacional** (3,306, replacing 500-cap Coronal), Moldova -> **Zimbru** (10,500), Georgia -> **Dinamo Arena** (54,549), Poland -> renovated **Slaski** (54,378), Russia -> **Luzhniki** (81,006), Turkiye -> **Ataturk Olimpiyat** (74,753), Lithuania -> **S. Dariaus ir S. Gireno** (15,315).
    - **17 non-UEFA active nations fixed + 1 defunct cleared:** Brazil -> **Maracana** (78,838), Bolivia -> **Hernando Siles** (41,143), Morocco -> **Stade du Prince Moulay Abdallah** (52,000), Algeria -> **Stade Olympique du 5 Juillet** (66,000), Tunisia -> **Stade Olympique Rades** (66,000), South Africa -> **FNB Stadium** (87,600), China PR -> **Workers' Stadium** (71,000), Saint Martin, Sint Maarten, Palestine (moved from Qatar to **Faisal Al-Husseini International**, 12,500), Montserrat (moved from Antigua to **Blakes Estate**), Zambia (**National Heroes Stadium**, 60,000), Equatorial Guinea (**Estadio de Bata**, 40,000), Niger (**Stade General Seyni Kountche**, 30,000), Saint Lucia, Guadeloupe, Guam, and defunct Soviet Union cleared consistently.
    - Verified invariants: **55/55 UEFA nations valid**, **0 empty active nations**, **0 foreign-country national stadiums**, **0 dangling stadium FKs**, **337/337 valid stock competitions**.

---

## Installation & Release Checksums (`v0.6.3` Full / `v0.4.5` Base)

**Modular 3-Part Install + Clean-Room CC0 Patcher (no copyrighted `.exe` distributed):**
1. Download **Part 1** for your chosen track (`v0.6.3` Full or `v0.4.5` Base), shared **Part 2** (`lang_db.dat`), and shared **Part 3** (`people_db.dat`), and extract all 3 into your FM 2006 (`6.0.2f72973`) directory (next to `fm.exe`), overwriting when prompted.
   - *Upgrading from `v0.6.2` or `v0.4.4`? Both Part 2 (`lang_db.dat`) and Part 3 (`people_db.dat`) are byte-for-byte UNCHANGED, so you **only need Part 1**! Existing saves immediately get the UEFA Coefficient Table fix on load; updated national stadiums in `server_db.dat` apply on a New Game.*
2. Double-click **`create_fm2006_2024_exe.exe`** once (included inside Part 1, or downloadable separately as the 48.3 KiB `FM2006_Create_2024_EXE_Patcher.zip`). It verifies your own `fm.exe` (`6.0.2f72973`) and creates **`fm2006_2024.exe`** locally without modifying `fm.exe`.
3. Always launch the mod via **`fm2006_2024.exe`** (`fm.exe` remains vanilla and does not load `fm2006_speedup.dll`). Full source code for the patcher is in [`src/patcher/`](src/patcher/).

| File / Package | Size | SHA-256 |
|---|---|---|
| `FM2006_v0.6.3_Part1_Engine_ServerClientDB_Ecosystem_Pixel25D.zip` *(full skin + patcher)* | `27.91 MiB` | `C11262420E29373D9B71AE996C90F6C2EA67AE92C73109B773BC089109433B3A` |
| `FM2006_v0.4.5_Part1_Engine_ServerClientDB_Base.zip` *(full skin + patcher)* | `25.34 MiB` | `96406BE7861D215A8ED9A8BF3001F61BFF90A6EC3708D129DD1085CB02B12DC8` |
| `FM2006_Create_2024_EXE_Patcher.zip` *(standalone patcher for both tracks)* | `48.3 KiB` | `3FDAAA1F36D16FB1E4665B73731764DE49661BC530B3F3AC16BAAA134D6937A5` |
| `FM2006_v0.4.5_v0.6.3_Part2_LangDB_2425.zip` *(shared, unchanged from v0.6.2/v0.4.4)* | `31.07 MiB` | `FDE91BABC4F882765BA52840195F2650CC9B961A9D328E00DFF95D3AA6A245C3` |
| `FM2006_v0.4.5_v0.6.3_Part3_PeopleDB_2425.zip` *(shared, unchanged from v0.6.2/v0.4.4)* | `48.09 MiB` | `336AAED99D7EE54CDF8641A456E8C9139F0F66D6C3181ED375E31E2939B67F27` |
| `create_fm2006_2024_exe.exe` *(inside Part 1 & Patcher ZIP)* | `87,552 B` | `E072FCCF7FA7CF3092017894591CD50974173E37125176B8C0336D4555758E46` |
| `fm2006_speedup.dll` *(inside Part 1)* | `3,649,024 B` | `413FB8A4B7440EFBA14A5A8CCBA76D61ED0DF770278E5F6DBDEE707292A76DBE` |
| `data/db/server_db.dat` *(inside Part 1, UPDATED national stadiums)* | `45,550,718 B` | `B38457D94AA58683ABBD5D4D8AEA81724EA8CDB42DFFE03D8E3E53C35089A26B` |
| `data/db/people_db.dat` *(inside Part 3, unchanged)* | `200,715,101 B` | `40880F24C0A8B21BE6E55E9E7BF7373F8C89B20C9EB5BF720A810AA17ADCFD58` |
| `pixel25d/fm2006_pixel25d_viewer.exe` *(inside `v0.6.3` Part 1)* | `969,216 B` | `9F06598D3ABD639BC9CEBBB0FC1D44E878896E392C4FA8166BF31BCFBB18C0E7` |
| `pixel25d/assets/pixel25d_player_traits.bin` *(inside `v0.6.3` Part 1)* | `1,907,136 B` | `F99AEB7903F734BD07A5F8BE5770C60489E9B0976F0DA2069FFE7497D456B00A` |

**Target game version:** Football Manager 2006 **`6.0.2f72973`** (32-bit Windows build, `fm.exe` = 15,904,768 bytes, SHA-256 `3C20470AE0C730D03EB548BC9A80B56E06AB653BBCA89C95F1BD38481FAE5B90` -> generated `fm2006_2024.exe` SHA-256 `B0D1597EC0D77726EBDFC3F6621C8FA16578955490F73EF65682BC2C5D67E5A9`).

---

## Previous Showcase & Screenshots

### Pixel 2.5D Broadcast Match Viewer (`F10`) & Clickable Boardroom
<p align="center">
<img src="https://raw.githubusercontent.com/arxivisti/FM2006-2024-25/main/docs/screenshots/v057/1_goals_on_the_byline.png" alt="Pixel 2.5D - Goals Right on the Byline" width="49%">
<img src="https://raw.githubusercontent.com/arxivisti/FM2006-2024-25/main/docs/screenshots/v057/2_evening_52000_flags_banners.png" alt="Pixel 2.5D - Evening 52,000+ Crowd Stands with Club Flags and Banners" width="49%">
</p>
<p align="center">
<img src="https://raw.githubusercontent.com/arxivisti/FM2006-2024-25/main/docs/screenshots/v057/3_celebration_and_card.png" alt="Pixel 2.5D - Live Goal Celebrations and Referee Cards" width="49%">
<img src="https://raw.githubusercontent.com/arxivisti/FM2006-2024-25/main/docs/screenshots/v057/4_rain_splashes.png" alt="Pixel 2.5D - Dynamic Rain Splashes and Weather Pitch" width="49%">
</p>
<p align="center">
<img src="docs/screenshots/v056/pixel25d_var_offside.png" alt="Pixel 2.5D Live VAR Offside Lines and Goal Check" width="49%">
<img src="docs/screenshots/v056/pixel25d_heatmap.png" alt="Pixel 2.5D Live MatchAnalytics GPU Heatmap" width="49%">
</p>
<p align="center">
<img src="docs/screenshots/v056/chairman_clubinfo.png" alt="Club Information - Native Clickable Chairman Row" width="49%">
<img src="docs/screenshots/v056/chairman_profile.png" alt="Chairman Native Profile Opened via Mouse Click" width="49%">
</p>

### Native Modern Wide v3.2 UI & Opt-In Career Ecosystem
<p align="center">
<img src="docs/screenshots/v055/main_menu_1920x1080.png" alt="Redesigned Main Menu with 1-Click Career Mode and Opt-In Ecosystem Modules" width="49%">
<img src="docs/screenshots/v055/match_analytics.png" alt="Upgraded Direct2D MatchAnalytics Sidebar and Pitch Overlays" width="49%">
</p>
<p align="center">
<img src="docs/screenshots/v055/home_sidebar_1920x1080.png" alt="Native Section-List Left Sidebar Integration in Modern Wide v3.2" width="49%">
<img src="docs/screenshots/v055/dof_overview_1920x1080.png" alt="Director of Football 2.0 Hub - Board, Head Coach DNA, and Recruitment" width="49%">
</p>
<p align="center">
<img src="docs/screenshots/v055/campus_1920x1080.png" alt="Club Campus 2.0 - Architectural CAD Masterplan Blueprint on Native FM 2006 Facilities" width="49%">
<img src="docs/screenshots/v055/owner_overview_1920x1080.png" alt="Club Owner 2.0 - Shares, Club Valuation, Board Control, and Takeover Market" width="49%">
</p>
<p align="center">
<img src="docs/screenshots/v055/owner_finances_1920x1080.png" alt="Owner Financial Cockpit - Live P&L, PSR Compliance, Loans, and Dividends" width="49%">
<img src="docs/screenshots/v055/personal_1920x1080.png" alt="Personal Life 2.0 - Market Salary, Comfort Tiers, Family, and Academy Son" width="49%">
</p>
<p align="center">
<img src="docs/screenshots/v055/merchandise_1920x1080.png" alt="Merch Studio 2.0 - 6 Product Lines, Real Star Player, Rivals, and Club Nicknames" width="49%">
<img src="docs/screenshots/v055/sponsors_1920x1080.png" alt="Sponsors 2.0 - Native SPONSOR Negotiations and Stadium Naming Lock" width="49%">
</p>
<p align="center">
<img src="docs/screenshots/v055/training_1920x1080.png" alt="Training Studio - 9 Live Sliders Writing Directly to Native TRAINING_MGR and Coach Stars" width="49%">
<img src="docs/screenshots/v055/medical_1920x1080.png" alt="Medical Center - 8-Zone Anatomical Injury Map and Squad Overload Radar" width="49%">
</p>
<p align="center">
<img src="docs/screenshots/v055/scouting_1920x1080.png" alt="Scouting Center 2.0 - Interactive World Reach Map, Sub-1ms 35k Search, and 8-Column Fog-of-War Sorting" width="75%">
</p>

---

## Match & Ecosystem Controls

| Key / Control | Action |
|---|---|
| **`F10`** *(in match, `v0.6.3` Full)* | Toggle **Pixel 2.5D v2** Broadcast Match Viewer (`C` = cycle camera, `F12` = cycle zoom, `Tab` = fold stats) |
| **`F9`** *(in match)* | Toggle **HD 2D++** broadcast pitch vs native FM 2006 2D pitch |
| **`F6`** / **`Shift+F6`** | Cycle **MatchAnalytics** overlays (Off -> Shot Map -> xG Timeline -> GPU Heatmap -> Pass Network) |
| **`Alt+LMB`** | Click any player on pitch for personal GPU Heatmap |
| **`F7`** / **`F8`** | Tactical Shape & Compactness (`F7`) / Live "As It Stands" Table (`F8`) |
| **`Ctrl+Shift+S`** | Export `1600x960` Dark Broadcast PNG + JSON Post-Match Report |
| **`Ctrl+Shift+I`** | Native Turbo **Instant Result** with smart auto-subs (`ESC` to abort cleanly) |
| **`Ctrl+Alt+=`** / **`-`** / **`0`** | Adjust HiDPI UI scaling (1080p / 1440p / 4K / 8K) |
| **Main Menu Card** *(`v0.6.3` Full)* | Select Career Mode (`Manager` / `Director of Football` / `Club Owner`) and opt-in Ecosystem modules before New Game (locked per-save in atomic sidecar JSON) |

---

## Classic Match, VAR v2 & HD 2D++ Stadium Screenshots

<p align="center">
<img src="docs/screenshots/v0413/v0413_04_ucl_homegrown.png" alt="Live UEFA Champions League Registration - Homegrown Counters" width="49%">
<img src="docs/screenshots/v0413/v0413_05_postmatch_report.png" alt="1600x960 Broadcast Post-Match Analytics PNG Export" width="49%">
</p>
<p align="center">
<img src="docs/screenshots/var_v2/var_v2_extended_check.png" alt="VAR v2 Extended Check" width="49%">
<img src="docs/screenshots/hd2d_v60/v60_2_british_cathedral.png" alt="HD 2D++ British Cathedral Stadium" width="49%">
</p>
<p align="center">
<img src="screenshots/01_manager_home.png" alt="Manager home" width="49%">
<img src="screenshots/04_player_profile_haaland.png" alt="Player profile" width="49%">
</p>

**Optional Graphics Pack (~17.9 GB):** [FEX.NET folder](https://fex.net/uk/s/dde1cs5) | [GRAPHICS_INSTALL_EN.md](GRAPHICS_INSTALL_EN.md) | [INSTALL_EN.md](INSTALL_EN.md) | [CHANGELOG_EN.md](CHANGELOG_EN.md).

## License & Public Domain Dedication
All original engine hooks, C++ modules in [`src/speedup/`](src/speedup/), [`src/pixel25d_viewer/`](src/pixel25d_viewer/), and [`src/patcher/`](src/patcher/), Python tooling, skin XML customizations, and event catalogs created for this project are dedicated to the **Public Domain under CC0 1.0 Universal** (where applicable). Third-party vendored components (`zlib-ng`, `mimalloc`) keep their permissive upstream licenses (`THIRD_PARTY_NOTICES.txt`). Football Manager 2006 is copyright Sports Interactive / SEGA; you must own a legitimate copy of FM 2006 (`6.0.2f72973`).
