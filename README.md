# FM 2006 (2024/25) - Modern Conversion Mod (`v0.6.1` Full Ecosystem + Pixel 2.5D v2 | `v0.4.3` Base)

> English | Русский: [README_RU.md](README_RU.md) | Install: [INSTALL_EN.md](INSTALL_EN.md) | Changelog: [CHANGELOG_EN.md](CHANGELOG_EN.md) | Open Source (CC0 1.0): [`src/speedup/`](src/speedup/), [`src/pixel25d_viewer/`](src/pixel25d_viewer/) & [`src/patcher/`](src/patcher/)

A total-conversion mod that brings **Football Manager 2006** into the **2024/25** era and beyond: an expanded, audited modern world database (**+48 new playable divisions**, **204/204 playable nations** including England D1-D6 and 23 Brazilian states, **193,762** FM24 player heights/weights, **245,182** FM24 places of birth, **455** verified B-team/U23 links with native parent-club logo fallback, **authentic Season 1 2024/25 UEFA qualifiers** across UCL/UEL/UECL with Sheriff Tiraspol restored in Moldova Super Liga and UEL Q1, modernized **France** and **Spain** formats, **15,023-club** FM24 Youth/Training sync, **375** cross-border Reserve Stadiums cleaned, and playable **5-tier Italy** pyramid with multi-season promotion/relegation), a clean-room **CC0 1.0** local executable patcher (`create_fm2006_2024_exe.exe` that creates Large-Address-Aware `fm2006_2024.exe` from your own `fm.exe` without distributing any third-party `.exe`), an open-source **CC0 1.0** C++ engine extension (`fm2006_speedup.dll`) with **Huge-DB & Save/Load Performance Acceleration (Module 45A+45B)**, the **Pixel 2.5D v2 Broadcast Match Viewer (`F10`)** alongside smooth **60 FPS HD 2D++ (`F9`)** with fuller goals, **World Cup 2026 / 2030 / 2034 (48 teams)** multi-day knockout scheduling, **June odd-year UEFA Euro U-21**, calibrated **xG v2**, **5-in-3 / Extra Time / Friendly** substitution rules, **Native Modern Wide v3.2 UI** (with fixed recent attribute changes layout and safe fallback font config), and the **100% opt-in Club & Career Ecosystem**.

---

## Choose Your Separate Release Track: `v0.6.1` (Full) vs `v0.4.3` (Base)

Both releases share the audited **2024/25 world database** (Part 2 `lang_db.dat` and Part 3 `people_db.dat` are unchanged from `v0.6.0` / `v0.4.2`, so upgrading players only need Part 1), **fm2006_speedup.dll** (Huge-DB speedup Module 45A+45B, Italy 5-tier promotion/relegation fix, UEL Q1 Sheriff fix, June Euro U-21, WC-48 5-day Round of 32 spread, HD 2D++ bolder goals, optional `[Speedup] include_russia_in_europe=0` toggle, Club Fixtures pre-2024 season filter), full fixed `fm2006_modern_wide` v3.2 skin + safe `data/settings/settings.xml`, clean-room `create_fm2006_2024_exe.exe`, and **100% opt-in vanilla-safe defaults** (`Mode=manager`, all 5 optional Ecosystem modules `Enabled=0`, `include_russia_in_europe=0`, `unlock_chairman_click=1` in `fm2006_speedup.ini`):

| Release Track | Status | What's Inside | Best For |
|---|---|---|---|
| **[`v0.6.1`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.6.1)** *(Full Ecosystem + Pixel 2.5D v2 + Huge-DB Speedup + 2024/25 World DB)* | **Latest - Full** | **Everything in `v0.4.3` (Base) plus Pixel 2.5D v2 (`F10`) and the complete opt-in Career Ecosystem:** 16 body types (6 heights x 3 widths driven by real FM24 height/weight), 13 hairstyles, 5 facial hair styles, 8 skin tones, 9 hair colors, compact 1.9 MB `pixel25d_player_traits.bin` (232,408 players), 8-frame run/sprint cycles + 8 animation groups (0.5-0.8 ms per 1080p frame), plus opt-in DoF 2.0, Club Owner 2.0 + Financial Cockpit, Club Campus CAD, Personal Life 2.0, Merch & Sponsors 2.0, Training Studio live writeback, Medical Center, Scouting Center 2.0, and Save Armor | Players who want the full modern conversion with Pixel 2.5D v2 (`F10`), HD 2D++ (`F9`), Huge-DB performance acceleration, the 2024/25 world database, and the optional Career Ecosystem (`100%` vanilla parity when left off) |
| **[`v0.4.3`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.4.3)** *(Base - Huge-DB Speedup + 2024/25 World DB + Engine Fixes + HD 2D++ `F9`)* | **Stable - Base** | **Focused Base release (no Ecosystem catalogs or Pixel 2.5D viewer payload):** Huge-DB & Save/Load speedup (Module 45A+45B), Italy 5-tier promotion/relegation fix, UEL Q1 Sheriff fix, June odd-year Euro U-21, WC-48 5-day R32 schedule, fixed `player profile.xml` attribute changes checkbox, HD 2D++ enhanced goals, optional `include_russia_in_europe=0` toggle, Club Fixtures pre-2024 season filter, plus all 2024/25 DB, xG v2, and 5-in-3/ET substitution features | Players who want the classic Manager experience with Huge-DB performance speedup, the full 2024/25 world database, HD 2D++ (`F9`), modern tournaments, and every engine fix |
| **[`Beta 0.1.33`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1.33)** *(Legacy Classic Formats)* | **Classic Formats** | Traditional 2006 UCL/UEL group stages, 32-team WC, 16-team Euro with the 2024/25 DB and speedups | Players who prefer traditional 2006 tournament structures |

