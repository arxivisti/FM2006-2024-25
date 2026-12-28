# FM 2006 (2024/25) - Modern Conversion Mod (`v0.6.0` Full Ecosystem + Pixel 2.5D v2 | `v0.4.2` Base)

> English | Русский: [README_RU.md](README_RU.md) | Install: [INSTALL_EN.md](INSTALL_EN.md) | Changelog: [CHANGELOG_EN.md](CHANGELOG_EN.md) | Open Source (CC0 1.0): [`src/speedup/`](src/speedup/), [`src/pixel25d_viewer/`](src/pixel25d_viewer/) & [`src/patcher/`](src/patcher/)

A total-conversion mod that brings **Football Manager 2006** into the **2024/25** era and beyond: an expanded, audited modern world database (**+48 new playable divisions**, **204/204 playable nations** including England D1-D6 and 23 Brazilian states, **193,762** FM24 player heights/weights, **245,182** FM24 places of birth, **455** verified B-team/U23 links with native parent-club logo fallback, **authentic Season 1 2024/25 UEFA qualifiers** across UCL/UEL/UECL, modernized **France** and **Spain** formats, **15,023-club** FM24 Youth/Training sync, **375** cross-border Reserve Stadiums cleaned, and playable **5-tier Italy** pyramid), a clean-room **CC0 1.0** local executable patcher (`create_fm2006_2024_exe.exe` that creates Large-Address-Aware `fm2006_2024.exe` from your own `fm.exe` without distributing any third-party `.exe`), an open-source **CC0 1.0** C++ engine extension (`fm2006_speedup.dll`), the overhauled **Pixel 2.5D v2 Broadcast Match Viewer (`F10`)** with player likeness and 8-frame animations alongside smooth **60 FPS HD 2D++ (`F9`)**, **World Cup 2026 / 2030 / 2034 (48 teams)** qualification and playoff fixes, **odd-year UEFA Euro U-21**, calibrated **xG v2**, **5-in-3 / Extra Time / Friendly** substitution rules, **Native Modern Wide v3.2 UI**, and the **100% opt-in Club & Career Ecosystem**.

---

## Choose Your Separate Release Track: `v0.6.0` (Full) vs `v0.4.2` (Base)

Both releases share the audited **2024/25 world database** (Part 2 `lang_db.dat` and Part 3 `people_db.dat` are shared between both tracks), **fm2006_speedup.dll** (WC-48 & odd-year Euro U-21 fixes, xG v2, B-team logo fallback, France/Spain modernization, Season 1 UEFA qualifiers, 5-in-3/ET subs, smooth 60 FPS HD 2D++), updated Main Menu `"Check Updates (GitHub)"` link, and **100% opt-in vanilla-safe defaults** (`Mode=manager`, all 5 optional Ecosystem modules `Enabled=0`, `unlock_chairman_click=1` in `fm2006_speedup.ini`):

| Release Track | Status | What's Inside | Best For |
|---|---|---|---|
| **[`v0.6.0`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.6.0)** *(Full Ecosystem + Pixel 2.5D v2 Likeness & Animations + 2024/25 World DB)* | **Latest - Full** | **Everything in `v0.4.2` (Base) plus Pixel 2.5D v2 (`F10`) and the complete opt-in Career Ecosystem:** 16 body types (6 heights x 3 widths driven by real FM24 height/weight), 13 hairstyles, 5 facial hair styles, 8 skin tones, 9 hair colors, compact 1.9 MB `pixel25d_player_traits.bin` (232,408 players; 179,842 facepack-derived with 100% coverage at CA >= 140 and 676 hand-labeled top stars; 184-country fallback decks for regens), 8-frame run/sprint cycles + 8 new animation groups (0.5-0.8 ms per 1080p frame, 0 heap allocs & 0 disk reads in match loop), plus opt-in DoF 2.0, Club Owner 2.0 + Financial Cockpit, Club Campus CAD, Personal Life 2.0, Merch & Sponsors 2.0, Training Studio live writeback, Medical Center, Scouting Center 2.0, and Save Armor | Players who want the full modern conversion with Pixel 2.5D v2 (`F10`) player likeness & animations, HD 2D++ (`F9`), the expanded 2024/25 world database, and the optional Career Ecosystem (`100%` vanilla parity when left off) |
| **[`v0.4.2`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.4.2)** *(Base - 2024/25 World DB + Engine Fixes + HD 2D++ `F9`)* | **Stable - Base** | **Focused Base release (no Ecosystem catalogs or Pixel 2.5D viewer payload):** +48 new playable divisions (204/204 playable nations, England D1-D6, 23 Brazilian states crash fix), 193,762 FM24 player heights/weights, 245,182 places of birth, 455 B-team/U23 links with parent logo fallback, authentic Season 1 (2024/25) UEFA qualifiers (81 UCL, 45 UEL, 85 UECL, 0 duplicates), France 18/18 without Coupe de la Ligue & Spain Copa del Rey fix, WC-2026/2030/2034 48-team qualification fixes (0 losing playoff teams), odd-year Euro U-21 (2025, 2027, 2029, 2031), calibrated xG v2, Main Menu GitHub update button, HD 2D++ (`F9`), 5-in-3 / Extra Time / Friendly subs, and all prior engine & DB fixes | Players who want the classic Manager experience with the full 2024/25 world database, HD 2D++ (`F9`), calibrated xG v2, modern tournaments, and every engine fix |
| **[`Beta 0.1.33`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1.33)** *(Legacy Classic Formats)* | **Classic Formats** | Traditional 2006 UCL/UEL group stages, 32-team WC, 16-team Euro with the 2024/25 DB and speedups | Players who prefer traditional 2006 tournament structures |

