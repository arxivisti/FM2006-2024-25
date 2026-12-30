# FM 2006 (2024/25) - Modern Remaster (`v0.7.3` Full + Pixel 2.5D v2.1 | `v0.4.8` Base | `era-0.1.2` Beta)

> English | Русский: [README_RU.md](README_RU.md) | Install: [INSTALL_EN.md](INSTALL_EN.md) | Changelog: [CHANGELOG_EN.md](CHANGELOG_EN.md) | Open Source (CC0 1.0): [`src/speedup/`](src/speedup/), [`src/pixel25d_viewer/`](src/pixel25d_viewer/) & [`src/patcher/`](src/patcher/)

A total-conversion mod that brings **Football Manager 2006** into the **2024/25** era and beyond: an expanded, audited modern world database (**+48 new playable divisions**, **204/204 playable nations** including England D1-D6 and 23 Brazilian states, **193,762** FM24 player heights/weights, **245,182** FM24 places of birth, **455** verified B-team/U23 links with native parent-club logo fallback, **445 multi-Chairman club boards normalized**, **~211 national team stadiums audited and updated** including Belgium at King Baudouin Stadium, **complete 55-nation 2024/25 UEFA Conference League & Europa League entrant fixes** and **synchronized 55-nation 3-tier UEFA Coefficient Table & Access List**, modernized **France** and **Spain** formats, **15,023-club** FM24 Youth/Training sync, **375** cross-border Reserve Stadiums cleaned, and playable **5-tier Italy** pyramid), a clean-room **CC0 1.0** local executable patcher (`create_fm2006_2024_exe.exe` that builds Large-Address-Aware `fm2006_2024.exe` from your own `fm.exe` without distributing any third-party `.exe`), an open-source **CC0 1.0** C++ engine extension (`fm2006_speedup.dll`, **220** automated tests verified on `main` / **223** on `era-0.1.2`) with **UEFA Nations League enabled by default** (Day-1 dropdown branding, real home national stadiums, Extra Time and Penalties in March play-offs, working June Final Four, clean multi-cycle rollover), **55-nation UEFA Senior and Youth (U-21, U-19, U-23) national squad call-up fixes**, **universal domestic cup stage underflow & draw crash protection (save-compatible)**, **zero-ghost 55-nation UEL/UECL allocation**, **zero blank UEFA club coefficients**, **Weak National Team Grey Player Cap (FIFA 175+)**, **vanilla Match Engine set-piece crash protection**, **World Cup play-off pre-start crash guards**, **freeze-free Huge-DB & Save/Load Acceleration**, **Pixel 2.5D Viewer v2.1 (`F10`)**, smooth **60 FPS HD 2D++ (`F9`)**, **World Cup 2026 / 2030 / 2034 (48 teams)**, **June odd-year UEFA Euro U-21**, calibrated **xG v2**, **5-in-3 / Extra Time / Friendly** substitution rules, **Native Modern Wide v3.2 UI**, and the **100% opt-in Club & Career Ecosystem**.

---

## Choose Your Separate Release Track: `v0.7.3` (Full) vs `v0.4.8` (Base)

Both stable releases share the **2024/25 world database** (`Part 2 lang_db.dat` and `Part 3 people_db.dat` are unchanged from `v0.6.2` through `v0.7.2` and `v0.4.4` through `v0.4.7`, so upgrading only requires **Part 1**), `fm2006_speedup.dll` (including UEFA Nations League enabled by default with Day-1 dropdown branding and real home national stadiums, 55-nation UEFA Senior and Youth national squad fixes, complete 55-nation 2024/25 UEFA Conference League & Europa League entrant closure, zero blank UEFA club coefficients, Weak National Team Grey Player Cap, World Cup intercontinental play-off crash guards, Match Engine set-piece crash fix, and Huge-DB speedups), full `fm2006_modern_wide` v3.2 skin + safe `data/settings/settings.xml`, clean-room `create_fm2006_2024_exe.exe`, and clean defaults (`Mode=manager`, all 5 optional Career Ecosystem modules `Enabled=0`, `[NationsLeague] Enabled=1`, `weak_nt_grey_cap=1`, `throttle_ui_on_continue=0`, `include_russia_in_europe=0`, `unlock_chairman_click=1` in `fm2006_speedup.ini`):

