# FM 2006 (2024/25) — Modern Conversion Mod (`v0.5.6` Ecosystem + Pixel 2.5D · `v0.4.1.7` Base + Pixel 2.5D)

> English · Русский: [README_RU.md](README_RU.md) · Install: [INSTALL_EN.md](INSTALL_EN.md) · Changelog: [CHANGELOG_EN.md](CHANGELOG_EN.md) · Open Source (CC0 1.0): [`src/speedup/`](src/speedup/)

A total-conversion mod that brings **Football Manager 2006** into the **2024/25** era and beyond: a rebuilt & polished modern world database (exact birth dates across 459k players/staff, 22,383 restored unemployed manager/staff roles, **29,022** native Preferred Moves, **54/54** authentic 2024/25 UEFA European Cup entrants), a Large-Address-Aware executable (`fm2006_2024.exe`), a fully open-source **CC0 1.0** C++ runtime hook & speedup library (`fm2006_speedup.dll`), the brand-new **Pixel 2.5D Broadcast Match Viewer (`F10`)** alongside **4× faster sprite-cached HD 2D++ (`F9`)**, **fully clickable Chairman & Directors on Club Info, Staff & Board screens**, **Native Modern Wide v3.2 UI Overhaul**, **optional opt-in Club & Career Ecosystem** (Director of Football 2.0, Club Owner 2.0 + Financial Cockpit, Architectural Campus Blueprint, Personal Life 2.0 + Market Manager Contracts, Merch & Sponsors 2.0, Training Studio live writeback, Medical Center & Scouting Center 2.0), **Direct2D MatchAnalytics**, **Turbo Instant Result** with smart native auto-subs, **strict 5-in-3 substitution windows & live UEFA Homegrown registration**, **WC-2026 15-stadium multi-host pool & Sunday Finals**, and **Living World** inactive leagues/trophies.

---

## Choose Your Separate Release Track: `v0.5.6` (Full Ecosystem + Pixel 2.5D) vs `v0.4.1.7` (Base DB + Engine Fixes + Pixel 2.5D)

Both separate releases share the exact same verified **`167/167`** x86 test suite, **`31/31`** DB audit, **Real Live OS Mouse-Click Proof (`2/2` PASS)**, **Pixel 2.5D Live Rehearsal (`31/31` checks, `0` failed)**, **`8/8`** Dual Live Smoke, and **`100% opt-in` vanilla-safe default** (`Mode=manager`, all 5 optional Ecosystem modules `Enabled=0`, `[LegacyFixes] unlock_chairman_click=1`, `[Match3D] pixel25d=1` in `fm2006_speedup.ini`):

| Release Track | Status | What's Inside | Best For |
|---|---|---|---|
| **[`v0.5.6`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.5.6)** *(Full Ecosystem + Native Modern Wide v3.2 + **Pixel 2.5D `F10`** + Clickable Board)* | **Latest Feature Release** | **Everything in `v0.4.1.7` PLUS the complete opt-in v0.5.x Ecosystem & UI Overhaul:** **NEW Pixel 2.5D Broadcast Match Viewer (`F10`)**, **Hotfixed Clickable Chairman & Directors on Club Info / Staff / Board (`4/4` gates + Personal tab)**, DoF 2.0 (234 bilingual dilemmas, Head Coach formations, Smart Bosman), Owner 2.0 + Financial Cockpit (shares, dividends, LBO/EGM, takeovers, feeders), Campus 2.0 CAD Blueprint, Personal Life 2.0 + Market Manager Contracts & Comfort Tiers, Merch & Sponsors 2.0 (Star Player, Rivals, Nicknames), Training Studio (live writeback to `TRAINING_MGR`), Medical Center (8-zone injury silhouette), Scouting Center 2.0 (world map, 8-col Fog-of-War sorting, native actions), redesigned Main Menu & native sidebar, 60-year anti-inflation balance (`7/7 INV` PASS) | Players who want the full modern UI overhaul, Pixel 2.5D (`F10`), and optional deep Club/Career Ecosystem (`167/167` x86 PASS, `452` UI screens audited `0` clips/overlaps, `8/8` Dual Live Smoke PASS, `100%` vanilla parity when left off) |
| **[`v0.4.1.7`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.4.1.7)** *(Base DB + Engine Fixes + HD 2D++ & **Pixel 2.5D `F10`** + Clickable Board)* | **Stable Base Release** | **Focused Base DB & Engine Release (zero Ecosystem catalogs):** **NEW Pixel 2.5D Broadcast Match Viewer (`F10`)**, **Hotfixed Clickable Chairman & Directors on Club Info / Staff / Board (Default ON)**, strict 5-in-3 substitution windows (max 3 live stoppages + free HT), WC-2026 15-stadium USA/MEX/CAN pool + Sun Jul 19 Final, authentic 2024/25 UEFA entrants across 54/54 nations (0 lower-div clubs in UCL), Russian `Dynamo` standardization + `Dynamo-2` / `Krasnodar-2` / `Zenit-2` / `Rubin-2` / `Baltika-2`, market manager starting contracts, smooth HD 2D++ goal replays, MatchAnalytics & Turbo Instant Result | Players who want the purest classic Manager experience with Pixel 2.5D (`F10`), HD 2D++ (`F9`), MatchAnalytics, the 2024/25 database, modern tournament formats, and every engine bugfix |
| **[`Beta 0.1.33`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1.33)** *(Legacy Classic Formats)* | **Classic Formats** | Traditional 2006 UCL/UEL group stages, 32-team WC, 16-team Euro with the 2024/25 DB & speedups | Players who prefer traditional 2006 tournament structures |

