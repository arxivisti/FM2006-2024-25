# FM 2006 (2024/25) - Modern Conversion Mod (`v0.5.9.4` Full Ecosystem + Pixel 2.5D | `v0.4.1.13` Base + Pixel 2.5D)

> English | Русский: [README_RU.md](README_RU.md) | Install: [INSTALL_EN.md](INSTALL_EN.md) | Changelog: [CHANGELOG_EN.md](CHANGELOG_EN.md) | Open Source (CC0 1.0): [`src/speedup/`](src/speedup/)

A total-conversion mod that brings **Football Manager 2006** into the **2024/25** era and beyond: a rebuilt and audited modern world database (exact birth dates across 459k players/staff, 22,383 restored unemployed manager/staff roles, **29,022** native Preferred Moves, **54/54** authentic 2024/25 UEFA European Cup entrants, **15,023-club FM24 Youth/Training sync**, **375 cross-border Reserve Stadiums cleaned**), a Large-Address-Aware executable (`fm2006_2024.exe`), an open-source **CC0 1.0** C++ runtime hook and speedup library (`fm2006_speedup.dll`), a **playable 5-tier Italy 2024/25 pyramid (Serie A to Eccellenza + U23 B-teams)** with crash-proof **Coppa Italia (72)** and **Coppa Italia Serie C (90)** draws, the **Pixel 2.5D Broadcast Match Viewer (`F10`)** alongside smooth **60 FPS HD 2D++ (`F9`)**, **WC-2026 confederation-separated 12x4 group draw and AFC qualifier fix**, **5-in-3 substitution window counter with reliable free Halftime**, **MatchAnalytics `xG` fix**, **RUS-UKR friendly separation**, **clickable Chairman and Directors on Club Info, Staff, and Board screens**, **Native Modern Wide v3.2 UI Overhaul**, **optional opt-in Club and Career Ecosystem** (Director of Football 2.0, Club Owner 2.0 + Financial Cockpit, Architectural Campus Blueprint, Personal Life 2.0 + Market Manager Contracts, Merch and Sponsors 2.0, Training Studio live writeback, Medical Center, and Scouting Center 2.0), **Direct2D MatchAnalytics**, **Turbo Instant Result** with smart native auto-subs, **live UEFA Homegrown registration**, **WC-2026 15-stadium multi-host pool and Sunday Finals**, and **Living World** inactive leagues/trophies.

---

## Choose Your Separate Release Track: `v0.5.9.4` (Full Ecosystem) vs `v0.4.1.13` (Base DB + Engine Fixes)

Both releases share the audited **2024/25 database** (`0 B delta`, `0 UID drift`, playable 5-tier Italy pyramid with crash-proof Coppa Italia & Coppa Italia Serie C draws, 15,023-club FM24 Youth/Training sync, 375 cleaned cross-border Reserve Stadiums), smooth **60 FPS HD 2D++ (`F9`) and Pixel 2.5D (`F10`)** match playback, complete **5-in-3 / Extra Time / Friendly** substitution rules, and **`100% opt-in` vanilla-safe defaults** (`Mode=manager`, all 5 optional Ecosystem modules `Enabled=0`, `unlock_chairman_click=1`, `ukr_rus_filter=1`, `pixel25d=1` in `fm2006_speedup.ini`):