---

## What's New in `v0.6.1` (Full) & `v0.4.3` (Base)

### Huge-DB & Save/Load Performance Acceleration (Module 45A+45B, 100% Save-Compatible)
- **Fast Compressed Saves (~15x faster in benchmarks):** 256 KB write-coalescing stream buffer, 512 KB save packer buffer, and reusable `zlib` stream pool cut `WriteFile` syscall storms during compressed saves while producing bit-compatible `.fm` files.
- **Directory-Entry Index for Large Graphics Packs:** Fast O(1) lookup across hundreds of thousands of facepack/logo/kit files (`~100x` faster probes, bounded memory, automatic freshness checks), avoiding disk stalls on Continue and screen navigation.
- **Universal 256 KB Read Buffering + RAM Cache:** Buffers sequential `.dat` / save reads and caches hot match-engine offset/kit files in RAM, paired with O(1) B-team lookup, lock-free UID cache, and bit-exact SSE2 integer square-root acceleration (`0` mismatches across 1.5M checked inputs).

### Critical Gameplay, Tournament, Skin & Visual Fixes (`v0.4.3` Base + `v0.6.1` Full)
- **Italy Serie A / Serie B / Serie C / Serie D / Eccellenza Promotion & Relegation Fixed:** Restored the native promotion flag on rebuilt Italian league stages and re-synchronized all 16 Italian pyramid hooks on save reload (also heals existing Season 1 saves automatically on load so Serie A <-> B and lower-tier swaps execute normally every summer).
- **Europa League Q1 Entrants Fixed (Sheriff Tiraspol Restored, No Extra Swedish Club):** Moved Sheriff Tiraspol and Zimbru Chisinau into Moldova Super Liga in `server_db.dat` (0-byte delta in-place fix) and added a per-nation Q1 fallback cap so Sheriff enters UEL Q1 cleanly and no duplicate second Swedish club (such as Halmstad alongside Elfsborg) leaks into Q1.
- **UEFA Euro U-21 Moved to June:** Shifted Group Stage (`Jun 11-18`), Quarter-Finals (`Jun 21-22`), Semi-Finals (`Jun 25`), and Final (`Jun 28`) cleanly into June while keeping odd-year scheduling (`2025, 2027, 2029, 2031`) and pre-Olympic qualification intact.
- **World Cup 2026 / 2030 / 2034 (48 Teams) Knockout Pacing:** Spread Round of 32 (16 matches) across **5 matchdays** (`3+3+4+3+3`) with an exact **3-day rest gap** between Group MD3 end and R32 kickoff, followed by 2-day R16, 2-day QF, 2-day SF, Saturday 3rd Place, and Sunday Final.
- **Skin `fm2006_modern_wide` v3.2 Fix (`Show recent attribute changes`):** Fixed the vertical container layout in `panels/player profile.xml` and attribute table column widths so enabling `"Show recent attribute changes"` keeps Technical, Mental, and Physical columns fully visible with values and training arrows (no bottom panel overlap). Also ships the safe fallback `data/settings/settings.xml` (`fonts/fm main`, preventing `Did not find font resource: vag rounded bt`).
- **HD 2D++ (`F9`) Fuller, Clearer Goals:** Slightly larger, bolder goalposts, crossbar, stanchions, and denser net weave while preserving exact match-engine goal-line geometry and 60 FPS stability.
- **Optional Russian Clubs in Europe Toggle (`[Speedup] include_russia_in_europe=0`):** Suspended by default (`0`). Setting `include_russia_in_europe=1` in `fm2006_speedup.ini` cleanly includes Russian clubs in UCL/UEL/UECL in both Season 1 (`2024/25`) and `2025+` with valid UEFA quotas, 0 duplicates, and active UKR-RUS draw separation.
- **Club Fixtures Season Selector Cleanup:** UI-only filter hides empty pre-2024/25 seasons in the Club Fixtures dropdown (`[LegacyFixes] filter_pre2024_fixtures=1`) without modifying match history or `.fm` saves.

---

## Installation & Release Checksums (`v0.6.1` Full / `v0.4.3` Base)