---

## What's New in `v0.5.6` & `v0.4.1.7`

### 1. NEW — Pixel 2.5D Broadcast Match Viewer (`F10`)
Press **`F10`** during any live 2D match to toggle the crisp retro **Pixel 2.5D** broadcast pitch overlay (zero impact on match calculation determinism; outside the match pitch, `F10` still opens Club Campus with zero conflict!).
- **HD 2D++ (`F9`) stays running underneath:** 5-in-3 substitution windows, live MatchAnalytics (`F6`/`F7`/`F8`), VAR v2 offside lines, and polyphonic audio all continue seamlessly (`29 µs/frame` overhead, `0 px` alignment offset even at 125% HiDPI, cleanly steps aside for Instant Result & pause modals).
- **Rich Visual Fidelity:** Multiple camera angles (**`C`**) & zoom levels (**`F12`**), **33 authentic kit patterns**, dynamic night/rain/weather & floodlights, live VAR offside lines, Shot Map / GPU Heatmap / Pass Network / Tactical Shape overlays, and a **60,000+ player appearance database** (`pixel25d/assets/player_appearance.bin`).

<p align="center">
<img src="docs/screenshots/v056/pixel25d_broadcast.png" alt="Pixel 2.5D Broadcast Pitch Action (F10)" width="49%">
<img src="docs/screenshots/v056/pixel25d_night_rain.png" alt="Pixel 2.5D In-Game Night Rain, Live Stats & 15-Man Bench" width="49%">
</p>
<p align="center">
<img src="docs/screenshots/v056/pixel25d_var_offside.png" alt="Pixel 2.5D Live VAR Offside Lines & Goal Check" width="49%">
<img src="docs/screenshots/v056/pixel25d_heatmap.png" alt="Pixel 2.5D Live MatchAnalytics GPU Heatmap" width="49%">
</p>
<p align="center">
<img src="docs/screenshots/v056/pixel25d_kit_patterns.png" alt="Pixel 2.5D — All 33 Authentic Kit Patterns" width="75%">
</p>

### 2. HOTFIX — Fully Clickable Chairman & Directors Across ALL Screens (Default ON)
Fixed the remaining client-side & UI link gates so clicking any **Chairman**, **Managing Director**, **Sporting Director**, **Director**, or **Owner** opens their native **`PERSON_SCREEN (0x00EAC244)`** profile with zero crashes (`VirtualQuery` + vtable guards):
- **All 4 Native Binary Gates Unlocked:**
  1. `PERSON::is_link` (`0x008B6370`, `vt[+0xBC]` across all 14 `PERSON` vtables -> unlocks `'islk'` on `PERSON_BUTTON`, Staff `PERSON_LIST_TABLE`, Board & rich-text links).
  2. `PERSON_DATA::write_stream` (`0x004F282A` — server-to-client unclickable byte).
  3. `PERSON_SCREEN_DATA::build_packet` (`0x0050733B` — native `PERSON_SCREEN` packet builder).
  4. `PERSON::get_hidden_sections` (`0x008BAB20` — keeps the **`Personal`** / **`Личное дело`** tab visible on Chairman & Director profiles!).