| Release Track | Status | What's Inside | Best For |
|---|---|---|---|
| **[`v0.5.9.4`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.5.9.4)** *(Full Ecosystem + Native Modern Wide v3.2 + HD 2D++ & Pixel 2.5D `F10`)* | **Latest - Full Ecosystem** | **Everything in `v0.4.1.13` plus the complete opt-in v0.5.x Ecosystem and UI Overhaul:** Pixel 2.5D (`F10`) & HD 2D++ (`F9`) 60 FPS post-goal/replay smoothness (zero 4 Hz drop, zero duplicate-frame jitter, clean replay boundaries, zero double GPU rendering, 60 Hz extra channel), complete 5-in-3 / Extra Time 6th sub / free breaks / Friendly 12-sub / Player Ratings fixes, Save / Load Last Game / Cyrillic save-path ecosystem sidecar persistence, Training Studio 24 custom schedules & live writeback, Merch & Sponsors 3-ledger accounting + gradual weekly sales + Serie D calibration + Board auto-signing, Scouting Center 2.0 Realistic Targets + Country + Cyrillic search, Campus 2.0 3-ledger Ground Maintenance, DoF 2.0, Owner 2.0 + Financial Cockpit, Personal Life 2.0, and Medical Center | Players who want the full modern UI overhaul, Italy 5-tier pyramid, smooth Pixel 2.5D (`F10`) & HD 2D++ (`F9`), every match and DB fix, and the optional Club/Career Ecosystem (`100%` vanilla parity when left off) |
| **[`v0.4.1.13`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.4.1.13)** *(Base Branch - Engine & Match Fixes + Italy 5-Tier + HD 2D++ & Pixel 2.5D `F10`)* | **Stable - Base Branch** | **Focused Base DB and Engine Release (no Ecosystem catalogs):** Pixel 2.5D (`F10`) & HD 2D++ (`F9`) 60 FPS post-goal/replay fix (zero post-goal 4 Hz starvation, zero duplicate-frame jitter, clean replay transitions, hidden GDI turf rebuild bypass, zero double GPU contention, 60 Hz extra telemetry, HiDPI viewport fix), complete 5-in-3 / Extra Time +1 sub & +1 window / free Half-Time & ET breaks / Friendly 12-sub / Player Ratings clock fixes, Save / Load Last Game Unicode hardening, playable 5-tier Italy 2024/25 pyramid & Coppa Italia Serie C fix, 15,023-club FM24 Youth/Training sync, 375 cross-border Reserve Stadium cleanup, MatchAnalytics `xG` fix, WC-2026 confederation-separated draw & AFC fix, RUS-UKR friendly separation, clickable Chairman & Directors, Turbo Instant Result | Players who want the classic Manager experience with the playable 5-tier Italy 2024/25 pyramid, audited FM24 youth and stadium DB, smooth 60 FPS HD 2D++ (`F9`) & Pixel 2.5D (`F10`), complete 5-in-3 / ET / Friendly subs, and all engine bugfixes |
| **[`Beta 0.1.33`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1.33)** *(Legacy Classic Formats)* | **Classic Formats** | Traditional 2006 UCL/UEL group stages, 32-team WC, 16-team Euro with the 2024/25 DB and speedups | Players who prefer traditional 2006 tournament structures |

---

## What's New in `v0.5.9.4` & `v0.4.1.13`

- **Pixel 2.5D (`F10`) & HD 2D++ (`F9`) 60 FPS After Goals & Replays (Base + Full):**
  - Fixed post-goal telemetry starvation in Pixel 2.5D where updates could drop to 4 Hz after the 1st or 2nd goal replay, keeping both HD 2D++ and Pixel 2.5D locked to smooth 60 FPS across all goals and highlights.
  - Eliminated duplicate-frame coordinate jitter ("players and camera jerking"), replay-boundary velocity spikes, goal celebration states bleeding into live kickoff, hidden GDI turf rebuild stalls, double GPU rendering underneath Pixel 2.5D, and HiDPI viewport flicker.
  - Synced the Pixel 2.5D auxiliary telemetry channel (officials, medics, bench, events, VAR, and live stats) to 60 Hz.
- **5-in-3 Substitutions, Extra Time (6th Sub), Free Breaks, Friendlies & Player Ratings (Base + Full):**
  - Extra Time now properly unlocks the native +1 bonus substitution (up to 6 total) and +1 Extra Time window across modern cups and knockout rounds.
  - Pre-Extra-Time break (`90'->91'`) and Extra-Time Half-Time (`105'`) are strictly free breaks and no longer consume the Extra Time window.
  - Fixed double-counting on repeated Half-Time confirm, multi-edit Half-Time substitutions after 3 first-half windows, `"Return to match? Yes"` on Player Ratings, `45+X'` stoppage protection, and clean save-to-save counter resets.
  - Fixed Friendly match competition detection so club friendlies keep their full 12-sub limit instead of capping at 6, while lower-reputation official leagues keep strict 5-in-3 rules.
  - Kept Player Ratings match-clock pacing fast with zero pitch-hidden GPU overhead and immediate first-tick VAR eligibility caching.