| Release Track | Status | What's Inside | Best For |
|---|---|---|---|
| **[`v0.7.3`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.7.3)** *(Full Edition: UEFA Nations League Default ON + Day-1 Branding + 55-Nation UEFA Senior/Youth Squads + Pixel 2.5D v2.1)* | **Latest - Full** | **Everything in `v0.4.8` (Base) plus Pixel 2.5D Viewer v2.1 (`F10`) and the complete opt-in Career Ecosystem:** UEFA Nations League enabled by default (`[NationsLeague] Enabled=1`) with immediate Day-1 and `World -> International` dropdown branding, real home national stadiums, March Extra Time and Penalties (zero replays), June Final Four + history, and clean 2026 Cycle 2 rollover; 55-nation UEFA Senior, U-21, U-19, and U-23 national squad call-up fixes (eliminating empty squads on Small DB); complete 55-nation UECL/UEL entrant fixes; zero blank UEFA club coefficients; Weak National Team Grey Player Cap; Pixel 2.5D v2.1; plus opt-in DoF 2.0, Club Owner 2.0, Club Campus CAD, Personal Life 2.0, Merch & Sponsors 2.0, Training Studio, Medical Center, Scouting Center 2.0, and Save Armor | Players who want the recommended complete modern remaster with UEFA Nations League, Pixel 2.5D v2.1 (`F10`), HD 2D++ (`F9`), optional Career Ecosystem, and every stability/database fix |
| **[`v0.4.8`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.4.8)** *(Stable - Base Edition: UEFA Nations League Default ON + Day-1 Branding + 55-Nation UEFA Senior/Youth Squads + HD 2D++ `F9`)* | **Stable - Base** | **Clean classic base edition (`pixel25d=0`, no Career Ecosystem payloads):** UEFA Nations League enabled by default (`[NationsLeague] Enabled=1`) with Day-1 dropdown branding, real home national stadiums, March Extra Time and Penalties, June Final Four, and clean Cycle 2 rollover; 55-nation UEFA Senior and Youth (U-21, U-19, U-23) national squad fixes; complete 55-nation 2024/25 UECL/UEL entrant fixes; zero blank UEFA club coefficients; Weak National Team Grey Player Cap; WC intercontinental play-off crash guards; Match Engine set-piece crash fix; ~211 updated national team stadiums; freeze-free Huge-DB speedups; World Cup 48 & Euro U-21; calibrated xG v2; and 5-in-3 / Extra Time substitution rules | Players who want a clean classic Manager experience with smooth Huge-DB performance, the 2024/25 world database, UEFA Nations League, HD 2D++ (`F9`), modern tournaments, and every stability fix |
| **[`era-0.1.2`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/era-0.1.2)** *(Experimental Pre-release: Multi-Era Season Profile Selector + Nations League & 55-Nation Squad Fixes + CC0 Tools)* | **Pre-release - Beta** | **Experimental multi-era engine DLL + 100% CC0 Python tools ONLY (no raw `.dat` or `.exe` files):** everything in `v0.7.3` across both `2024/25` and `2026/27` profiles plus Main Menu Season Profile selector (`2024/25` default + isolated `2026/27` beta), `Gornik Zabrze` & 100% non-blank `2026/27` club coefficients, `2026/27` ENG/ESP EPS polish, save-scoped profile lock, per-season graphics delta overlay (`data/graphics_eras/`), and CC0 migration/validation scripts (`build_db_2026_27.py`, `validate_db_2627.py`, `gen_era_facepack_config.py`) | Testers who want to try the experimental `2026/27` profile architecture locally with their own FM 27 database files while keeping `v0.7.3` / `v0.4.8` as the daily driver |
| **[`Beta 0.1.33`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1.33)** *(Legacy Classic Formats)* | **Classic Formats** | Traditional 2006 UCL/UEL group stages, 32-team WC, 16-team Euro with the 2024/25 DB and speedups | Players who prefer traditional 2006 tournament structures |

---

## What's New in `v0.7.3` (Full) & `v0.4.8` (Base)

### UEFA Nations League Enabled by Default & 55-Nation UEFA Senior/Youth Squads (`v0.7.3` Full & `v0.4.8` Base)
- **UEFA Nations League Default ON (`[NationsLeague] Enabled=1`):**
  - **Day-1 and Dropdown Menu Branding:** Competition branding and UEFA continent placement now run right after database and language loading and before FM 2006 caches the top `World -> International` dropdown menu, eliminating stale `FIFA Confederations Cup` labels on New Game and Load Game.
  - **Real Home National Stadiums:** Group fixtures now resolve each home nation's real national stadium instead of displaying `Unknown Stadium`.
  - **Clean Knockouts, June Finals, and Cycle 2 Rollover:** Stage 4 quarter-finals and play-offs resolve with Extra Time and Penalties (zero unwanted replay fixtures), Stage 5 June Final Four crowns a champion in competition history, and August 2026 Cycle 2 rolls over cleanly.
