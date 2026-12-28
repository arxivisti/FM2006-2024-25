# FM 2006 (2024/25) - Modern Conversion Mod (`v0.5.9.3` Full Ecosystem + Pixel 2.5D | `v0.4.1.12` Base + Pixel 2.5D)

> English | Русский: [README_RU.md](README_RU.md) | Install: [INSTALL_EN.md](INSTALL_EN.md) | Changelog: [CHANGELOG_EN.md](CHANGELOG_EN.md) | Open Source (CC0 1.0): [`src/speedup/`](src/speedup/)

A total-conversion mod that brings **Football Manager 2006** into the **2024/25** era and beyond: a rebuilt and audited modern world database (exact birth dates across 459k players/staff, 22,383 restored unemployed manager/staff roles, **29,022** native Preferred Moves, **54/54** authentic 2024/25 UEFA European Cup entrants, **15,023-club FM24 Youth/Training sync**, **375 cross-border Reserve Stadiums cleaned**), a Large-Address-Aware executable (`fm2006_2024.exe`), an open-source **CC0 1.0** C++ runtime hook and speedup library (`fm2006_speedup.dll`), a **playable 5-tier Italy 2024/25 pyramid (Serie A to Eccellenza + U23 B-teams)** with crash-proof **Coppa Italia (72)** and **Coppa Italia Serie C (90)** draws, the **Pixel 2.5D Broadcast Match Viewer (`F10`)** alongside smooth **60 FPS HD 2D++ (`F9`)**, **WC-2026 confederation-separated 12x4 group draw and AFC qualifier fix**, **5-in-3 substitution window counter with reliable free Halftime**, **MatchAnalytics `xG` fix**, **RUS-UKR friendly separation**, **clickable Chairman and Directors on Club Info, Staff, and Board screens**, **Native Modern Wide v3.2 UI Overhaul**, **optional opt-in Club and Career Ecosystem** (Director of Football 2.0, Club Owner 2.0 + Financial Cockpit, Architectural Campus Blueprint, Personal Life 2.0 + Market Manager Contracts, Merch and Sponsors 2.0, Training Studio live writeback, Medical Center, and Scouting Center 2.0), **Direct2D MatchAnalytics**, **Turbo Instant Result** with smart native auto-subs, **live UEFA Homegrown registration**, **WC-2026 15-stadium multi-host pool and Sunday Finals**, and **Living World** inactive leagues/trophies.

---

## Choose Your Separate Release Track: `v0.5.9.3` (Full Ecosystem) vs `v0.4.1.12` (Base DB + Engine Fixes)

Both releases share the verified **`182/182`** x86 test suite (solo run), **`8/8`** Dual Live Smoke (`VEH=0`, `dGDI=+0`, `dUSER=+0`), **`31/31`** DB integrity audit (`0 B delta`, `0 UID drift`), **3-Season Reference Harness (`PASS`, `0` errors, `7/7` negative detectors)**, **3-Season Italy 5-Tier + Cups Rollover Harness (`PASS`, `22,224` matches, July 20 draws 2024/2025/2026 OK, `Coppa=72`, `CoppaC=90`)**, **Pixel 2.5D Self-Test (`5/5 PASS`, `0.33 ms/frame`)**, and **`100% opt-in` vanilla-safe defaults** (`Mode=manager`, all 5 optional Ecosystem modules `Enabled=0`, `[LegacyFixes] unlock_chairman_click=1`, `[BalanceHooks] ukr_rus_filter=1`, `[Match3D] pixel25d=1` in `fm2006_speedup.ini`):

