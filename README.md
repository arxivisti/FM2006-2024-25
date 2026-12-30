# FM 2006 (2024/25) - Modern Remaster (`v0.7.4.1` Full + Pixel 2.5D v2.2 | `v0.4.9.1` Base | `era-0.2.1.1` Multi-Era Beta)

> English | Русский: [README_RU.md](README_RU.md) | Install: [INSTALL_EN.md](INSTALL_EN.md) | Changelog: [CHANGELOG_EN.md](CHANGELOG_EN.md) | Open Source (CC0 1.0): [`src/speedup/`](src/speedup/), [`src/pixel25d_viewer/`](src/pixel25d_viewer/) & [`src/patcher/`](src/patcher/)

A clean-room CC0 1.0 engine remaster for **Football Manager 2006 (`6.0.2f72973`)** featuring an open-source C++ engine extension (`fm2006_speedup.dll`, **229/229** automated tests verified on `main`, **249/249** on `exp/multi-era`), an upgraded **Pixel 2.5D Broadcast Match Viewer (`F10`)** with true player height scaling, **1,823** real club captains wearing armbands, and new goalkeeper/tackle/celebration animations, a clean-room local executable patcher (`create_fm2006_2024_exe.exe` that builds Large-Address-Aware `fm2006_2024.exe` from your own `fm.exe` without distributing any third-party executable), **zero blank national team staff rows** (preserving active veteran national team staff on new games and scrubbing retired ghosts from older saves), **old-save even-year (`2026`/`2028`) World Cup 48 and EURO 24/28 out-of-bounds self-healing**, **save/reload-safe Europa League (`3Q`/`Play-Off`) to Conference League drop-downs with leap-year 2028 protection**, **Match UI polish** (widened Match Team Stats columns + automatic left-sidebar `Match Stats` hiding in neutral AI-vs-AI matches with `Alt+F6` / `Ctrl+F6` override), **UEFA Nations League enabled by default** (Day-1 dropdown branding, real home national stadiums, March Extra Time and Penalties, June Final Four, clean multi-cycle rollover), **World Cup 2026 and EURO 2028 round-tiered stadium capacity floors + EURO multi-day knockout spread (R16 4 days, QF 2 days, SF 2 days)**, **~385 lower-league club-nation null auto-heal**, **55-nation UEFA Senior and Youth (U-21, U-19, U-23) national squad fixes**, **universal domestic cup stage underflow & draw crash protection**, **zero-ghost 55-nation UEL/UECL allocation**, **zero blank UEFA club coefficients**, **Weak National Team Grey Player Cap (FIFA 175+)**, **vanilla Match Engine set-piece crash protection**, **freeze-free Huge-DB & Save/Load Acceleration**, smooth **60 FPS HD 2D++ (`F9`)**, **World Cup 2026 / 2030 / 2034 (48 teams)**, **June odd-year UEFA Euro U-21**, calibrated **xG v2**, **5-in-3 / Extra Time / Friendly** substitution rules, **Native Modern Wide v3.2 XML layouts**, and the **100% opt-in Club & Career Ecosystem**.

> **Clean-Room CC0 1.0 Legal Notice:** GitHub release packages contain ONLY 100% original CC0 1.0 engine binaries, the Pixel 2.5D match viewer, the local executable patcher, XML skin/layout files, and Python database tools. Copyrighted Sports Interactive executables (`fm.exe`), raw database files (`.dat`), SQLite databases, and third-party facepacks or graphics are **NOT** included.

---

## Choose Your Release Track: `v0.7.4.1` (Full) vs `v0.4.9.1` (Base) vs `era-0.2.1.1` (Multi-Era Beta)

Both stable releases (`v0.7.4.1` Full and `v0.4.9.1` Base) share the latest `fm2006_speedup.dll` (**229/229** tests PASS, including zero blank national team staff rows, old-save even-year `2026`/`2028` out-of-bounds self-healing, stateless save/reload-safe Europa League to Conference League drop-downs with leap-year 2028 fix, neutral AI-vs-AI Match Stats sidebar auto-hide, widened `match team stats full.xml` headers, World Cup 2026 & EURO 2028 venue capacity floors and EURO knockout spread, club-nation null auto-heal, UEFA Nations League default ON, 55-nation UEFA Senior/Youth squad fixes, complete 55-nation UECL/UEL entrant closure, Weak National Team Grey Player Cap, Match Engine set-piece crash protection, and Huge-DB speedups), clean-room `create_fm2006_2024_exe.exe`, safe `data/settings/settings.xml`, and clean defaults (`Mode=manager`, all 5 optional Career Ecosystem modules `Enabled=0`, `[NationsLeague] Enabled=1`, `weak_nt_grey_cap=1`, `throttle_ui_on_continue=0`, `include_russia_in_europe=0`, `unlock_chairman_click=1` in `fm2006_speedup.ini`):

