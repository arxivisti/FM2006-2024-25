# FM 2006 (2024/25) — Modern Conversion Mod (`v0.5.7` Ecosystem + Pixel 2.5D · `v0.4.1.8` Base + Pixel 2.5D)

> English · Русский: [README_RU.md](README_RU.md) · Install: [INSTALL_EN.md](INSTALL_EN.md) · Changelog: [CHANGELOG_EN.md](CHANGELOG_EN.md) · Open Source (CC0 1.0): [`src/speedup/`](src/speedup/)

> **Recommended stable builds:** [`v0.5.7`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.5.7) (Full Ecosystem) and [`v0.4.1.8`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.4.1.8) (Base). `v0.5.8` and `v0.4.1.9` are pre-releases with a known crash; a fix is in progress.

A total-conversion mod that brings **Football Manager 2006** into the **2024/25** era and beyond: a rebuilt & polished modern world database (exact birth dates across 459k players/staff, 22,383 restored unemployed manager/staff roles, **29,022** native Preferred Moves, **54/54** authentic 2024/25 UEFA European Cup entrants, **Italy 2024/25 Playable 5-Tier Pyramid Serie A → Eccellenza** with `Atalanta U23`, `Milan Futuro` & `Juventus Next Gen`), a Large-Address-Aware executable (`fm2006_2024.exe`), a fully open-source **CC0 1.0** C++ runtime hook & speedup library (`fm2006_speedup.dll`), the updated **Pixel 2.5D Broadcast Match Viewer (`F10`)** alongside **4× faster sprite-cached HD 2D++ (`F9`)**, **WC-2026 confederation-separated 12×4 group draw & AFC qualifier fix**, **binary-fixed 5-in-3 substitution window counter with free `45'` HT**, **MatchAnalytics `xG = 0.01` fix**, **RUS–UKR friendly separation**, **fully clickable Chairman & Directors on Club Info, Staff & Board screens**, **Native Modern Wide v3.2 UI Overhaul**, **optional opt-in Club & Career Ecosystem** (Director of Football 2.0, Club Owner 2.0 + Financial Cockpit, Architectural Campus Blueprint, Personal Life 2.0 + Market Manager Contracts, Merch & Sponsors 2.0, Training Studio live writeback, Medical Center & Scouting Center 2.0), **Direct2D MatchAnalytics**, **Turbo Instant Result** with smart native auto-subs, **live UEFA Homegrown registration**, **WC-2026 15-stadium multi-host pool & Sunday Finals**, and **Living World** inactive leagues/trophies.

---

## Choose Your Separate Release Track: `v0.5.7` (Full Ecosystem) vs `v0.4.1.8` (Base DB + Engine Fixes)

The `v0.5.8` / `v0.4.1.9` pre-releases share the exact same verified **`175/175`** x86 test suite, **`31/31`** DB audit, **3-Season Reference Harness (`PASS`)**, **20-Season Italy 5-Tier Rollover Harness (`PASS`, `148,160` matches, `0` violations)**, **`8/8`** Dual Live Smoke (`VEH=0`, `dGDI=+0`, `dUSER=+0`), **Pixel 2.5D Self-Test (`5/5 PASS`, `0.33 ms/frame`) & Live Rehearsal (`138.5 FPS`)**, and **`100% opt-in` vanilla-safe default** (`Mode=manager`, all 5 optional Ecosystem modules `Enabled=0`, `[LegacyFixes] unlock_chairman_click=1`, `[BalanceHooks] ukr_rus_filter=1`, `[Match3D] pixel25d=1` in `fm2006_speedup.ini`):