| Release Track | Status | What's Inside | Best For |
|---|---|---|---|
| **[`v0.5.9.3`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.5.9.3)** *(Full Ecosystem + Native Modern Wide v3.2 + HD 2D++ & Pixel 2.5D `F10`)* | **Latest - Full Ecosystem** | **Everything in `v0.4.1.12` plus the complete opt-in v0.5.x Ecosystem and UI Overhaul:** HD 2D++ 2nd-goal stutter root-cause fix (`60 FPS` pacing + `70 Hz` Pixel 2.5D pump), Save / Load Last Game / Cyrillic save-path `.fm.ecosystem.json` persistence fix, Half-Time free substitution window & `Player Ratings` idle fast-path fix, Training Studio 24 custom schedules & ID writeback, Merch & Sponsors 3-ledger `ACTUAL_CLUB_FINANCE` writeback + gradual weekly sales + Serie D calibration + 14-day Board auto-signing + 250k native sponsor scan, Scouting Center 2.0 Realistic Targets filter + Country selector + CP1251/Cyrillic/diacritics search, Campus 2.0 3-ledger `Ground Maintenance` + legacy v0.5.0 cleanup, DoF 2.0, Owner 2.0 + Financial Cockpit, Personal Life 2.0, Medical Center, and 60-year anti-inflation balance | Players who want the full modern UI overhaul, Italy 5-tier pyramid, Pixel 2.5D (`F10`), every match and DB fix, and the optional Club/Career Ecosystem (`182/182` x86 PASS, `8/8` Dual Live Smoke PASS, `100%` vanilla parity when left off) |
| **[`v0.4.1.12`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.4.1.12)** *(Base Branch - Engine & Match Fixes + Italy 5-Tier + HD 2D++ & Pixel 2.5D `F10`)* | **Stable - Base Branch** | **Focused Base DB and Engine Release (no Ecosystem catalogs):** HD 2D++ 2nd-goal stutter root-cause fix (`PWP::recalc_layout` 4 FPS collapse resolved, `60 FPS` pacing, `0` mid-match RT allocations, `108 ms` replay freeze removed, `70 Hz` coordinate pump for Pixel 2.5D), Half-Time free substitution window (`5-in-3`) across `Player Ratings` / `45+X'` stoppage / save switches + `Player Ratings` idle fast-paths, playable 5-tier Italy 2024/25 pyramid & July 20 Coppa Italia Serie C fix, 15,023-club FM24 Youth/Training sync, 375 cross-border Reserve Stadium cleanup, MatchAnalytics `xG` fix, WC-2026 confederation-separated draw & AFC fix, RUS-UKR friendly separation, clickable Chairman & Directors, Turbo Instant Result | Players who want the classic Manager experience with the playable 5-tier Italy 2024/25 pyramid, audited FM24 youth and stadium DB, smooth HD 2D++ (`F9`) & Pixel 2.5D (`F10`), fixed xG and 5-in-3 subs, and all engine bugfixes |
| **[`Beta 0.1.33`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1.33)** *(Legacy Classic Formats)* | **Classic Formats** | Traditional 2006 UCL/UEL group stages, 32-team WC, 16-team Euro with the 2024/25 DB and speedups | Players who prefer traditional 2006 tournament structures |

---

## What's New in `v0.5.9.3` & `v0.4.1.12`

- **HD 2D++ (`F9`) 2nd-Goal Stutter Root-Cause Fix (`hd2d_overlay_mod.h`):** Fixed the `PWP::recalc_layout` 4 FPS collapse that occurred starting from the 2nd goal in live matches, restoring rock-solid 60 FPS pacing with `0` mid-match RenderTarget allocations, eliminating the `108 ms` replay freeze, and adding a `70 Hz` post-step coordinate pump that also smooths Pixel 2.5D (`F10`) playback.
- **Half-Time Free Substitution Window (`5-in-3`) & `Player Ratings` Idle Fast-Paths (`match_rules_v04_mod.h`, `var_mod.h`, `instant_result_mod.h`):**
  - Fixed the intermittent bug where a Half-Time substitution via `"Return to match? Yes"` on `Player Ratings` or after switching saves (`Save A -> Save B`) was counted as a live window. Added full sub-tracker reset on `DATABASE::clear` (`0x00A04860`) and save load, screen-independent `10 Hz` clock/HT sync via `MATCH_CONTROLLER::tick` (`0x0064A0F0`), and `45+X'` 1st-half stoppage protection so `45+1'`/`45+2'` stays paid without poisoning the 2nd-half latch.
  - Eliminated per-step background overhead on `Player Ratings` (pitch hidden): moved the VAR `ev_slice > cur_slice + 3` check ahead of the yellow-card scan loop, added idle peek throttling (`25 ms` VAR / `250 ms` non-VAR), added a `2 ns` Instant Result idle fast-skip on `MATCH_CONTROLLER::tick`, and paused ecosystem background scans during live matches.