| Release Track | Status | What's Inside | Best For |
|---|---|---|---|
| **[`v0.7.4.1`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.7.4.1)** *(Full Edition: Zero Blank NT Staff + Old-Save OOB Heal + Save/Reload EL->UECL & Leap-2028 + Match UI Polish + Upgraded Pixel 2.5D)* | **Latest - Full** | **Everything in `v0.4.9.1` (Base) plus upgraded Pixel 2.5D Viewer (`F10`) and the complete opt-in Career Ecosystem:** true player height scaling, 1,823 real club captains wearing armbands, new goalkeeper/tackle/celebration animations; zero blank national team staff rows; old-save even-year (`2026`/`2028`) WC-48 & EURO 24/28 out-of-bounds self-heal; save/reload-safe EL `3Q`/`Play-Off` -> UECL drop-downs & leap-year 2028 fix; widened Match Team Stats columns & neutral AI-vs-AI Match Stats auto-hide; WC26/EURO28 venue capacity floors & EURO knockout spread; UEFA Nations League default ON; plus opt-in DoF 2.0, Club Owner 2.0, Club Campus CAD, Personal Life 2.0, Merch & Sponsors 2.0, Training Studio, Medical Center, Scouting Center 2.0, and Save Armor | Players who want the recommended complete modern remaster with upgraded Pixel 2.5D (`F10`), HD 2D++ (`F9`), UEFA Nations League, optional Career Ecosystem, and every stability and UI fix |
| **[`v0.4.9.1`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.4.9.1)** *(Stable - Base Edition: Classic Engine + Zero Blank NT Staff + Old-Save OOB Heal + Save/Reload EL->UECL + Match UI Polish + HD 2D++ `F9`)* | **Stable - Base** | **Clean classic base edition (`pixel25d=0`, no Career Ecosystem payloads):** zero blank national team staff rows; old-save even-year (`2026`/`2028`) out-of-bounds self-heal; save/reload-safe EL `3Q`/`Play-Off` -> UECL drop-downs & leap-year 2028 fix; widened Match Team Stats columns & neutral AI-vs-AI Match Stats auto-hide; WC26/EURO28 stadium capacity floors & EURO knockout schedule spread; lower-league club-nation null auto-heal; UEFA Nations League default ON; 55-nation UEFA Senior & Youth squad fixes; zero blank UEFA club coefficients; Weak National Team Grey Player Cap; Match Engine set-piece crash fix; freeze-free Huge-DB speedups; World Cup 48 & Euro U-21; calibrated xG v2; and 5-in-3 / Extra Time substitution rules | Players who want a clean classic Manager experience with smooth Huge-DB performance, UEFA Nations League, HD 2D++ (`F9`), modern tournaments, and every stability and UI fix |
| **[`era-0.2.1.1`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/era-0.2.1.1)** *(Experimental Pre-release: Multi-Era Engine `2005/06`, `2008/09`, `2024/25`, `2026/27` + 2008/09 History & Qualifiers + Retro Faces + v0.7.4.1 Stability Sync)* | **Pre-release - Beta** | **Single-executable Multi-Era engine + era-aware Pixel 2.5D viewer + 100% CC0 Python builders (no `.dat`, `.exe`, `.sqlite`, or facepacks):** 4 selectable season profiles (`2005/06`, `2008/09`, `2024/25`, `2026/27`) with save-scoped lock; full `2008/09` competition history (`1,084` verified 2006-2008 rows with 0 reserve/B-team substitutions) and authentic Year-1 qualifiers (UCL 74, UEFA Cup 117, Intertoto 61, Super Cups, FIFA CWC); smooth 2005/2008 -> modern dynamic inflation economy; historical hosts, `SCG -> SRB + MNE` (2006) split, year-gated match rules (`3 -> 5` subs & away-goals), historical regens, retro facepack overlay & retro 2005-2012 Pixel 2.5D traits; plus ALL `v0.7.4.1` NT staff, OOB, EL->UECL, and Match UI fixes | Testers who want to run multiple historical and future eras (`2005/06`, `2008/09`, `2024/25`, `2026/27`) using their own legally owned FM source databases while keeping `v0.7.4.1` / `v0.4.9.1` as the stable daily driver |
| **[`Beta 0.1.33`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1.33)** *(Legacy Classic Formats)* | **Classic Formats** | Traditional 2006 UCL/UEL group stages, 32-team WC, 16-team Euro with engine speedups | Players who prefer traditional 2006 tournament structures |

---

## What's New in `v0.7.4.1` (Full), `v0.4.9.1` (Base) & `era-0.2.1.1` (Beta)