| Release Track | Status | What's Inside | Best For |
|---|---|---|---|
| **[`v0.5.7`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.5.7)** *(Full Ecosystem + Native Modern Wide v3.2 + Updated Pixel 2.5D `F10` + All `v0.4.1.8` Fixes)* | **Latest Stable — Full Ecosystem** | **Everything in `v0.4.1.8` PLUS the complete opt-in v0.5.x Ecosystem & UI Overhaul:** updated Pixel 2.5D Broadcast Match Viewer (`F10`), WC-2026 Confederation-Separated 12×4 Draw & AFC Qualifier Fix, 5-in-3 Substitution Window Counter Fix, HD 2D++ 2nd+ Goal Smoothness Fix, RUS–UKR Friendly Separation, Clickable Chairman & Directors, DoF 2.0, Owner 2.0 + Financial Cockpit, Campus 2.0, Personal Life 2.0, Merch & Sponsors 2.0, Training Studio, Medical Center, Scouting Center 2.0 | Players who want the full modern UI overhaul and optional deep Club/Career Ecosystem on a stable build |
| **[`v0.4.1.8`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.4.1.8)** *(Base Branch — Engine & Format Hotfixes + HD 2D++ & Pixel 2.5D `F10`)* | **Latest Stable — Base Branch** | **Focused Base DB & Engine Release (zero Ecosystem catalogs):** WC-2026 Confederation-Separated 12×4 Draw & AFC Qualifier Fix, 5-in-3 Substitution Window Counter Fix, HD 2D++ 2nd+ Goal Smoothness Fix, RUS (791) ↔ UKR (800) Friendly Separation, Pixel 2.5D Broadcast Match Viewer (`F10`), Clickable Chairman & Directors (Default ON), Russian lower-division database cleanup | Players who want the purest classic Manager experience on a stable build |
| **[`v0.5.8`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.5.8)** *(Full Ecosystem + Italy 5-Tier + Native Modern Wide v3.2 + Pixel 2.5D `F10` + All `v0.4.1.9` Fixes)* | **Pre-release (known crash)** | **Everything in `v0.4.1.9` PLUS the complete opt-in v0.5.x Ecosystem & UI Overhaul:** **Italy 2024/25 Playable 5-Tier Pyramid (Serie A → Eccellenza + U23 B-teams)**, **5-in-3 Halftime (`45'`) Free Sub Fix**, **HD 2D++ 2nd+ Goal Stutter Fix & ~18% Smaller Ball**, **MatchAnalytics `xG = 0.01` Fix**, **Pixel 2.5D Broadcast Match Viewer (`F10`)**, **WC-2026 Confederation-Separated 12×4 Draw & AFC Qualifier Fix**, **RUS–UKR Friendly Separation**, **Clickable Chairman & Directors (`4/4` gates + Personal tab)**, DoF 2.0 (234 bilingual dilemmas, Head Coach formations, Smart Bosman), Owner 2.0 + Financial Cockpit (shares, dividends, LBO/EGM, takeovers, feeders), Campus 2.0 CAD Blueprint, Personal Life 2.0 + Market Manager Contracts & Comfort Tiers, Merch & Sponsors 2.0 (Star Player, Rivals, Nicknames), Training Studio (live writeback to `TRAINING_MGR`), Medical Center (8-zone injury silhouette), Scouting Center 2.0 (world map, 8-col Fog-of-War sorting, native actions), redesigned Main Menu & native sidebar, 60-year anti-inflation balance (`7/7 INV` PASS) | Players who want the full modern UI overhaul, Italy 5-tier pyramid, Pixel 2.5D (`F10`), all `v0.4.1.9` match/DB fixes, and optional deep Club/Career Ecosystem (`175/175` x86 PASS, `452` UI screens audited `0` clips/overlaps, `8/8` Dual Live Smoke PASS, `100%` vanilla parity when left off) |
| **[`v0.4.1.9`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.4.1.9)** *(Base Branch — Italy 2024/25 5-Tier Pyramid + Engine & Match Fixes + HD 2D++ & Pixel 2.5D `F10`)* | **Pre-release (known crash)** | **Focused Base DB & Engine Release (zero Ecosystem catalogs):** **Italy 2024/25 Playable 5-Tier Pyramid (Serie A → Eccellenza, `Atalanta U23` / `Milan Futuro` / `Juventus Next Gen`, Coppa Italia & Coppa Italia Serie C)**, **5-in-3 Halftime (`45'`) Free Sub Fix**, **HD 2D++ Real 2nd+ Goal Stutter Fix & ~18% Smaller Ball**, **MatchAnalytics `xG = 0.01` Fix**, **WC-2026 Confederation-Separated 12×4 Draw & AFC Qualifier Fix**, **RUS (791) ↔ UKR (800) Friendly Separation**, **Pixel 2.5D Broadcast Match Viewer (`F10`)**, **Clickable Chairman & Directors (Default ON)**, WC-2026 15-stadium USA/MEX/CAN pool + Sun Jul 19 Final, authentic 2024/25 UEFA entrants across 54/54 nations, MatchAnalytics & Turbo Instant Result | Players who want the purest classic Manager experience with the playable 5-tier Italy 2024/25 pyramid, Pixel 2.5D (`F10`), HD 2D++ (`F9`), fixed xG & 5-in-3 subs, and every engine bugfix |
| **[`Beta 0.1.33`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1.33)** *(Legacy Classic Formats)* | **Classic Formats** | Traditional 2006 UCL/UEL group stages, 32-team WC, 16-team Euro with the 2024/25 DB & speedups | Players who prefer traditional 2006 tournament structures |

