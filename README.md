# FM 2006 (2024/25) - Modern Remaster (`v0.7.5.1` Full + Pixel 2.5D v2.2 | `v0.5.1` Base | `era-0.2.5.1` Multi-Era Beta)

> English | Русский: [README_RU.md](README_RU.md) | Install: [INSTALL_EN.md](INSTALL_EN.md) | Changelog: [CHANGELOG_EN.md](CHANGELOG_EN.md) | Open Source (CC0 1.0): [`src/speedup/`](src/speedup/), [`src/pixel25d_viewer/`](src/pixel25d_viewer/) & [`src/patcher/`](src/patcher/)

A clean-room CC0 1.0 engine remaster for **Football Manager 2006 (`6.0.2f72973`)** featuring an open-source C++ engine extension (`fm2006_speedup.dll`, **231/231** automated tests verified on `main`, **253/253** on `exp/multi-era`), the **`PSI_R6025` self-heal crash shield** (eliminating `R6025 - pure virtual function call` crashes in player statistics recording and save serialization on new and existing saves), the **Experimental modular `[TransferMarket]` engine** (`Enabled=1` by default across Full, Base, and Multi-Era; 100% `.fm` save-compatible and disableable anytime via `[TransferMarket] Enabled=0`), an upgraded **Pixel 2.5D Broadcast Match Viewer (`F10`)** with true player height scaling, **1,823** real club captains wearing armbands, and new goalkeeper/tackle/celebration animations, a clean-room local executable patcher (`create_fm2006_2024_exe.exe` that builds Large-Address-Aware `fm2006_2024.exe` from your own `fm.exe` without distributing any third-party executable), **zero blank national team staff rows**, **old-save even-year (`2026`/`2028`) World Cup 48 and EURO 24/28 out-of-bounds self-healing**, **save/reload-safe Europa League (`3Q`/`Play-Off`) to Conference League drop-downs with leap-year 2028 protection**, **Match UI polish** (widened Match Team Stats columns + automatic left-sidebar `Match Stats` hiding in neutral AI-vs-AI matches with `Alt+F6` / `Ctrl+F6` override), **UEFA Nations League enabled by default**, **World Cup 2026 and EURO 2028 stadium capacity floors + EURO multi-day knockout spread**, **~385 lower-league club-nation null auto-heal**, **55-nation UEFA Senior and Youth (U-21, U-19, U-23) national squad fixes**, **universal domestic cup stage underflow & draw crash protection**, **zero-ghost 55-nation UEL/UECL allocation**, **zero blank UEFA club coefficients**, **Weak National Team Grey Player Cap (FIFA 175+)**, **vanilla Match Engine set-piece crash protection**, **freeze-free Huge-DB & Save/Load Acceleration**, smooth **60 FPS HD 2D++ (`F9`)**, **World Cup 2026 / 2030 / 2034 (48 teams)**, **June odd-year UEFA Euro U-21**, calibrated **xG v2**, **5-in-3 / Extra Time / Friendly** substitution rules, **Native Modern Wide v3.2 XML layouts**, and the **100% opt-in Club & Career Ecosystem**.

> **Clean-Room CC0 1.0 Legal Notice:** GitHub release packages contain ONLY 100% original CC0 1.0 engine binaries, the Pixel 2.5D match viewer, the local executable patcher, XML skin/layout files, and Python database tools. Copyrighted Sports Interactive executables (`fm.exe`), raw database files (`.dat`), SQLite databases, and third-party facepacks or graphics are **NOT** included.

---

## Choose Your Release Track: `v0.7.5.1` (Full) vs `v0.5.1` (Base) vs `era-0.2.5.1` (Multi-Era Beta)