### Patch Highlights (`v0.7.4.1`, `v0.4.9.1` & `era-0.2.1.1`)
- **Zero Blank National Team Staff Rows (New Games & Existing Saves):**
  - Fixed the exact root cause behind the ~10 remaining unclickable blank-job staff rows across European national teams (such as Germany physio `Josef Schmitt` and 23 other veteran national-team-only staff worldwide): veteran retirement filtering on database load now checks national-team employment so active staff are never converted into retired ghost records.
  - Added a load-time national team roster scrubber that cleans pre-existing retired or role-less ghost rows from older saves automatically, fixed national team scout cleanup on future retirements, and added explicit zero-job / ghost-row counters to `[NT_STAFF_AUDIT]` in `season_audit.log`.
- **Old-Save Even-Year `array access out of bounds` Self-Heal & Dual Warning Telemetry:**
  - Added save-load self-healing for serialized group-stage best-placed indices on older pre-`v0.7.4` saves, plus a candidate-count safety check before best-placed rule evaluation so `2026`/`2028` international tournaments never trigger out-of-bounds warnings.
  - Extended forensic warning logging to cover both engine warning entry points so any future warning modal logs its exact text and caller.
- **Save/Reload-Safe `EL 3Q/PO -> UECL` Drop-Downs & Leap-Year 2028 Fix:**
  - Fixed a leap-year 2028 calendar boundary bug (Thursday, August 31, 2028) that could launch the UEFA Conference League League Phase before late Europa League Play-Off 2nd legs finished.
  - Made Conference League Stage 1 deferral, day-tick rescue, and qualifying club locking completely stateless across save/reload via live competition probes, added live League Stage verification for Europa League Play-Off losers, and swapped unplayed future placeholders so all 13 `EL 3Q` and 12 `EL PO` drop-downs transfer reliably.
- **Match UI Polish (All Tracks, Including `2024/25`):**
  - **Widened Match Team Stats Columns:** Updated `data/skins/fm2006_modern_wide/panels/match team stats full.xml` so column headers render cleanly without clipping.
  - **Neutral AI-vs-AI Match Stats Auto-Hide:** The left-side `Match Stats` overlay is now hidden by default when spectating neutral AI-vs-AI matches (neither team human-managed), while `Alt+F6` / `Ctrl+F6` toggles it manually at any time and human-managed matches remain visible by default.
- **Multi-Era `era-0.2.1.1` Highlights (`exp/multi-era` Pre-release):**
  - Combines all `v0.7.4.1` stability fixes with the complete `2008/09` competition history audit (`1,084` verified 2006-2008 rows mapped strictly to Senior First Teams with 0 reserve/B-team hijacks and `68/68` key titles exact), clean Year-1 `2008/09` European/Super Cup/CWC qualifiers (UCL 74, UEFA Cup 117, Intertoto 61, 0 stale 2005/06 leftovers), retro facepack priority overlay, and era-aware Pixel 2.5D appearances.

### Included from `v0.7.0` through `v0.7.4` / `v0.4.5` through `v0.4.9`
- **World Cup 2026 & EURO 2028 Venues + EURO Knockout Spread:** Round-tiered minimum stadium capacity floors (WC: 40k/50k/70k; EURO: 30k/40k/55k), locked US venues from WC 2026 QF onward (Final at Rose Bowl), and EURO knockouts spread across R16 (4d), QF (2d), and SF (2d).
- **Pixel 2.5D Match Viewer Upgrade (`F10`, Full & Multi-Era):** True player height scaling across the pitch, 1,823 real club captains wearing armbands, and new goalkeeper, tackle, and goal celebration animations.
- **UEFA Nations League Default ON & 55-Nation UEFA Senior/Youth Squads:** Day-1 and `World -> International` dropdown branding, real home national stadiums, March Extra Time and Penalties, June Final Four + history, clean multi-cycle rollover, and full Day-1 Senior/U-21/U-19/U-23 national squads across all 55 UEFA associations.
- **Complete 55-Nation UEFA Closure, Zero Blank Coeffs, Weak-NT Grey Cap & Crash Protection:** Strict Season 1 database-tag priority, automatic 20% association coefficient floor, Weak National Team Grey Player Cap (`FIFA rank 175+`), ~385 lower-league club-nation null auto-heal, universal domestic cup draw crash protection, and vanilla Match Engine set-piece crash protection.

**Pixel 2.5D Animations Preview:**

https://github.com/user-attachments/assets/33593dbd-c2e0-40c3-a4fa-3df6e7554493

---

## Installation & Release Checksums (`v0.7.4.1` Full / `v0.4.9.1` Base / `era-0.2.1.1` Beta)