- **Save / Load Last Game / Cyrillic Save-Path Persistence Fix (`v0.5.9.3`, `dof_mode_mod.h`, `save_armor_mod.h`):** Fixed `.fm.ecosystem.json` sidecar persistence across Save, Rolling Save V2, Load Last Game, and Cyrillic/Unicode save paths via `SAVE_PACKER` hooking, full Unicode path handling, and MSLU hook chaining.
- **Ecosystem Polish (`v0.5.9.3`):**
  - **Training Studio (`training_medical_v2_mod.h`):** Up to 24 custom/imported schedules with paging, auto-pick, and stable schedule-ID writeback to `TRAINING_MGR`.
  - **Merch & Sponsors (`merch_sponsors_v2_mod.h`):** 3-ledger `ACTUAL_CLUB_FINANCE` writeback, gradual weekly merch sales, Serie D sponsor calibration, 14-day Board auto-signing in Manager mode, and 250k native sponsor scan.
  - **Scouting Center 2.0 (`scouting_center_v2_mod.h`):** Realistic Targets filter, Country selector sync, and CP1251/Cyrillic/diacritics search.
  - **Campus 2.0 (`campus_native_v2_mod.h`):** 3-ledger `Ground Maintenance` accounting, expired native sponsor filter, and legacy v0.5.0 tick cleanup.

### Verification Summary (`v0.5.9.3` / `v0.4.1.12`)
- **`182/182`** x86 automated engine, GPU smoothness, UI, and regression tests **PASS** (solo run, `0` failures, `0` skips)
- **`8/8`** Dual Live Smoke **PASS** (Vanilla Parity `4/4` + Full Ecosystem `4/4`, `VEH=0`, `dGDI=+0`, `dUSER=+0`)
- **`11/11`** Protected SHA-256 check **PASS** (3 immutable anchors + 8 database files unchanged, `0 B delta`)
- **Opt-in INI Defaults Verified:** `Mode=manager`, all 5 optional ecosystem modules `Enabled=0`, `unlock_chairman_click=1`, `pixel25d=1`

---

## Previous Highlights (`v0.5.9` & `v0.4.1.10`)

- **Coppa Italia Serie C July 20 Crash Fix (`0x00C0C210` -> `0x0079F636`):** Fixed the live `ACCESS_VIOLATION` on July 20 in `ITA_C_CUP::split_coppa_byes` via an inline hook guaranteeing `byes = 30, groups = 60 (12x5)` and exact `Coppa Italia` entrant count `20 Serie A + 20 Serie B + 30 Serie C + 2 Serie D = 72`.
- **Global FM 2024 Club Youth Academy / Youth Setup / Training Sync (`15,023` Clubs, `0 B delta`):** Corrected the 1-column FM24 `table_extra_3.dat` offset across `Training (+0xEB)`, `Youth Academy (+0xE0)`, and `Youth Setup (+0xE1)` without inflating global regen averages.
- **Global Cross-Border Reserve Stadium & Nearby Stadium Cleanup (`0 B delta`):** Preserved 3 legitimate cross-border clubs (Cardiff City, Wrexham, The New Saints FC) and reset 375 erroneous foreign Reserve Stadiums plus 87 intercontinental Nearby Stadium links in-place.
- **Italy 2024/25 Playable 5-Tier Pyramid (Serie A to Eccellenza):** Serie A (`20`), Serie B (`20`), Serie C (`3x20 = 60`, incl. `Atalanta U23`, `Milan Futuro`, `Juventus Next Gen`), playable Serie D (`9x18 = 162`), playable Eccellenza (`9x18 = 162`), and Promozione Pool (`260`).
- **MatchAnalytics `xG = 0.01` Bug Fix & ~18% Smaller HD 2D++ Ball:** Instant 2nd-half goal-side flip, header/cross striker snap, goal-line angle preservation, and sleeker ball radius (`0.56x -> 0.46x`).

---

## Previous Highlights (`v0.5.7` / `v0.4.1.8` & `v0.5.6` / `v0.4.1.7`)

### 1. Pixel 2.5D Broadcast Match Viewer (`F10`)
Press **`F10`** during any live 2D match to toggle the retro **Pixel 2.5D** broadcast pitch overlay (zero impact on match calculation determinism; outside the match pitch, `F10` still opens Club Campus).
- **HD 2D++ (`F9`) stays running underneath:** 5-in-3 substitution windows, live MatchAnalytics (`F6`/`F7`/`F8`), VAR v2 offside lines, and polyphonic audio continue seamlessly.
- **Visual Fidelity & Controls:** Multiple camera angles (**`C`**), zoom levels (**`F12`**), tab-folding live stats (**`Tab`**), 33 kit patterns, evening 52,000+ crowd stands with club flags and banners, live goal celebrations and cards, dynamic rain splashes, and a 60,000+ player appearance database (`pixel25d/assets/player_appearance.bin`).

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