Both stable releases (`v0.7.5.1` Full and `v0.5.1` Base) share the latest `fm2006_speedup.dll` (**231/231 + 4/4** tests PASS, including the `PSI_R6025` pure virtual crash shield, **Experimental `[TransferMarket]`** engine, zero blank national team staff rows, old-save even-year `2026`/`2028` out-of-bounds self-healing, stateless save/reload-safe Europa League to Conference League drop-downs with leap-year 2028 fix, neutral AI-vs-AI Match Stats sidebar auto-hide, widened `match team stats full.xml` headers, World Cup 2026 & EURO 2028 venue capacity floors and EURO knockout spread, club-nation null auto-heal, UEFA Nations League default ON, 55-nation UEFA Senior/Youth squad fixes, complete 55-nation UECL/UEL entrant closure, Weak National Team Grey Player Cap, Match Engine set-piece crash protection, and Huge-DB speedups), clean-room `create_fm2006_2024_exe.exe`, safe `data/settings/settings.xml`, and clean defaults (`Mode=manager`, all 5 optional Career Ecosystem modules `Enabled=0`, `[NationsLeague] Enabled=1`, `[TransferMarket] Enabled=1` *(Experimental)*, `weak_nt_grey_cap=1`, `throttle_ui_on_continue=0`, `include_russia_in_europe=0`, `unlock_chairman_click=1` in `fm2006_speedup.ini`):

| Release Track | Status | What's Inside | Best For |
|---|---|---|---|
| **[`v0.7.5.1`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.7.5.1)** *(Full Edition: `PSI_R6025` Shield + Experimental `[TransferMarket]` + Zero Blank NT Staff + OOB Heal + EL->UECL + Match UI Polish + Pixel 2.5D v2.2)* | **Latest - Full** | **Everything in `v0.5.1` (Base) plus upgraded Pixel 2.5D Viewer (`F10`) and the complete opt-in Career Ecosystem:** `PSI_R6025` self-heal crash shield; **Experimental `[TransferMarket]`** modular transfer engine (`Enabled=1`, disableable via `Enabled=0`); true player height scaling, 1,823 real club captains, new goalkeeper/tackle/celebration animations; zero blank national team staff rows; old-save even-year (`2026`/`2028`) OOB self-heal; save/reload-safe EL `3Q`/`Play-Off` -> UECL drop-downs & leap-year 2028 fix; widened Match Team Stats columns & neutral AI-vs-AI Match Stats auto-hide; WC26/EURO28 venue floors; UEFA Nations League default ON; plus opt-in DoF 2.0, Club Owner 2.0, Club Campus CAD, Personal Life 2.0, Merch & Sponsors 2.0, Training Studio, Medical Center, Scouting Center 2.0, and Save Armor | Players who want the recommended complete modern remaster with upgraded Pixel 2.5D (`F10`), HD 2D++ (`F9`), `PSI_R6025` protection, Experimental `[TransferMarket]`, UEFA Nations League, optional Career Ecosystem, and every stability and UI fix |
| **[`v0.5.1`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.5.1)** *(Stable - Base Edition: Classic Engine + `PSI_R6025` Shield + Experimental `[TransferMarket]` + All `v0.7.5.1` Stability & UI Fixes + HD 2D++ `F9`)* | **Stable - Base** | **Clean classic base edition (`pixel25d=0`, no Career Ecosystem payloads):** `PSI_R6025` self-heal crash shield; **Experimental `[TransferMarket]`** modular transfer engine (`Enabled=1`, disableable via `Enabled=0`); zero blank national team staff rows; old-save even-year (`2026`/`2028`) OOB self-heal; save/reload-safe EL `3Q`/`Play-Off` -> UECL drop-downs & leap-year 2028 fix; widened Match Team Stats columns & neutral AI-vs-AI Match Stats auto-hide; WC26/EURO28 stadium capacity floors & EURO knockout schedule spread; lower-league club-nation null auto-heal; UEFA Nations League default ON; 55-nation UEFA Senior & Youth squad fixes; zero blank UEFA club coefficients; Weak National Team Grey Player Cap; Match Engine set-piece crash fix; freeze-free Huge-DB speedups; World Cup 48 & Euro U-21; calibrated xG v2; and 5-in-3 / Extra Time substitution rules | Players who want a clean classic Manager experience with smooth Huge-DB performance, `PSI_R6025` crash protection, Experimental `[TransferMarket]`, UEFA Nations League, HD 2D++ (`F9`), modern tournaments, and every stability and UI fix |
| **[`era-0.2.5.1`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/era-0.2.5.1)** *(Experimental Pre-release: Multi-Era Engine `2005/06`, `2008/09`, `2024/25`, `2026/27` + `SCG->SRB+MNE` & `GIB`/`KOS` + `PSI_R6025` + Experimental `[TransferMarket]`)* | **Pre-release - Beta** | **Single-executable Multi-Era engine + era-aware Pixel 2.5D viewer + 100% CC0 Python builders (no `.dat`, `.exe`, `.sqlite`, or facepacks):** 4 selectable season profiles (`2005/06`, `2008/09`, `2024/25`, `2026/27`) with save-scoped lock; July 2006 `SCG -> SRB + MNE` league split + `2007/08` Montenegrin UEFA slots; year-gated Gibraltar (`2013/2014`) & Kosovo (`2016/2017`) club/UEFA admission; `PSI_R6025` shield & **Experimental `[TransferMarket]`** (`Enabled=1`); multi-era kit & reputation sync tooling (`tools/sync_era_kits_and_reps.py`); full `2008/09` competition history (`1,084` verified 2006-2008 rows, 0 reserve leaks) and authentic Year-1 qualifiers; smooth 2005/2008 -> modern dynamic inflation economy; historical hosts, year-gated match rules (`3 -> 5` subs & away-goals), historical regens, retro facepack overlay & retro Pixel 2.5D traits; plus ALL `v0.7.5.1` stability and Match UI fixes | Testers who want to run multiple historical and future eras (`2005/06`, `2008/09`, `2024/25`, `2026/27`) using their own legally owned FM source databases while keeping `v0.7.5.1` / `v0.5.1` as the stable daily driver |
| **[`Beta 0.1.33`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1.33)** *(Legacy Classic Formats)* | **Classic Formats** | Traditional 2006 UCL/UEL group stages, 32-team WC, 16-team Euro with engine speedups | Players who prefer traditional 2006 tournament structures |