**Clean-Room CC0 1.0 Package + Local Executable Patcher (no copyrighted `.exe`, `.dat`, or facepacks distributed):**
1. Download the clean-room CC0 package for your chosen track (`FM2006_v0.7.4.1_Full_CC0.zip`, `FM2006_v0.4.9.1_Base_CC0.zip`, or `FM2006_MultiEra_era-0.2.1.1_CC0.zip`) and extract it into your legally owned Football Manager 2006 (`6.0.2f72973`) directory (next to `fm.exe`), keeping your own `data/db/` files in place.
2. Double-click **`create_fm2006_2024_exe.exe`** once (included inside each ZIP, or downloadable separately as the 48.3 KiB `FM2006_Create_2024_EXE_Patcher.zip`). It verifies your own `fm.exe` (`6.0.2f72973`) and creates **`fm2006_2024.exe`** locally without modifying `fm.exe`.
3. Always launch the mod via **`fm2006_2024.exe`** (`fm.exe` remains vanilla and does not load `fm2006_speedup.dll`). Full source code for the patcher is in [`src/patcher/`](src/patcher/).

| File / Package | Size | SHA-256 |
|---|---|---|
| `FM2006_v0.7.4.1_Full_CC0.zip` *(Latest Stable Full + upgraded Pixel 2.5D + patcher)* | `4.91 MiB` | `DB93DFE6F63678AED81D4F9AD49943686DA64CC4F7AD8A9CD99DBF1814F8AAB8` |
| `FM2006_v0.4.9.1_Base_CC0.zip` *(Stable Base + patcher, `pixel25d=0`)* | `1.95 MiB` | `9AC65ECB4826FA3D5CDFF31B706D9D77AB98DE52905AEDF323E124251851DB3A` |
| `FM2006_MultiEra_era-0.2.1.1_CC0.zip` *(Experimental Multi-Era Beta Pre-release, CC0 only)* | `5.78 MiB` | `BB2E69E0DD778AA1ECE88627B4E2012EF4C91C0B34D757E8CCD377001E4F4DA5` |
| `FM2006_Create_2024_EXE_Patcher.zip` *(standalone clean-room patcher)* | `48.3 KiB` | `3FDAAA1F36D16FB1E4665B73731764DE49661BC530B3F3AC16BAAA134D6937A5` |
| `create_fm2006_2024_exe.exe` *(inside all ZIPs)* | `87,552 B` | `E072FCCF7FA7CF3092017894591CD50974173E37125176B8C0336D4555758E46` |
| `fm2006_speedup.dll` *(inside `v0.7.4.1` & `v0.4.9.1`, 229/229 tests PASS)* | `3,792,896 B` | `D675DCB77D9669BE6F8FA25100F5073505E56CA7198A1FE4E0AFDBF42D1A91C6` |
| `fm2006_speedup.dll` *(inside `era-0.2.1.1` Multi-Era Beta, 249/249 tests PASS)* | `3,923,456 B` | `44291110F23C9B5ACB8BE10AEE21DE4DDB01740673D641170A6DF6B7861E8A15` |
| `pixel25d/fm2006_pixel25d_viewer.exe` *(inside `v0.7.4.1` & `era-0.2.1.1`)* | `1,148,416 B` | `97F206B87BB1BB60B9F1B484BE6188C918988823973472AB05207DD311CF5BEC` |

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
| **`F10`** *(in match, `v0.7.4.1` Full)* | Toggle **Pixel 2.5D** Broadcast Match Viewer (`C` = cycle camera, `F12` = cycle zoom, `Tab` = fold stats) |
| **`F9`** *(in match)* | Toggle **HD 2D++** broadcast pitch vs native FM 2006 2D pitch |
| **`F6`** / **`Shift+F6`** | Cycle **MatchAnalytics** overlays (Off -> Shot Map -> xG Timeline -> GPU Heatmap -> Pass Network) |
| **`Alt+F6`** / **`Ctrl+F6`** | Toggle left-side **Match Stats** sidebar manually (auto-hidden by default in neutral AI-vs-AI matches) |
| **`Alt+LMB`** | Click any player on pitch for personal GPU Heatmap |
| **`F7`** / **`F8`** | Tactical Shape & Compactness (`F7`) / Live "As It Stands" Table (`F8`) |
| **`Ctrl+Shift+S`** | Export `1600x960` Dark Broadcast PNG + JSON Post-Match Report |
| **`Ctrl+Shift+I`** | Native Turbo **Instant Result** with smart auto-subs (`ESC` to abort cleanly) |
| **`Ctrl+Alt+=`** / **`-`** / **`0`** | Adjust HiDPI UI scaling (1080p / 1440p / 4K / 8K) |
| **Main Menu Card** *(`v0.7.4.1` Full)* | Select Career Mode (`Manager` / `Director of Football` / `Club Owner`) and opt-in Ecosystem modules before New Game (locked per-save in atomic sidecar JSON) |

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