### 2. World Cup 2026 Confederation-Separated 12x4 Draw, AFC Qualifier Fix & RUS-UKR Separation
- **WC-2026 Draw (`modern_wc48_mod.h`):** Deterministic 4-pot draw placing hosts USA, Mexico, and Canada in Pot 1 across 3 distinct groups, enforcing max 1 non-UEFA team per group and 1 to 2 UEFA teams per group (`100/100` seeds `confed_viol=0`, `uefa_bad=0`).
- **AFC Qualifier Fix:** Ensures eliminated Round 3 4th-place teams never auto-qualify (`afc_r3_4th_place_auto=0`); selects 8 direct + 1 Intercontinental Play-off cleanly.
- **RUS (791) / UKR (800) Friendly Separation (`balance_hooks_mod.h`):** Hooked all 4 native club and national team friendly scheduling chokepoints under `[BalanceHooks] ukr_rus_filter=1`.

### 3. Clickable Chairman & Directors Across All Screens (Default ON)
Unlocked all 4 native binary link gates (`0x008B6370`, `0x004F282A`, `0x0050733B`, `0x008BAB20`) and added the native clickable Chairman row on Club Information (`team information.xml`), opening `PERSON_SCREEN (0x00EAC244)` with the Personal tab visible (`[LegacyFixes] unlock_chairman_click=1` enabled by default).

<p align="center">
<img src="docs/screenshots/v056/chairman_clubinfo.png" alt="Club Information - Native Clickable Chairman Row" width="49%">
<img src="docs/screenshots/v056/chairman_profile.png" alt="Chairman Native Profile Opened via Mouse Click" width="49%">
</p>

---

## Native Modern Wide v3.2 UI & `v0.5.x` Ecosystem Showcase

All panels render directly in FM 2006's native color palette and section-list architecture (audited across **452 screens** in RU and EN across 4 resolutions: `0` clipped labels, `0` overlaps, `0` hit overlaps, `0` raw hex leaks, `dGDI=+0`, `dUSER=+0`).

### Redesigned Main Menu, Native Sidebar & Upgraded MatchAnalytics
<p align="center">
<img src="docs/screenshots/v055/main_menu_1920x1080.png" alt="Redesigned Main Menu with 1-Click Career Mode and Opt-In Ecosystem Modules" width="49%">
<img src="docs/screenshots/v055/match_analytics.png" alt="Upgraded Direct2D MatchAnalytics Sidebar and Pitch Overlays" width="49%">
</p>
<p align="center">
<img src="docs/screenshots/v055/home_sidebar_1920x1080.png" alt="Native Section-List Left Sidebar Integration in Modern Wide v3.2" width="49%">
<img src="docs/screenshots/v055/dof_overview_1920x1080.png" alt="Director of Football 2.0 Hub - Board, Head Coach DNA, and Recruitment" width="49%">
</p>

### Club Campus CAD Blueprint, Owner Financial Cockpit & Personal Life 2.0
<p align="center">
<img src="docs/screenshots/v055/campus_1920x1080.png" alt="Club Campus 2.0 - Architectural CAD Masterplan Blueprint on Native FM 2006 Facilities" width="49%">
<img src="docs/screenshots/v055/owner_overview_1920x1080.png" alt="Club Owner 2.0 - Shares, Club Valuation, Board Control, and Takeover Market" width="49%">
</p>
<p align="center">
<img src="docs/screenshots/v055/owner_finances_1920x1080.png" alt="Owner Financial Cockpit - Live P&L, PSR Compliance, Loans, and Dividends" width="49%">
<img src="docs/screenshots/v055/personal_1920x1080.png" alt="Personal Life 2.0 - Market Salary, Comfort Tiers, Family, and Academy Son" width="49%">
</p>

### Merch & Sponsors 2.0, Training Studio (Live Writeback), Medical Center & Scouting Center 2.0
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

## Included Foundation & Engine Fixes