---

## What's New in `v0.7.5.1` (Full), `v0.5.1` (Base) & `era-0.2.5.1` (Beta)

### Highlights (`v0.7.5.1`, `v0.5.1` & `era-0.2.5.1`)
- **`[TransferMarket]` New-Game OOB Hotfix (`v0.7.5.1` / `v0.5.1` / `era-0.2.5.1`):** Fixed the infinite New-Game `Warning: array access out of bounds` popup in `[TransferMarket]` squad-depth scanning, corrected player-to-person layout and inline contract clause handling, and added raw-stack warning telemetry.
- **`PSI_R6025` Self-Heal Shield (Fixes `R6025 - pure virtual function call`):**
  - Eliminates `Microsoft Visual C++ Runtime Error R6025 - pure virtual function call` and null-vtable crashes inside `PLAYER_STATS_INFO` (save, destructor, clear, set, and add paths) by safely healing corrupted or freed stat slots on the fly on both new games and existing `.fm` saves.
- **Experimental `[TransferMarket]` Modular Engine (`Enabled=1` by Default in `v0.7.5.1`, `v0.5.1`, and `era-0.2.5.1`):**
  - Brings 10 modular modern transfer improvements (Age/PA wonderkid pricing with signed 32-bit overflow protection, Final Contract Year discount & seller willingness boost, year-gated inflation curve, AI squad anti-hoarding, 18-21 youth development loans, free-agent post-window wage decay, modern transfer flows strictly gated to seasons `2023+`, native Loan Future Fee, AI sell-on percentages & Spain/Portugal/Brazil release clauses, and 48-hour Deadline Day activity).
  - **Experimental & 100% Opt-Out:** Fully `.fm` save-compatible; set `[TransferMarket] Enabled=0` in `fm2006_speedup.ini` anytime (or disable individual submodules) to revert immediately to 100% classic FM 2006 transfer market behavior.