---

## What's New in `v0.6.0` (Full) & `v0.4.2` (Base)

### Pixel 2.5D (`F10`) Player Likeness & Animations Overhaul (`v0.6.0` Full)
- **Authentic Player Likeness:** 16 body types (6 heights x 3 widths driven by real FM24 height/weight), 13 hairstyles, 5 facial hair styles, 8 skin tones, and 9 hair colors.
- **Compact `pixel25d_player_traits.bin` (1.9 MB):** 232,408 players packed at 8 bytes each; 179,842 facepack-derived entries with 100% coverage at CA >= 140 and 676 top stars hand-labeled; 184-country fallback decks for regens and unfaced players. Full CC0 viewer & trait-pipeline scripts live in [`src/pixel25d_viewer/`](src/pixel25d_viewer/) (zero model weights or facepack images in the repository or archives).
- **8-Frame Cycles & 8 New Animation Groups:** Smooth 8-frame run/sprint cycles plus pass/shot/volley swings, sliding tackles with grass/water/snow/dust particles, 2-player aerial headers, GK dives/catches/punches/throws, fatigue idle, set pieces, and live-only goal celebrations that never bleed into replays.
- **Match-Loop Performance:** 0 heap allocations and 0 disk reads in the live match loop (`0.5-0.8 ms` per 1080p frame).