**Modular 3-Part Install + Clean-Room CC0 Patcher (no copyrighted `.exe` distributed):**
1. Download **Part 1** for your chosen track (`v0.6.1` Full or `v0.4.3` Base), plus shared **Part 2** (`lang_db.dat`) and shared **Part 3** (`people_db.dat`), and extract all 3 into your FM 2006 (`6.0.2f72973`) directory (next to `fm.exe`), overwriting when prompted.
   - *Upgrading from `v0.6.0` or `v0.4.2`? Part 2 (`lang_db.dat`) and Part 3 (`people_db.dat`) are byte-for-byte identical, so you only need to download and extract **Part 1**!*
2. Double-click **`create_fm2006_2024_exe.exe`** once (included inside Part 1, or downloadable separately as the 48.3 KiB `FM2006_Create_2024_EXE_Patcher.zip`). It verifies your own `fm.exe` (`6.0.2f72973`) and creates **`fm2006_2024.exe`** locally without modifying `fm.exe`.
3. Always launch the mod via **`fm2006_2024.exe`** (`fm.exe` remains vanilla and does not load `fm2006_speedup.dll`). Full source code for the patcher is in [`src/patcher/`](src/patcher/).

| File / Package | Size | SHA-256 |
|---|---|---|
| `FM2006_v0.6.1_Part1_Engine_ServerClientDB_Ecosystem_Pixel25D.zip` *(full skin + patcher)* | `27.89 MiB` | `0540602B9FC862EEEDBCFC5C8B93A2AFE19540FC85B29B0B713C8F113A1CA6C7` |
| `FM2006_v0.4.3_Part1_Engine_ServerClientDB_Base.zip` *(full skin + patcher)* | `25.33 MiB` | `7220161EDF13909C155ECD432C107119D412516A7B7EA58913800792D93C3E79` |
| `FM2006_Create_2024_EXE_Patcher.zip` *(standalone patcher for both tracks)* | `48.3 KiB` | `3FDAAA1F36D16FB1E4665B73731764DE49661BC530B3F3AC16BAAA134D6937A5` |
| `FM2006_v0.4.3_v0.6.1_Part2_LangDB_2425.zip` *(shared, unchanged from v0.6.0/v0.4.2)* | `31.07 MiB` | `FDE91BABC4F882765BA52840195F2650CC9B961A9D328E00DFF95D3AA6A245C3` |
| `FM2006_v0.4.3_v0.6.1_Part3_PeopleDB_2425.zip` *(shared, unchanged from v0.6.0/v0.4.2)* | `47.45 MiB` | `0D9130BF5F7B2876A0E6832C01373EEF7B0CA956669B303F25E9ABA0859551B5` |
| `create_fm2006_2024_exe.exe` *(inside Part 1 & Patcher ZIP)* | `87,552 B` | `E072FCCF7FA7CF3092017894591CD50974173E37125176B8C0336D4555758E46` |
| `fm2006_speedup.dll` *(inside Part 1)* | `3,616,256 B` | `52C3C52039AD5991CD6FB78A7AC034050BB02287A29629DB1350608B29F94E44` |
| `data/db/server_db.dat` *(inside Part 1)* | `45,550,718 B` | `30E6EF5FD1E5756E62B24B6B728DAF5962234B02052460C0B1A6DBE8169A0BFF` |
| `pixel25d/fm2006_pixel25d_viewer.exe` *(inside `v0.6.1` Part 1)* | `969,216 B` | `9F06598D3ABD639BC9CEBBB0FC1D44E878896E392C4FA8166BF31BCFBB18C0E7` |
| `pixel25d/assets/pixel25d_player_traits.bin` *(inside `v0.6.1` Part 1)* | `1,907,136 B` | `F99AEB7903F734BD07A5F8BE5770C60489E9B0976F0DA2069FFE7497D456B00A` |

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
| **`F10`** *(in match, `v0.6.1` Full)* | Toggle **Pixel 2.5D v2** Broadcast Match Viewer (`C` = cycle camera, `F12` = cycle zoom, `Tab` = fold stats) |
| **`F9`** *(in match)* | Toggle **HD 2D++** broadcast pitch vs native FM 2006 2D pitch |
| **`F6`** / **`Shift+F6`** | Cycle **MatchAnalytics** overlays (Off -> Shot Map -> xG Timeline -> GPU Heatmap -> Pass Network) |
| **`Alt+LMB`** | Click any player on pitch for personal GPU Heatmap |
| **`F7`** / **`F8`** | Tactical Shape & Compactness (`F7`) / Live "As It Stands" Table (`F8`) |
| **`Ctrl+Shift+S`** | Export `1600x960` Dark Broadcast PNG + JSON Post-Match Report |
| **`Ctrl+Shift+I`** | Native Turbo **Instant Result** with smart auto-subs (`ESC` to abort cleanly) |
| **`Ctrl+Alt+=`** / **`-`** / **`0`** | Adjust HiDPI UI scaling (1080p / 1440p / 4K / 8K) |
| **Main Menu Card** *(`v0.6.1` Full)* | Select Career Mode (`Manager` / `Director of Football` / `Club Owner`) and opt-in Ecosystem modules before New Game (locked per-save in atomic sidecar JSON) |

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