- **Multi-Era `era-0.2.5.1` Highlights (`exp/multi-era` Pre-release):**
  - Adds July 2006 `SCG -> SRB + MNE` club-league separation (`Prva Liga SCG` split + `2007/08` Montenegrin UEFA slots), year-gated Gibraltar (`2013/2014`) & Kosovo (`2016/2017`, 14 canonical clubs) club and UEFA qualification activation, and clean-room kit/colour & club reputation sync tooling (`tools/sync_era_kits_and_reps.py`) verified across all 4 eras (`srv!=cli=0`, `bad_sty=0`, `low_ctr=0`).
- **Synced Stability & Match UI Fixes (All Tracks):**
  - Zero blank national team staff rows (`Josef Schmitt` & veteran NT staff protection + old-save scrubber + scout cleanup), old-save even-year `2026`/`2028` `array access out of bounds` self-heal + dual warning telemetry, stateless save/reload-safe `EL 3Q/PO -> UECL` drop-downs + leap-year 2028 fix, widened `data/skins/fm2006_modern_wide/panels/match team stats full.xml` columns, and neutral AI-vs-AI `Match Stats` left-sidebar auto-hide (`Alt+F6` / `Ctrl+F6`).

### Included from `v0.7.0` through `v0.7.4` / `v0.4.5` through `v0.4.9`
- **World Cup 2026 & EURO 2028 Venues + EURO Knockout Spread:** Round-tiered minimum stadium capacity floors (WC: 40k/50k/70k; EURO: 30k/40k/55k), locked US venues from WC 2026 QF onward (Final at Rose Bowl), and EURO knockouts spread across R16 (4d), QF (2d), and SF (2d).
- **Pixel 2.5D Match Viewer Upgrade (`F10`, Full & Multi-Era):** True player height scaling across the pitch, 1,823 real club captains wearing armbands, and new goalkeeper, tackle, and goal celebration animations.
- **UEFA Nations League Default ON & 55-Nation UEFA Senior/Youth Squads:** Day-1 and `World -> International` dropdown branding, real home national stadiums, March Extra Time and Penalties, June Final Four + history, clean multi-cycle rollover, and full Day-1 Senior/U-21/U-19/U-23 national squads across all 55 UEFA associations.
- **Complete 55-Nation UEFA Closure, Zero Blank Coeffs, Weak-NT Grey Cap & Crash Protection:** Strict Season 1 database-tag priority, automatic 20% association coefficient floor, Weak National Team Grey Player Cap (`FIFA rank 175+`), ~385 lower-league club-nation null auto-heal, universal domestic cup draw crash protection, and vanilla Match Engine set-piece crash protection.

**Pixel 2.5D Animations Preview:**

https://github.com/user-attachments/assets/33593dbd-c2e0-40c3-a4fa-3df6e7554493

---

## Installation & Release Checksums (`v0.7.5.1` Full / `v0.5.1` Base / `era-0.2.5.1` Beta)

**Clean-Room CC0 1.0 Package + Local Executable Patcher (no copyrighted `.exe`, `.dat`, or facepacks distributed):**
1. Download the clean-room CC0 package for your chosen track (`FM2006_v0.7.5.1_Full_CC0.zip`, `FM2006_v0.5.1_Base_CC0.zip`, or `FM2006_MultiEra_era-0.2.5.1_CC0.zip`) and extract it into your legally owned Football Manager 2006 (`6.0.2f72973`) directory (next to `fm.exe`), keeping your own `data/db/` files in place.
2. Double-click **`create_fm2006_2024_exe.exe`** once (included inside each ZIP, or downloadable separately as the 48.3 KiB `FM2006_Create_2024_EXE_Patcher.zip`). It verifies your own `fm.exe` (`6.0.2f72973`) and creates **`fm2006_2024.exe`** locally without modifying `fm.exe`.
3. Always launch the mod via **`fm2006_2024.exe`** (`fm.exe` remains vanilla and does not load `fm2006_speedup.dll`). Full source code for the patcher is in [`src/patcher/`](src/patcher/).