- **Native Clickable Chairman Row on Club Information:** Added `<widget class="person_button" id="T_ch"/>` directly to `team information.xml` (both `fm2006_modern_wide` and vanilla `data/panels/`), populated natively from `CLUB+0xFC`.
- **Default ON Everywhere:** `[LegacyFixes] unlock_chairman_click=1` is explicitly enabled by default even in pure vanilla Manager mode (`Ecosystem = OFF`).
- **Live Mouse-Click Proof (`2/2` PASS, `VEH=0`, `dGDI=+0`, `dUSER=+0`):** Verified with real Win32 `SendInput` mouse clicks on live `fm2006_2024.exe` — clicking **Jan-Christian Dreesen** on Club Info (`tcip`) and **Christoph Freund** on Staff (`tcsp`) both cleanly open `PERSON_SCREEN (0x00EAC244)` with exact UIDs and Personal tab unlocked!
- *Upgrade tip:* If upgrading an existing install via the Update Patch ZIP, delete `Documents\Sports Interactive\Football Manager 2006\cache\*\fm2006_modern_wide.dat` once so the new Chairman row on Club Info appears immediately.

<p align="center">
<img src="docs/screenshots/v056/chairman_clubinfo.png" alt="Club Information — Native Clickable Chairman Row (Jan-Christian Dreesen)" width="49%">
<img src="docs/screenshots/v056/chairman_profile.png" alt="Chairman Native Profile Opened via Real Mouse Click (PERSON_SCREEN 0x00EAC244 + Personal Tab)" width="49%">
</p>
<p align="center">
<img src="docs/screenshots/v056/director_staff.png" alt="Staff Screen — Clickable President, Sporting Director & Directors" width="49%">
<img src="docs/screenshots/v056/director_profile.png" alt="Sporting Director Native Profile Opened via Real Mouse Click (PERSON_SCREEN 0x00EAC244)" width="49%">
</p>

---

## Native Modern Wide v3.2 UI & `v0.5.x` Ecosystem Showcase

All panels render directly in FM 2006's native color palette and section-list architecture (audited across **452 screens** in RU & EN across 4 resolutions: **`0` clipped labels, `0` overlaps, `0` hit overlaps, `0` raw hex leaks, `dGDI=+0`, `dUSER=+0`**).

### Redesigned Main Menu, Native Sidebar & Upgraded MatchAnalytics
<p align="center">
<img src="docs/screenshots/v055/main_menu_1920x1080.png" alt="Redesigned Main Menu with 1-Click Career Mode & Opt-In Ecosystem Modules" width="49%">
<img src="docs/screenshots/v055/match_analytics.png" alt="Upgraded Direct2D MatchAnalytics Sidebar & Pitch Overlays" width="49%">
</p>
<p align="center">
<img src="docs/screenshots/v055/home_sidebar_1920x1080.png" alt="Native Section-List Left Sidebar Integration in Modern Wide v3.2" width="49%">
<img src="docs/screenshots/v055/dof_overview_1920x1080.png" alt="Director of Football 2.0 Hub — Board, Head Coach DNA & Recruitment" width="49%">
</p>

### Club Campus CAD Blueprint, Owner Financial Cockpit & Personal Life 2.0
<p align="center">
<img src="docs/screenshots/v055/campus_1920x1080.png" alt="Club Campus 2.0 — Architectural CAD Masterplan Blueprint on Native FM 2006 Facilities" width="49%">
<img src="docs/screenshots/v055/owner_overview_1920x1080.png" alt="Club Owner 2.0 — Shares, Club Valuation, Board Control & Takeover Market" width="49%">
</p>
<p align="center">
<img src="docs/screenshots/v055/owner_finances_1920x1080.png" alt="Owner Financial Cockpit — Live P&L, PSR Compliance, Loans & Dividends" width="49%">
<img src="docs/screenshots/v055/personal_1920x1080.png" alt="Personal Life 2.0 — Market Salary, Comfort Tiers, Family & Academy Son" width="49%">
</p>