- **55-Nation UEFA Senior and Youth National Squads Fix:**
  - Eliminates empty 0-player national squads (the `0-11` / `0-19` empty-squad bug) for Serbia, Montenegro, Kosovo, Gibraltar, Netherlands, and all 55 UEFA associations across Senior, U-21, U-19, and U-23 teams on Small, Medium, and Large databases with zero `.dat` edits.
  - Removes legacy Balkan/Gibraltar board-color corruption on national team call-up flags with automatic save-compatible self-healing on load, enforces full Day-1 Senior/U-21/U-19 squads across all 55 UEFA nations, preserves bounded real player pools on Small DB, lifts the restrictive small-nation selection pool filter for all 55 UEFA nations, synchronizes youth teams and home stadiums before Day-1 squad selection, and prevents false grey-player capping before FIFA rankings initialize.
- **Domestic Cup Stage Underflow & Draw Crash Fix (Save-Compatible):**
  - Prevents domestic cup draw crashes (such as `Cupa Romaniei` Round of 32 on 19 September 2024 when reserve/B-team deduplication leaves 78 unique clubs for an 80-team cup) via automatic lower-division club top-up at stage build time, automatic save-compatible rescue at draw time for existing saves, and a universal defensive out-of-bounds slot guard.
- **Clean Defaults Preserved:** `[NationsLeague] Enabled=1`, `Mode=manager`, all 5 optional Career Ecosystem modules `Enabled=0` (opt-in), `pixel25d=1` (`v0.7.3`) / `0` (`v0.4.8`), `unlock_chairman_click=1`, and `weak_nt_grey_cap=1`.

### Included from `v0.7.0` / `v0.7.1` / `v0.7.2` / `v0.4.5` / `v0.4.6` / `v0.4.7`
- **Complete 55-Nation UEFA Closure, Zero Blank Coeffs & Weak-NT Grey Cap:** Strict Season 1 database-tag priority across all 55 UEFA associations, automatic 20% association floor for clubs without 5-year history, and Weak National Team Grey Player Cap (`FIFA rank 175+`).
- **Pixel 2.5D Viewer v2.1 (`F10`, `v0.7.3` Full):** Net ripple & woodwork shake physics, 3 ball-height GK save animations, 512-slot zero-alloc weather/pitch particles, officials/crowd/micro-animations, anti-clumping & clean Y-sorting, real club banners with founding years (`EST.`), crisp zoom levels (`0.32 ms` day to `0.58 ms` night rain at 1080p, 0 heap allocs across 9,941 frames).

**Pixel 2.5D v2.1 Animations Preview:**

https://github.com/user-attachments/assets/33593dbd-c2e0-40c3-a4fa-3df6e7554493

- **Engine & DB Fixes:** Zero-ghost 55-nation UEL/UECL placeholder fix (eliminating 62 ghost clubs per season), exact `112`/`114` UECL Access List counts, unconditional World Cup play-off pre-start crash guards, vanilla Match Engine set-piece taker crash protection, and ~211 audited national team stadiums.

---

## Installation & Release Checksums (`v0.7.3` Full / `v0.4.8` Base)

**Modular 3-Part Install + Clean-Room CC0 Patcher (no copyrighted `.exe` distributed):**
1. Download **Part 1** for your chosen track (`v0.7.3` Full or `v0.4.8` Base), shared **Part 2** (`lang_db.dat`), and shared **Part 3** (`people_db.dat`), and extract all 3 into your FM 2006 (`6.0.2f72973`) directory (next to `fm.exe`), overwriting when prompted.
   - *Upgrading from `v0.6.2` through `v0.7.2` or `v0.4.4` through `v0.4.7`? Both Part 2 (`lang_db.dat`) and Part 3 (`people_db.dat`) are byte-for-byte UNCHANGED, so you **only need Part 1**.*
2. Double-click **`create_fm2006_2024_exe.exe`** once (included inside Part 1, or downloadable separately as the 48.3 KiB `FM2006_Create_2024_EXE_Patcher.zip`). It verifies your own `fm.exe` (`6.0.2f72973`) and creates **`fm2006_2024.exe`** locally without modifying `fm.exe`.
3. Always launch the mod via **`fm2006_2024.exe`** (`fm.exe` remains vanilla and does not load `fm2006_speedup.dll`). Full source code for the patcher is in [`src/patcher/`](src/patcher/).