---

## What's New in `v0.5.8` & `v0.4.1.9` (Pre-release)

- **Italy 2024/25 Playable 5-Tier Pyramid (Serie A → Eccellenza):** Serie A (`20`), Serie B (`20`), Serie C (`3×20 = 60`, incl. newly created **`Atalanta U23`**, **`Milan Futuro`**, **`Juventus Next Gen`** with real U23 squads & FIGC B-team rules max Serie B), playable **Serie D** (`9×18 = 162`), playable **Eccellenza** (`9×18 = 162`) + inactive **Promozione Pool** (`260` clubs), 3-tier `CLUB+0x184` regional sorting across `2,312` active Italian clubs, safe **Coppa Italia** (`72`) & **Coppa Italia Serie C** (`90`) hooks, and `0` retired C2 crashes.
- **5-in-3 Halftime (`45'`) Free Substitution Window Fix:** Halftime commits at `45'` before the 2nd-half `46'+` tick are strictly **FREE** (`31' (1/3) → 45' HT (1/3) → 58' (2/3) → 66' (3/3) → 74' BLOCKED`); 1st-half stoppage (`45+1'`) still charges a window.
- **HD 2D++ 2nd+ Goal Stutter Fix & ~18% Smaller Ball:** Persistent reusable `AnaPanel` Direct2D bitmap RenderTarget (`1` alloc across 5 goals), canonical scale-independent player/stamina GPU sprite pools (`0` evictions), deferred non-critical `static_bg_bmp` rebuilds during active goal/replay (`Goal #2 p50=0.98 ms, p95=1.51 ms`, `Goal #5 p95=1.76 ms`, `dGDI=+0`, `dUSER=+0`), and sleeker ~18% smaller ball radius (`0.56× → 0.46×`).
- **MatchAnalytics `xG = 0.01` Bug Fix:** Instant 2nd-half goal-side flip without GK dependency, header/cross striker snap, and goal-line angle preservation (`6 m` central shot = `0.53 xG` in both 1st and 2nd halves).

### Verification Summary (`v0.5.8` / `v0.4.1.9`)
- **`175/175`** x86 tests **PASS**
- **`31/31`** DB audit **PASS** (`0` UID drift, `0` zero-attribute active players, `Holland=SELECTABLE`)
- **3-Season Reference Harness PASS** (`0` errors, WC-2026 `confed_viol=0`, AFC `r3_4th_auto=0`, `7/7` negative detectors CAUGHT)
- **20-Season Italy 5-Tier Rollover Harness PASS** (`148,160` matches, `0` violations, `0` dupes, `0` FIGC U23 violations) + Live `fm2006_2024.exe` Italy New Game down to Eccellenza **PASS** (`VEH=0`)
- **`8/8`** Dual Live Smoke **PASS** (`VEH=0`, `dGDI=+0`, `dUSER=+0`)