- **Save / Load Last Game & Cyrillic/Unicode Save Paths (Base + Full):**
  - Hardened atomic Save Armor handling, Unicode/Cyrillic save paths, and reliable Ecosystem sidecar persistence across Save, Rolling Save V2, and Load Last Game (`v0.5.9.4`).
- **Full Ecosystem Additions & Polish (`v0.5.9.4` only):**
  - **Training Studio:** Up to 24 custom/imported schedules with paging, auto-pick, and stable schedule-ID writeback.
  - **Merch & Sponsors 2.0:** 3-ledger club finance accounting, gradual weekly merch sales, Serie D sponsor calibration, 14-day automatic Board sponsor signing in Manager mode, and full native sponsor scanning.
  - **Scouting Center 2.0:** Realistic Targets filter, Country selector sync, 8-column Fog-of-War sorting, and Cyrillic/diacritics search.
  - **Club Campus 2.0:** 3-ledger Ground Maintenance accounting, expired native sponsor cleanup, and clean opt-in vanilla parity when left disabled.

---

## Previous Highlights (`v0.5.9` & `v0.4.1.10`)

- **Coppa Italia Serie C July 20 Crash Fix:** Fixed the live July 20 crash in Coppa Italia Serie C bye splitting, guaranteeing `byes = 30, groups = 60 (12x5)` and exact `Coppa Italia` entrant count `20 Serie A + 20 Serie B + 30 Serie C + 2 Serie D = 72`.
- **Global FM 2024 Club Youth Academy / Youth Setup / Training Sync (`15,023` Clubs, `0 B delta`):** Corrected the FM24 Youth/Training alignment across Training Facilities, Youth Academy, and Youth Setup without inflating global regen averages.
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
Unlocked all native boardroom link gates and added the native clickable Chairman row on Club Information, opening the native Person profile with the Personal tab visible (`unlock_chairman_click=1` enabled by default).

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

## Release Checksums (`v0.5.9.4` / `v0.4.1.13`)

**Modular 3-Part Install:** Extract Part 1, Part 2 (`lang_db.dat`), and Part 3 (`people_db.dat`) into your FM 2006 folder (overwriting when prompted).

| Package | Size | SHA-256 |
|---|---|---|
| `FM2006_v0.5.9.4_Part1_Engine_ServerClientDB_Ecosystem.zip` | `23.78 MiB` | `CAAA0BA70F02C9A3ADA5807F3583D2915938179F76A7156760B5FCF7FAE251B8` |
| `FM2006_v0.4.1.13_Part1_Engine_ServerClientDB.zip` | `23.68 MiB` | `14FA8416E51668B51848A06B9AEF4337E54BE32BBCD78061099B1CF3F8414B07` |
| `FM2006_v0.4.1.13_v0.5.9.4_Part2_LangDB_Italy2425.zip` | `31.42 MiB` | `F60C4337FEB793742E38503C2892145BE952DCD3C1FEB32E34CC08CA6C29E61E` |
| `FM2006_v0.4.1.13_v0.5.9.4_Part3_PeopleDB_Italy2425.zip` | `47.17 MiB` | `8A2CD09F9501DDBD31FE5564B9EC0F3530D83C11C9DD6EF257EEAC163D727E3F` |
| `fm2006_speedup.dll` *(inside Part 1)* | `3,441,152 B` | `DE251B96A39ABFFEEEDC6B1C124F1EDA3118F5BEB28D378AF9F23CC2E88BAFE4` |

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
| **Main Menu Card** *(v0.5.9.4)* | Select Career Mode (`Manager` / `Director of Football` / `Club Owner`) and opt-in Ecosystem modules before New Game (locked per-save in atomic sidecar JSON) |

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