| File / Package | Size | SHA-256 |
|---|---|---|
| `FM2006_v0.7.3_Part1_Engine_ServerClientDB_Ecosystem_Pixel25D.zip` *(full skin + Pixel 2.5D v2.1 + patcher)* | `27.96 MiB` | `98A6C101F278B59A870855BDEFD945878E84BF15A8BB44E463848885BFA3CB97` |
| `FM2006_v0.4.8_Part1_Engine_ServerClientDB_Base.zip` *(full skin + patcher, Base)* | `25.35 MiB` | `014B5EACBEB70C8DA35A5CE5C0D4396022787A2DFDD18456B01741258D732218` |
| `FM2006_Create_2024_EXE_Patcher.zip` *(standalone patcher for both tracks)* | `48.3 KiB` | `3FDAAA1F36D16FB1E4665B73731764DE49661BC530B3F3AC16BAAA134D6937A5` |
| `FM2006_v0.4.8_v0.7.3_Part2_LangDB_2425.zip` *(shared, unchanged)* | `31.07 MiB` | `FDE91BABC4F882765BA52840195F2650CC9B961A9D328E00DFF95D3AA6A245C3` |
| `FM2006_v0.4.8_v0.7.3_Part3_PeopleDB_2425.zip` *(shared, unchanged)* | `48.09 MiB` | `336AAED99D7EE54CDF8641A456E8C9139F0F66D6C3181ED375E31E2939B67F27` |
| `FM2006_era-0.1.2_MultiEra_Engine_and_CC0_Tools_BETA.zip` *(experimental Pre-release, CC0 only, no `.dat`/`.exe`)* | `1.89 MiB` | `471FC827850FE51429999304D33823770092626226B2833DFC0693DC6989F9E4` |
| `create_fm2006_2024_exe.exe` *(inside Part 1 & Patcher ZIP)* | `87,552 B` | `E072FCCF7FA7CF3092017894591CD50974173E37125176B8C0336D4555758E46` |
| `fm2006_speedup.dll` *(inside `v0.7.3` & `v0.4.8` Part 1, 220/220 tests PASS)* | `3,771,904 B` | `521F6F2BB077A38CD420592C5E40CCBAF78901A3A79BCB4680DB068308A34A00` |
| `fm2006_speedup.dll` *(inside `era-0.1.2` Beta ZIP, 223/223 tests PASS)* | `3,828,736 B` | `B56A2F68E7FB13DC511859DE7E5A14B3CC914E351806DAEF0F7034323D3CCB57` |
| `pixel25d/fm2006_pixel25d_viewer.exe` *(v2.1 inside `v0.7.3` Part 1, 32/32 tests PASS)* | `1,086,976 B` | `D3A6E157060872C98F7946193E1509D4F6CF0C45B1C671F644E5BF6874BE0912` |
| `pixel25d/assets/pixel25d_player_traits.bin` *(inside `v0.7.3` Part 1)* | `1,907,136 B` | `F99AEB7903F734BD07A5F8BE5770C60489E9B0976F0DA2069FFE7497D456B00A` |
| `data/db/server_db.dat` *(inside Part 1)* | `45,550,718 B` | `B38457D94AA58683ABBD5D4D8AEA81724EA8CDB42DFFE03D8E3E53C35089A26B` |
| `data/db/people_db.dat` *(inside Part 3, unchanged)* | `200,715,101 B` | `40880F24C0A8B21BE6E55E9E7BF7373F8C89B20C9EB5BF720A810AA17ADCFD58` |

**Target game version:** Football Manager 2006 **`6.0.2f72973`** (32-bit Windows build, `fm.exe` = 15,904,768 bytes, SHA-256 `3C20470AE0C730D03EB548BC9A80B56E06AB653BBCA89C95F1BD38481FAE5B90` -> generated `fm2006_2024.exe` SHA-256 `B0D1597EC0D77726EBDFC3F6621C8FA16578955490F73EF65682BC2C5D67E5A9`).

---

## Showcase & Screenshots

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
| **`F10`** *(in match, `v0.7.0` Full)* | Toggle **Pixel 2.5D v2.1** Broadcast Match Viewer (`C` = cycle camera, `F12` = cycle zoom, `Tab` = fold stats) |
| **`F9`** *(in match)* | Toggle **HD 2D++** broadcast pitch vs native FM 2006 2D pitch |
| **`F6`** / **`Shift+F6`** | Cycle **MatchAnalytics** overlays (Off -> Shot Map -> xG Timeline -> GPU Heatmap -> Pass Network) |
| **`Alt+LMB`** | Click any player on pitch for personal GPU Heatmap |
| **`F7`** / **`F8`** | Tactical Shape & Compactness (`F7`) / Live "As It Stands" Table (`F8`) |
| **`Ctrl+Shift+S`** | Export `1600x960` Dark Broadcast PNG + JSON Post-Match Report |
| **`Ctrl+Shift+I`** | Native Turbo **Instant Result** with smart auto-subs (`ESC` to abort cleanly) |
| **`Ctrl+Alt+=`** / **`-`** / **`0`** | Adjust HiDPI UI scaling (1080p / 1440p / 4K / 8K) |
| **Main Menu Card** *(`v0.7.0` Full)* | Select Career Mode (`Manager` / `Director of Football` / `Club Owner`) and opt-in Ecosystem modules before New Game (locked per-save in atomic sidecar JSON) |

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