---

## Previous Highlights in `v0.5.7` & `v0.4.1.8`

### 1. Updated Pixel 2.5D Broadcast Match Viewer (`F10`)
Updated **932 KB** viewer (`fm2006_pixel25d_viewer.exe`) + synced telemetry bridge (`pixel25d_mode.h`, `pixel25d_extra.h`, `pixel25d_late.h`, `match3d_telemetry_mod.h`):
- **Crisp Goals & Stadium Atmosphere:** Goals right on the byline, evening **52,000+ crowd stands** with club flags & banners, live goal celebrations & referee cards, and dynamic rain splashes.
- **Live Restarts & Tab-Folding Stats:** Real-time corners, throw-ins, offsides, and penalties, plus **`Tab`** to fold/unfold live stats (**`C`** = camera, **`F12`** = zoom).
- **Verified Performance:** `0.33 ms/frame` self-test (**`5/5` PASS**) & **`138.5 FPS`** live events rehearsal (`2,696 frames`, `0` reading faults, `dGDI=+0`, `dUSER=+0`).

<p align="center">
<img src="https://raw.githubusercontent.com/arxivisti/FM2006-2024-25/main/docs/screenshots/v057/1_goals_on_the_byline.png" alt="Pixel 2.5D v0.5.7 — Goals Right on the Byline" width="49%">
<img src="https://raw.githubusercontent.com/arxivisti/FM2006-2024-25/main/docs/screenshots/v057/2_evening_52000_flags_banners.png" alt="Pixel 2.5D v0.5.7 — Evening 52,000+ Crowd Stands with Club Flags & Banners" width="49%">
</p>
<p align="center">
<img src="https://raw.githubusercontent.com/arxivisti/FM2006-2024-25/main/docs/screenshots/v057/3_celebration_and_card.png" alt="Pixel 2.5D v0.5.7 — Live Goal Celebrations & Referee Cards" width="49%">
<img src="https://raw.githubusercontent.com/arxivisti/FM2006-2024-25/main/docs/screenshots/v057/4_rain_splashes.png" alt="Pixel 2.5D v0.5.7 — Dynamic Rain Splashes & Weather Pitch" width="49%">
</p>

### 2. FIFA World Cup 2026 Confederation-Separated 12×4 Draw & AFC Qualifier Fix (`modern_wc48_mod.h`)
- **Confederation-Separated 12×4 Draw:** Deterministic 4-pot draw placing hosts **USA / Mexico / Canada** in Pot 1 across 3 distinct groups, enforcing max **1 non-UEFA** team per group and **1–2 UEFA** teams per group, plus the native `gss[0x0A] = 0x0000u` fix so FM 2006 never re-shuffles the draw (`100/100` random seeds `confed_viol=0`, `uefa_bad=0`, `host_col=0`, `dupes=0`).
- **AFC (Asia) Qualifier Fix (CAF untouched):** Dedicated AFC Round 3 / Round 2 selector ensuring eliminated R3 4th-place teams never auto-qualify (`afc_r3_4th_place_auto=0`); selects strictly R3 1st/2nd/3rd (`6`) + best R2 teams (`pts / GD / GF / FIFA`) or FIFA fallback to fill `8` direct + `1` Intercontinental Play-off.

### 3. 5-in-3 Substitution Window Counter Binary Fix (`match_rules_v04_mod.h`)
- Fixed root cause at `0x00623F5C -> 0x00916830`: FM 2006 deep-copies `MATCH_FIXTURE` on every Tactics screen open, previously resetting windows to `0` and pinning `Win: 1/3` on subs #3, #4, and #5.
- Now tracked via a stable 64-bit `FIXTURE_CORE` match identity + exact native `0x008EE0B0` period decoding (`0x50`=1H, `0x91`=HT, `0x90`=2H) + sticky 2nd-half latch.