### 2024/25 World Database, Tournaments, xG v2 & Engine Fixes (`v0.4.2` Base + `v0.6.0` Full)
- **+48 New Playable Divisions:** +22 D2 and +26 D3 leagues across 115 nations with D2+ and **204/204** playable nations (including England D1-D6 and the lowest-tier New Game crash fix across Brazil's 23 state championships and Portugal).
- **FM24 Database Enrichment:** 193,762 player heights and weights updated from FM24, 245,182 places of birth filled/updated, and city mapping fixes.
- **455 Verified B-Team / U23 Links Across 17 Nations:** Native parent-club logo fallback for independent B-teams and U23 squads (Atalanta U23, Milan Futuro, Juventus Next Gen, Club NXT, RSCA Futures, Jong Genk, SL16 FC, and more).
- **Authentic Season 1 (2024/25) European Qualifiers:** Exact 2024/25 starting tables across **81 UCL** (including Ferencvaros), **45 UEL** (including Wisla Krakow, Corvinul, Botev, Sheriff, Servette), and **85 UECL** entrants with `0` duplicates and Russian clubs suspended by default (dynamic coefficient-driven qualification from 2025+ onward).
- **France & Spain Modernization:** Removed the abolished Coupe de la Ligue, updated Ligue 1 and Ligue 2 to 18 teams (34 rounds), and removed Spain's legacy Copa del Rey Intertoto hardcode.
- **World Cup 2026 / 2030 / 2034 (48 Teams, 0 Losing Playoff Teams):**
  - **OFC:** OFC Champion receives 1 direct berth to the 48-team finals; OFC runner-up enters the intercontinental playoff.
  - **AFC:** Upgraded 4x4 Round 3 structure + strict Stage 3 and intercontinental playoff loser exclusion across R3, R2, and FIFA fallback.
  - **UEFA:** Exact `16 - auto_hosts` qualification structure with 0 eliminated playoff losers leaking into the finals.
  - **CONMEBOL & CONCACAF:** CONMEBOL 7th place is wired 1-to-1 into the live intercontinental playoff against CONCACAF (no dangling playoff badge).
  - **CAF:** All qualifying runners-up receive native `Q` status in CAF group tables.
- **UEFA Euro U-21 on Odd Years:** Shifted from legacy even years to modern odd years (**2025, 2027, 2029, 2031**) with zero clashes against senior World Cup / Euro tournaments and pre-Olympic odd-year qualification (`2027 -> 2028`, `2031 -> 2032`).
- **Calibrated xG v2:** Average `1.215` xG per team (`1.92%` error vs actual goals across 500-match calibration), penalty `0.770`, and replay duplicate protection.
- **Main Menu GitHub Link:** Updated the Main Menu button to `"Check Updates (GitHub)"` opening the GitHub Releases page directly.
- **Opt-In Career Ecosystem & Save Armor (`v0.6.0` Full):** All 5 Ecosystem modules stay strictly opt-in (`Mode=manager`, `Enabled=0` by default in `fm2006_speedup.ini`) with atomic sidecar JSON persistence and untouched vanilla `.fm` format.

---

## Installation & Release Checksums (`v0.6.0` Full / `v0.4.2` Base)

**Modular 3-Part Install + Clean-Room CC0 Patcher (no copyrighted `.exe` distributed):**
1. Download **Part 1** for your chosen track (`v0.6.0` Full or `v0.4.2` Base), plus shared **Part 2** (`lang_db.dat`) and shared **Part 3** (`people_db.dat`), and extract all 3 into your FM 2006 (`6.0.2f72973`) directory (next to `fm.exe`), overwriting when prompted.
2. Double-click **`create_fm2006_2024_exe.exe`** once (included inside Part 1, or downloadable separately as the 48.3 KiB `FM2006_Create_2024_EXE_Patcher.zip` if you already downloaded Part 1/2/3). It verifies your own `fm.exe` (`6.0.2f72973`) and creates **`fm2006_2024.exe`** locally without modifying `fm.exe`.
3. Always launch the mod via **`fm2006_2024.exe`** (`fm.exe` remains vanilla and does not load `fm2006_speedup.dll`). Full source code for the patcher is in [`src/patcher/`](src/patcher/).

| File / Package | Size | SHA-256 |
|---|---|---|
| `FM2006_v0.6.0_Part1_Engine_ServerClientDB_Ecosystem_Pixel25D.zip` *(full skin + patcher)* | `27.85 MiB` | `DFADC92B1C27282FB09DB7E2066B389CC2F1A4696F932A7D6DAA12F363D22913` |
| `FM2006_v0.4.2_Part1_Engine_ServerClientDB_Base.zip` *(full skin + patcher)* | `25.28 MiB` | `397C83AD7D59AB07E98F2A4DC70F50918E2D8988002E6EB345FFE2293FDF7170` |
| `FM2006_Create_2024_EXE_Patcher.zip` *(standalone patcher for both tracks)* | `48.3 KiB` | `3FDAAA1F36D16FB1E4665B73731764DE49661BC530B3F3AC16BAAA134D6937A5` |
| `FM2006_v0.4.2_v0.6.0_Part2_LangDB_2425.zip` *(shared)* | `31.07 MiB` | `FDE91BABC4F882765BA52840195F2650CC9B961A9D328E00DFF95D3AA6A245C3` |
| `FM2006_v0.4.2_v0.6.0_Part3_PeopleDB_2425.zip` *(shared)* | `47.45 MiB` | `0D9130BF5F7B2876A0E6832C01373EEF7B0CA956669B303F25E9ABA0859551B5` |
| `create_fm2006_2024_exe.exe` *(inside Part 1 & Patcher ZIP)* | `87,552 B` | `E072FCCF7FA7CF3092017894591CD50974173E37125176B8C0336D4555758E46` |
| `fm2006_speedup.dll` *(inside Part 1)* | `3,521,024 B` | `B1AB99DA3B234642DAEBAFE449238144C1FA86D0ACC1640F8CC96CCEAF082267` |
| `pixel25d/fm2006_pixel25d_viewer.exe` *(inside `v0.6.0` Part 1)* | `969,216 B` | `9F06598D3ABD639BC9CEBBB0FC1D44E878896E392C4FA8166BF31BCFBB18C0E7` |
| `pixel25d/assets/pixel25d_player_traits.bin` *(inside `v0.6.0` Part 1)* | `1,907,136 B` | `F99AEB7903F734BD07A5F8BE5770C60489E9B0976F0DA2069FFE7497D456B00A` |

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
| **`F10`** *(in match, `v0.6.0` Full)* | Toggle **Pixel 2.5D v2** Broadcast Match Viewer (`C` = cycle camera, `F12` = cycle zoom, `Tab` = fold stats) |
| **`F9`** *(in match)* | Toggle **HD 2D++** broadcast pitch vs native FM 2006 2D pitch |
| **`F6`** / **`Shift+F6`** | Cycle **MatchAnalytics** overlays (Off -> Shot Map -> xG Timeline -> GPU Heatmap -> Pass Network) |
| **`Alt+LMB`** | Click any player on pitch for personal GPU Heatmap |
| **`F7`** / **`F8`** | Tactical Shape & Compactness (`F7`) / Live "As It Stands" Table (`F8`) |
| **`Ctrl+Shift+S`** | Export `1600x960` Dark Broadcast PNG + JSON Post-Match Report |
| **`Ctrl+Shift+I`** | Native Turbo **Instant Result** with smart auto-subs (`ESC` to abort cleanly) |
| **`Ctrl+Alt+=`** / **`-`** / **`0`** | Adjust HiDPI UI scaling (1080p / 1440p / 4K / 8K) |
| **Main Menu Card** *(`v0.6.0` Full)* | Select Career Mode (`Manager` / `Director of Football` / `Club Owner`) and opt-in Ecosystem modules before New Game (locked per-save in atomic sidecar JSON) |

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