### Merch & Sponsors 2.0, Training Studio (Live Writeback), Medical Center & Scouting Center 2.0
<p align="center">
<img src="docs/screenshots/v055/merchandise_1920x1080.png" alt="Merch Studio 2.0 — 6 Product Lines, Real Star Player, Rivals & Club Nicknames" width="49%">
<img src="docs/screenshots/v055/sponsors_1920x1080.png" alt="Sponsors 2.0 — Native SPONSOR*[] Negotiations & Stadium Naming Lock" width="49%">
</p>
<p align="center">
<img src="docs/screenshots/v055/training_1920x1080.png" alt="Training Studio — 9 Live Sliders Writing Directly to Native TRAINING_MGR & Coach Stars" width="49%">
<img src="docs/screenshots/v055/medical_1920x1080.png" alt="Medical Center — 8-Zone Anatomical Injury Map & Squad Overload Radar" width="49%">
</p>
<p align="center">
<img src="docs/screenshots/v055/scouting_1920x1080.png" alt="Scouting Center 2.0 — Interactive World Reach Map, Sub-1ms 35k Search & 8-Column Fog-of-War Sorting" width="75%">
</p>

---

## Included Foundation & Engine Fixes (from `v0.4.1.6` / `v0.5.5` & Earlier — Thanks to `BoldFatCat`!)

- **Strict 5-in-3 Substitution Windows:** Strictly max **3 live stoppages + free Halftime** (`36' -> 1/3`, `45' HT -> 1/3 free`, `62' -> 2/3`, `70' -> 3/3`, `74'` **blocked**; Extra Time unlocks 6th sub & 4th window).
- **World Cup 2026 15-Stadium Multi-Host Pool & Sunday Finals:** Fixed `STADIUM+0x2C (CITY*) -> CITY+0x2C (NATION*)` across **15 USA/MEX/CAN venues** (no Rose Bowl monopoly) + verified **Sunday July 19, 2026 Final**.
- **Authentic 2024/25 UEFA Starting Entrants (54/54 Nations) & Lower-Division Cleanup:** Exact 2024/25 UCL/UEL/UECL entrants worldwide and `0` lower-division clubs in UCL.
- **Russian Naming (`Dynamo`) & B-Teams:** Standardized Russian clubs to `Dynamo` (`0 B` delta; non-Russian Dinamo clubs untouched) and restored `Dynamo-2 Moscow`, `FC Krasnodar-2`, `Zenit-2`, `Rubin-2`, `Baltika-2`, `Spartak Moscow 2`.
- **Market-Realistic Human Manager Starting Contracts & Personal Life 2.0 Comfort Tiers:** 6 market tiers (`Amateur` to `UCL Giant`, `HUMAN`-only, `0` AI impact) + automatic Comfort Tier calibration.
- **Smooth HD 2D++ Goal Replay Cadence & Massive Engine Speedups (DLL v58+):** `53.8×` faster launch with huge graphics packs (`~171 s → 3.2 s`), `3.66×` faster New Game creation, `2.5×–3.5×` faster weekly simulation, SIMD `zlib-ng` level-1 saving (~1 s), Save Fortress atomic saves, HiDPI scaling up to 4K/8K, 205 playable nations, 459k exact DOBs, 22,383 restored unemployed staff roles, **29,022** Preferred Moves, and **Living World** inactive leagues/trophies.

**Target game version:** Football Manager 2006 **`6.0.2f72973`** (32-bit Windows build, `fm.exe` = 15,904,768 bytes, SHA-256 `3c20470ae0c730d03eb548bc9a80b56e06ab653bbca89c95f1bd38481fae5b90`).

---

## Verification & Key Checksums (`v0.4.1.7` / `v0.5.6`)

- **`167/167`** x86 automated engine, UI & regression tests PASS (incl. `452`-screen Native UI layout audit `clipped=0, overlaps=0, hit_overlaps=0`, `dGDI=+0, dUSER=+0`).
- **`2/2`** Real Live OS Mouse-Click Proof PASS (Chairman on Club Info `tcip` & Director on Staff `tcsp` -> `PERSON_SCREEN 0x00EAC244`, `VEH=0`, `dGDI=+0`, `dUSER=+0`).
- **`31/31`** Pixel 2.5D Live Rehearsal Checks PASS (`0` failed, `0 px` offset incl. 125% HiDPI, `29 µs/frame`, `subs_5in3=True`, `VEH=0`).
- **`8/8`** Dual Live Smoke PASS (Vanilla Parity `4/4` + Full Ecosystem `4/4`, verified on both clean and full 17.9 GB graphics-pack installs).
- **`31/31`** DB integrity audit PASS (`0 UID drift`, `Holland=SELECTABLE`, `54/54` UEFA UCL nations, `0` lower-div clubs in UCL) + **`7/7`** 60-Year (2025–2084) Anti-Inflation invariants PASS.
- **CC0 1.0 Clean-Room Export:** `78` files in [`src/speedup/`](src/speedup/), `0` personal path leaks, `0` legacy Godot/DX11 binaries.