### 4. RUS (791) ↔ UKR (800) Friendly Separation (`balance_hooks_mod.h`)
- Hooked all 4 native club & national team friendly scheduling chokepoints (`0x00B31B80`, `0x00B34D40`, `0x00B371E0`, `0x00B38050`) under `[BalanceHooks] ukr_rus_filter=1` (`rus_ukr_friendlies = 0`).

### 5. Database Cleanup (`server_db.dat`, `0 B` delta, `31/31` audit PASS)
- Detached disbanded **FC Krasnodar-2** (`1858052123`) and **Saturn-2** (`130528`) from active Russian lower pools while keeping academy HGC links intact.

---

## Previous Highlights (`v0.5.6` & `v0.4.1.7`)

### 1. Pixel 2.5D Broadcast Match Viewer (`F10`) — Core Features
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

### 2. Fully Clickable Chairman & Directors Across ALL Screens (Default ON)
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

- **Strict 5-in-3 Substitution Windows:** Strictly max **3 live stoppages + free Halftime** (`31' -> 1/3`, `45' HT -> 1/3 free`, `58' -> 2/3`, `66' -> 3/3`, `74'` **blocked**; Extra Time unlocks 6th sub & 4th window).
- **World Cup 2026 15-Stadium Multi-Host Pool & Sunday Finals:** Fixed `STADIUM+0x2C (CITY*) -> CITY+0x2C (NATION*)` across **15 USA/MEX/CAN venues** (no Rose Bowl monopoly) + verified **Sunday July 19, 2026 Final**.
- **Authentic 2024/25 UEFA Starting Entrants (54/54 Nations) & Lower-Division Cleanup:** Exact 2024/25 UCL/UEL/UECL entrants worldwide and `0` lower-division clubs in UCL.
- **Russian Naming (`Dynamo`) & B-Teams:** Standardized Russian clubs to `Dynamo` (`0 B` delta; non-Russian Dinamo clubs untouched) and restored `Dynamo-2 Moscow`, `Zenit-2`, `Rubin-2`, `Baltika-2`, `Spartak Moscow 2`.
- **Market-Realistic Human Manager Starting Contracts & Personal Life 2.0 Comfort Tiers:** 6 market tiers (`Amateur` to `UCL Giant`, `HUMAN`-only, `0` AI impact) + automatic Comfort Tier calibration.
- **Smooth HD 2D++ Goal Replay Cadence & Massive Engine Speedups (DLL v58+):** `53.8×` faster launch with huge graphics packs (`~171 s → 3.2 s`), `3.66×` faster New Game creation, `2.5×–3.5×` faster weekly simulation, SIMD `zlib-ng` level-1 saving (~1 s), Save Fortress atomic saves, HiDPI scaling up to 4K/8K, 205 playable nations, 459k exact DOBs, 22,383 restored unemployed staff roles, **29,022** Preferred Moves, and **Living World** inactive leagues/trophies.

**Target game version:** Football Manager 2006 **`6.0.2f72973`** (32-bit Windows build, `fm.exe` = 15,904,768 bytes, SHA-256 `3c20470ae0c730d03eb548bc9a80b56e06ab653bbca89c95f1bd38481fae5b90`).

---

## Verification & Release Checksums (`v0.4.1.9` / `v0.5.8`)