| File / Package | Size | SHA-256 |
|---|---|---|
| `FM2006_v0.7.5.1_Full_CC0.zip` *(Latest Stable Full + upgraded Pixel 2.5D + patcher)* | `5.01 MiB` | `8DB60656F86D96BB789CD1BA670E10739E7EDE8C63A0B12E485D1005C17906B3` |
| `FM2006_v0.5.1_Base_CC0.zip` *(Stable Base + patcher, `pixel25d=0`)* | `2.05 MiB` | `2AD24710100CA8EF36E9CD65731AD0A9313A8FF3806C19F774EEFD1B37E82810` |
| `FM2006_MultiEra_era-0.2.5.1_CC0.zip` *(Experimental Multi-Era Beta Pre-release, CC0 only)* | `5.90 MiB` | `9390561AF073A2D2A17FD46F3EAC8ACAB360DC81DC5AEB669CCBAB599D618218` |
| `FM2006_Create_2024_EXE_Patcher.zip` *(standalone clean-room patcher)* | `48.3 KiB` | `3FDAAA1F36D16FB1E4665B73731764DE49661BC530B3F3AC16BAAA134D6937A5` |
| `create_fm2006_2024_exe.exe` *(inside all ZIPs)* | `87,552 B` | `E072FCCF7FA7CF3092017894591CD50974173E37125176B8C0336D4555758E46` |
| `fm2006_speedup.dll` *(inside `v0.7.5.1` & `v0.5.1`, 231/231 + 4/4 tests PASS)* | `4,026,368 B` | `A7BDFF7DE7D92F8D4781FC8F76A80D27C5F279F8F588C2E7E6FC029922F07A08` |
| `fm2006_speedup.dll` *(inside `era-0.2.5.1` Multi-Era Beta, 253/253 + 4/4 tests PASS)* | `4,174,336 B` | `0D67F198545551F7A0602AA4509EB638038967114C4EB0694E9A45A3C86CE008` |
| `pixel25d/fm2006_pixel25d_viewer.exe` *(inside `v0.7.5.1` & `era-0.2.5.1`)* | `1,148,416 B` | `97F206B87BB1BB60B9F1B484BE6188C918988823973472AB05207DD311CF5BEC` |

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
| **`F10`** *(in match, `v0.7.5.1` Full)* | Toggle **Pixel 2.5D** Broadcast Match Viewer (`C` = cycle camera, `F12` = cycle zoom, `Tab` = fold stats) |
| **`F9`** *(in match)* | Toggle **HD 2D++** broadcast pitch vs native FM 2006 2D pitch |
| **`F6`** / **`Shift+F6`** | Cycle **MatchAnalytics** overlays (Off -> Shot Map -> xG Timeline -> GPU Heatmap -> Pass Network) |
| **`Alt+F6`** / **`Ctrl+F6`** | Toggle left-side **Match Stats** sidebar manually (auto-hidden by default in neutral AI-vs-AI matches) |
| **`Alt+LMB`** | Click any player on pitch for personal GPU Heatmap |
| **`F7`** / **`F8`** | Tactical Shape & Compactness (`F7`) / Live "As It Stands" Table (`F8`) |
| **`Ctrl+Shift+S`** | Export `1600x960` Dark Broadcast PNG + JSON Post-Match Report |
| **`Ctrl+Shift+I`** | Native Turbo **Instant Result** with smart auto-subs (`ESC` to abort cleanly) |
| **`Ctrl+Alt+=`** / **`-`** / **`0`** | Adjust HiDPI UI scaling (1080p / 1440p / 4K / 8K) |
| **Main Menu Card** *(`v0.7.5.1` Full)* | Select Career Mode (`Manager` / `Director of Football` / `Club Owner`) and opt-in Ecosystem modules before New Game (locked per-save in atomic sidecar JSON) |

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