| File | SHA-256 |
|---|---|
| `fm2006_speedup.dll` | `E3916546D793238F3D2982E7A3585E8527D18AB90B700D313946973C42085894` |
| `fm2006_speedup.ini` | `EB07F76B0D92DDB1050A750C232C9E7268818BFB592605EEC39C0E0FC3A0B5DD` |
| `pixel25d/fm2006_pixel25d_viewer.exe` | `653D2B6C19639D3118DBF2C4D20B4AC9CD90DC9CEE3AD7BD973F478C08D9C766` |
| `pixel25d/assets/player_appearance.bin` | `4E76A475D910CB4194535978C126F9A043938B5259A68BED836BA929C506746A` |
| `fm2006_2024.exe` | `B0D1597EC0D77726EBDFC3F6621C8FA16578955490F73EF65682BC2C5D67E5A9` |
| `data/db/server_db.dat` | `BFEFD89DED5EA26C947C3AD600B59834755EB25888E2338603E2A7A3F5386C18` |
| `data/db/client_db.dat` | `CC31F0D5F4C669759FDE2988FA904C6AE49941927864853CC6D20DD17FBF0D2B` |
| `data/db/lang_db.dat` | `4A2CC720DC36A754C708AE05348E2D3B8EDEC681AA58DF81A447CAA07BD33038` |
| `data/db/people_db.dat` | `64881DE8BAB8DEFF2EB5DC269524501884C495B39CD8534CA5545D824B893AD3` |

---

## Match & Ecosystem Controls

| Key / Control | Action |
|---|---|
| **`F10`** *(in match)* | Toggle **Pixel 2.5D** Broadcast Match Viewer (`C` = cycle camera, `F12` = cycle zoom; HD 2D++, 5-in-3 subs, MatchAnalytics & VAR continue underneath) |
| **`F9`** *(in match)* | Toggle **HD 2D++** broadcast pitch ↔ native FM 2006 2D pitch |
| **`F6`** / **`Shift+F6`** | Cycle **MatchAnalytics** overlays (Off → Shot Map → xG Timeline → GPU Heatmap → Pass Network) |
| **`Alt+LMB`** | Click any player on pitch for personal GPU Heatmap |
| **`F7`** / **`F8`** | Tactical Shape & Compactness (`F7`) / Live "As It Stands" Table (`F8`) |
| **`Ctrl+Shift+S`** | Export `1600×960` Dark Broadcast PNG + JSON Post-Match Report |
| **`Ctrl+Shift+I`** | Native Turbo **Instant Result** with smart auto-subs (`ESC` to abort cleanly) |
| **`Ctrl+Alt+=`** / **`-`** / **`0`** | Adjust HiDPI UI scaling (1080p / 1440p / 4K / 8K) |
| **Main Menu Card** *(v0.5.6)* | Select Career Mode (`Manager` / `Director of Football` / `Club Owner`) & opt-in Ecosystem modules before New Game (locked per-save in atomic sidecar JSON) |

---

## Classic Match, VAR v2 & HD 2D++ Stadium Screenshots

<p align="center">
<img src="docs/screenshots/v0413/v0413_04_ucl_homegrown.png" alt="Live UEFA Champions League Registration — Homegrown Counters" width="49%">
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

**Optional Graphics Pack (~17.9 GB):** [FEX.NET folder](https://fex.net/uk/s/dde1cs5) · [GRAPHICS_INSTALL_EN.md](GRAPHICS_INSTALL_EN.md) · [INSTALL_EN.md](INSTALL_EN.md) · [CHANGELOG_EN.md](CHANGELOG_EN.md).

## License & Public Domain Dedication
All original engine hooks, C++ modules in [`src/speedup/`](src/speedup/), Python tooling, skin XML customizations, and event catalogs created for this project are dedicated to the **Public Domain under CC0 1.0 Universal** (where applicable). Third-party vendored components (`zlib-ng`, `mimalloc`) keep their permissive upstream licenses (`THIRD_PARTY_NOTICES.txt`). Football Manager 2006 is © Sports Interactive / SEGA — you must own a legitimate copy of FM 2006 (`6.0.2f72973`).