- **`175/175`** x86 automated engine, GPU smoothness, UI & regression tests **PASS** (incl. `452`-screen Native UI layout audit `clipped=0, overlaps=0, hit_overlaps=0`, `dGDI=+0, dUSER=+0`).
- **3-Season Headless Reference Harness:** **PASS** (`0` errors, `12/12` WC-2026 groups `confed_viol=0`, `uefa_bad=0`, `host_col=0`, `dupes=0`; AFC `afc_r3_4th_place_auto=0`; `7/7` negative fault detectors CAUGHT).
- **20-Season Italy 5-Tier Real-DB Rollover Harness:** **PASS** (`148,160` matches across 23 playable leagues, `0` dupes, `0` size drift, `0` FIGC U23 violations) + Live `fm2006_2024.exe` Italy New Game down to Eccellenza **PASS** (`VEH=0`).
- **Pixel 2.5D Self-Test & Events Rehearsal:** `5/5 PASS` (`0.33 ms/frame`) + `0 failed` (`2,696 frames / 138.5 FPS`, `told=9`, `restarts=4`, `folds=1`, `0` VEH faults).
- **`2/2`** Real Live OS Mouse-Click Proof PASS (Chairman on Club Info `tcip` & Director on Staff `tcsp` -> `PERSON_SCREEN 0x00EAC244`, `VEH=0`, `dGDI=+0`, `dUSER=+0`).
- **`8/8`** Dual Live Smoke **PASS** (Vanilla Parity `4/4` + Full Ecosystem `4/4`, `VEH_FAULTS=0`, `dGDI=+0`, `dUSER=+0`).
- **`31/31`** DB integrity audit **PASS** (`0` UID drift, `0` zero-attribute active players, `Holland=SELECTABLE`, `54/54` UEFA UCL nations, `0` lower-div clubs in UCL) + **`7/7`** 60-Year (2025–2084) Anti-Inflation invariants **PASS**.
- **CC0 1.0 Clean-Room Export:** Open-source C++ headers in [`src/speedup/`](src/speedup/), `0` local path leaks, `0` third-party hits.

| Package | Size | SHA-256 |
|---|---|---|
| `FM2006_v0.5.7_Update_Patch.zip` | `16.27 MB` | `55B3250FC83EC6178E6EB728A32BC4EBF882E6188DC5461024A1FE08A844121C` |
| `FM2006_v0.4.1.8_Update_Patch.zip` | `16.17 MB` | `2785B09B5098EF24EB107E696036296D8D39E58465815158B606259FB7A6086F` |
| `FM2006_v0.4.1.9_Update_Patch.zip` | `102.23 MB` | `66F94BBB0865B47C4A78B84D91AE3FB1E86A5F8318A7533801FE56BF57EB67EE` |
| `FM2006_v0.5.8_Update_Patch.zip` | `102.33 MB` | `2F9C005110A435592DF808BAD5C2A06159C87BD63E33696374A25A361857BE6D` |

---

## Match & Ecosystem Controls

| Key / Control | Action |
|---|---|
| **`F10`** *(in match)* | Toggle **Pixel 2.5D** Broadcast Match Viewer (`C` = cycle camera, `F12` = cycle zoom, `Tab` = fold stats; HD 2D++, 5-in-3 subs, MatchAnalytics & VAR continue underneath) |
| **`F9`** *(in match)* | Toggle **HD 2D++** broadcast pitch ↔ native FM 2006 2D pitch |
| **`F6`** / **`Shift+F6`** | Cycle **MatchAnalytics** overlays (Off → Shot Map → xG Timeline → GPU Heatmap → Pass Network) |
| **`Alt+LMB`** | Click any player on pitch for personal GPU Heatmap |
| **`F7`** / **`F8`** | Tactical Shape & Compactness (`F7`) / Live "As It Stands" Table (`F8`) |
| **`Ctrl+Shift+S`** | Export `1600×960` Dark Broadcast PNG + JSON Post-Match Report |
| **`Ctrl+Shift+I`** | Native Turbo **Instant Result** with smart auto-subs (`ESC` to abort cleanly) |
| **`Ctrl+Alt+=`** / **`-`** / **`0`** | Adjust HiDPI UI scaling (1080p / 1440p / 4K / 8K) |
| **Main Menu Card** *(v0.5.8)* | Select Career Mode (`Manager` / `Director of Football` / `Club Owner`) & opt-in Ecosystem modules before New Game (locked per-save in atomic sidecar JSON) |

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