- **World Cup 2026 15-Stadium Multi-Host Pool & Sunday Finals:** Verified across 15 USA/MEX/CAN venues with Sunday July 19, 2026 Final.
- **Authentic 2024/25 UEFA Starting Entrants (54/54 Nations) & Lower-Division Cleanup:** Exact 2024/25 UCL/UEL/UECL entrants worldwide and `0` lower-division clubs in UCL.
- **Russian Naming (`Dynamo`) & B-Teams:** Standardized Russian clubs to `Dynamo` (`0 B` delta) and restored `Dynamo-2 Moscow`, `Zenit-2`, `Rubin-2`, `Baltika-2`, `Spartak Moscow 2`.
- **Engine Speedups (DLL v58+):** `53.8x` faster launch with huge graphics packs (`~171 s -> 3.2 s`), `3.66x` faster New Game creation, `2.5x-3.5x` faster weekly simulation, SIMD `zlib-ng` saving (~1 s), Save Fortress atomic saves, HiDPI scaling up to 4K/8K, 205 playable nations, 459k exact DOBs, 22,383 restored unemployed staff roles, **29,022** Preferred Moves, and **Living World** inactive leagues/trophies.

**Target game version:** Football Manager 2006 **`6.0.2f72973`** (32-bit Windows build, `fm.exe` = 15,904,768 bytes, SHA-256 `3c20470ae0c730d03eb548bc9a80b56e06ab653bbca89c95f1bd38481fae5b90`).

---

## Release Checksums (`v0.5.9.3` / `v0.4.1.12`)

**Modular 3-Part Install:** Extract Part 1, Part 2 (`lang_db.dat`), and Part 3 (`people_db.dat`) into your FM 2006 folder (overwriting when prompted).

| Package | Size | SHA-256 |
|---|---|---|
| `FM2006_v0.5.9.3_Part1_Engine_ServerClientDB_Ecosystem.zip` | `23.78 MiB` | `27E97313A2E6EB62875192F08ABF30720BA17111FEDAB2CDECBFA3E7D7D8B677` |
| `FM2006_v0.4.1.12_Part1_Engine_ServerClientDB.zip` | `23.67 MiB` | `39348AE79F7A4EBCE6172B98C3F59788ECD3B7AB7B0269024D2DBC0872B4C779` |
| `FM2006_v0.4.1.12_v0.5.9.3_Part2_LangDB_Italy2425.zip` | `31.42 MiB` | `1361763B2F79E24BC2EFA7D1387BEE32EA77C9936DCDB415F9C5ADD29D3B4EB4` |
| `FM2006_v0.4.1.12_v0.5.9.3_Part3_PeopleDB_Italy2425.zip` | `47.17 MiB` | `DB3C3A42A3EC1EFC58A41DD1888B1159F0E391A67F2C3278817F37A066DAC354` |

---

## Match & Ecosystem Controls

| Key / Control | Action |
|---|---|
| **`F10`** *(in match)* | Toggle **Pixel 2.5D** Broadcast Match Viewer (`C` = cycle camera, `F12` = cycle zoom, `Tab` = fold stats) |
| **`F9`** *(in match)* | Toggle **HD 2D++** broadcast pitch vs native FM 2006 2D pitch |
| **`F6`** / **`Shift+F6`** | Cycle **MatchAnalytics** overlays (Off -> Shot Map -> xG Timeline -> GPU Heatmap -> Pass Network) |
| **`Alt+LMB`** | Click any player on pitch for personal GPU Heatmap |
| **`F7`** / **`F8`** | Tactical Shape & Compactness (`F7`) / Live "As It Stands" Table (`F8`) |
| **`Ctrl+Shift+S`** | Export `1600x960` Dark Broadcast PNG + JSON Post-Match Report |
| **`Ctrl+Shift+I`** | Native Turbo **Instant Result** with smart auto-subs (`ESC` to abort cleanly) |
| **`Ctrl+Alt+=`** / **`-`** / **`0`** | Adjust HiDPI UI scaling (1080p / 1440p / 4K / 8K) |
| **Main Menu Card** *(v0.5.9.3)* | Select Career Mode (`Manager` / `Director of Football` / `Club Owner`) and opt-in Ecosystem modules before New Game (locked per-save in atomic sidecar JSON) |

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
All original engine hooks, C++ modules in [`src/speedup/`](src/speedup/), Python tooling, skin XML customizations, and event catalogs created for this project are dedicated to the **Public Domain under CC0 1.0 Universal** (where applicable). Third-party vendored components (`zlib-ng`, `mimalloc`) keep their permissive upstream licenses (`THIRD_PARTY_NOTICES.txt`). Football Manager 2006 is copyright Sports Interactive / SEGA; you must own a legitimate copy of FM 2006 (`6.0.2f72973`).
