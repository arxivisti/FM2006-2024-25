# FM 2006 (2024/25) — Modern Conversion Mod (`v0.5.5` Ecosystem & Modern Wide v3.2 · `v0.4.1.6` Base HD 2D++)

> English · Русский: [README_RU.md](README_RU.md) · Install: [INSTALL_EN.md](INSTALL_EN.md) · Changelog: [CHANGELOG_EN.md](CHANGELOG_EN.md) · Open Source (CC0 1.0): [`src/speedup/`](src/speedup/)

A total-conversion mod that brings **Football Manager 2006** into the **2024/25** era and beyond: a rebuilt & polished modern world database (exact birth dates across 459k players/staff, 22,383 restored unemployed manager/staff roles, **29,022** native Preferred Moves, **54/54** authentic 2024/25 UEFA European Cup entrants), a Large-Address-Aware executable (`fm2006_2024.exe`), a fully open-source **CC0 1.0** C++ runtime hook & speedup library (`fm2006_speedup.dll`), **Native Modern Wide v3.2 UI Overhaul**, **optional opt-in v0.5.5 Club & Career Ecosystem** (Director of Football 2.0, Club Owner 2.0 + Financial Cockpit, Architectural Campus Blueprint, Personal Life 2.0 + Market Manager Contracts, Merch & Sponsors 2.0, Training Studio live writeback, Medical Center & Scouting Center 2.0), **Direct2D MatchAnalytics**, **Turbo Instant Result** with smart native auto-subs, **strict 5-in-3 substitution windows & live UEFA Homegrown registration**, **WC-2026 15-stadium multi-host pool & Sunday Finals**, **Living World** inactive leagues/trophies, and **4× faster sprite-cached HD 2D++ (`F9`)**.

---

## Choose Your Release: `v0.5.5` (Full Ecosystem + UI Overhaul) vs `v0.4.1.6` (Base DB + Engine Fixes)

Both releases share the exact same verified **`167/167`** x86 test suite, **`31/31`** DB audit, **`0`** 3D/Godot symbols, and **`100% opt-in` vanilla-safe default** (`Mode=manager`, all optional Ecosystem modules `Enabled=0` in `fm2006_speedup.ini` — toggle any career mode or module in the Main Menu before creating a New Game!):

| Release Track | Status | What's Inside | Best For |
|---|---|---|---|
| **[`v0.5.5`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.5.5)** *(Plug-and-Play All-in-One — **Full Ecosystem + Native Modern Wide v3.2 UI**)* | **Latest Feature Release** | **Everything in `v0.4.1.6` PLUS the complete v0.5.5 Ecosystem & UI Overhaul (100% opt-in per-save):** DoF 2.0 (234 dilemmas, Head Coach tactics, Smart Bosman), Owner 2.0 + Financial Cockpit (shares, dividends, LBO/EGM, takeovers, feeders), Campus 2.0 CAD Blueprint, Personal Life 2.0 + Market Manager Contracts & Comfort Tiers, Merch & Sponsors 2.0 (Star Player, Rivals, Nicknames), Training Studio (live writeback to `TRAINING_MGR`), Medical Center (8-zone injury silhouette), Scouting Center 2.0 (world map, 8-col sorting, native actions), redesigned Main Menu & native sidebar, 60-year anti-inflation balance (`7/7 INV` PASS) | Players who want the full modern UI overhaul and optional deep Club/Career Ecosystem (`167/167` x86 PASS, `452` UI screens audited `0` clips/overlaps, `8/8` Dual Live Smoke PASS, `100%` vanilla parity when left off) |
| **[`v0.4.1.6`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.4.1.6)** *(Plug-and-Play All-in-One — **Base DB + Engine Fixes, HD 2D++ Only**)* | **Stable Base Release** | **Focused DB & Engine Bugfix Release (thanks to `BoldFatCat`!):** Strict 5-in-3 substitution windows (max 3 live stoppages + free HT, 4th blocked), WC-2026 15-stadium USA/MEX/CAN pool (no Rose Bowl monopoly) + Sun Jul 19 Final, authentic 2024/25 UEFA entrants across 54/54 nations (0 lower-div clubs in UCL), Russian `Dynamo` standardization + `Dynamo-2 Moscow` / `Krasnodar-2` / `Zenit-2` / `Rubin-2` / `Baltika-2`, clickable Chairman/Director (`VirtualQuery` guard), market manager starting contracts, smooth HD 2D++ goal replays, MatchAnalytics & Turbo Instant Result | Players who want the purest classic Manager experience with the latest 2024/25 database, modern tournament formats, MatchAnalytics, and engine fixes |
| **[`Beta 0.1.33`](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1.33)** *(Legacy Classic Formats)* | **Classic Formats** | Traditional 2006 UCL/UEL group stages, 32-team WC, 16-team Euro with the 2024/25 DB & speedups | Players who prefer traditional 2006 tournament structures |

---

## Native Modern Wide v3.2 UI & `v0.5.5` Ecosystem Showcase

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

## What's New in `v0.4.1.6` & `v0.5.5` (Shared DB + Engine Fixes — Special Thanks to `BoldFatCat`!)

- **Strict 5-in-3 Substitution Windows (Off-by-One Fixed):** First-half tactics pauses (e.g. `36'`) are no longer misclassified as free Halftime when `cur_slice` pauses. Enforces strictly **3 live stoppages + free Halftime** (`36' -> 1/3`, `45' HT -> 1/3 free`, `62' -> 2/3`, `70' -> 3/3`, `74'` **blocked**; Extra Time unlocks 6th sub & 4th window).
- **World Cup 2026 Multi-Stadium Pool (Zero Rose Bowl Monopoly):** Fixed `STADIUM+0x2C (CITY*) -> CITY+0x2C (NATION*)` resolution (previously reading `STADIUM+0x48` owner club) and added independent secondary hashing across **15 host stadiums** (`USA: 10`, `Mexico: 3`, `Canada: 2`), eliminating single-stadium collapse while preserving **Sunday July 19, 2026 Final**.
- **Authentic 2024/25 UEFA Starting Entrants & Lower-Division Cleanup (`0 B` delta, `0 UID drift`):**
  - All **54/54** eligible UEFA nations (excl. Liechtenstein, whose `FC Vaduz` enters UECL) now start with their authentic 2024/25 UCL/UEL/UECL entrants — fixing previously missing/misplaced champions for **Montenegro** (`FK Dečić`), **Azerbaijan** (`Qarabağ`), **Armenia** (`FC Pyunik`), **Georgia** (`Dinamo Batumi`), **Kazakhstan** (`FC Ordabasy`), **Wales** (`The New Saints`), **Gibraltar** (`Lincoln Red Imps`), **Andorra** (`UE Santa Coloma`), and **San Marino** (`SS Virtus`), and synchronizing stale FM 2006 `last_position` across 18 nations (`Ludogorets`, `APOEL`, `Flora Tallinn`, `KÍ Klaksvík`, `HJK`, `Víkingur`, `Maccabi Tel Aviv`, `Ballkani`, `Panevėžys`, `Differdange 03`, `Petrocub`, `Struga`, `Larne`, `Shamrock Rovers`, `Celje`, `Borac Banja Luka`).
  - Cleared stale `last_position` (`11,202` rows) and `Continental Cup` flags (`8,280` rows) across all European lower/unassigned divisions — **`0` lower-division clubs in UCL** (including Montenegro 2.CFL).
- **Russian Naming (`Dinamo -> Dynamo`) & B-Teams (`Dynamo-2`, `Krasnodar-2`, `Zenit-2`, `Rubin-2`, `Baltika-2`):**
  - Standardized Russian club naming from `Dinamo` to `Dynamo` across `server_db.dat`, `client_db.dat`, and `lang_db.dat` with `0 B` delta while keeping non-Russian authentic clubs (`Dinamo Zagreb`, `Dinamo Bucureşti`, `Dinamo Tbilisi`, `Dinamo Batumi`, `Dinamo Minsk`, `Dynamo Kyiv`) untouched.
  - Restored active 2024/25 Second Division assignments and realistic reputations for `Dynamo-2 Moscow` (`rep 0 -> 3500`, Second Div West), `Zenit-2` (`rep 3600`), `Rubin-2` (`rep 3100`), `Baltika-2` (`rep 2800`), `FC Krasnodar-2` (`rep 4200`, linked to `FC Krasnodar`), and `Spartak Moscow 2` (`rep 4300`, legacy duplicate detached).
- **Clickable Chairman & Directors:** Unlocked clicking Chairmen/Directors on Board & Staff screens (`0x004F27FE` & `0x00507307`) with strict `VirtualQuery` + `NON_PLAYER` vtable guards (`0` crashes).
- **Market-Realistic Human Manager Starting Contracts & Personal Life 2.0 Comfort Tiers:**
  - Hooked `FULL_CONTRACT::calc_initial_contract` (`0x008B0C60`) strictly for `HUMAN_NON_PLAYER` vtables (`0` impact on AI managers) across **6 market tiers** (`Amateur €0`, `Semi-Pro €300–1.5k/wk`, `Small D1 e.g. Flora Tallinn €1.5k–5k/wk`, `European Mid €5k–18k/wk`, `Top-5/UEL €20k–65k/wk`, `UCL Giant €70k–220k/wk`) with a `3.6%–5.8%` weekly wage-budget cap and Past Experience scaling.
  - Calibrated Personal Life 2.0 comfort tiers (`Tier 1 Modest €2.2k/mo` → `Tier 4 Lavish €113.7k/mo`) with automatic starting tier selection and realistic starting savings so small-club managers never start in deficit.
- **Smooth HD 2D++ Goal Replay Cadence:** Adaptive slow-motion replay tick-interval EMA (`~138 ms` during replay → instant reset to `50 ms` on live resume) eliminates mid-tick freeze-stutters during slow-motion replays.

---

## Core Foundation & Engine Speedups (Included in All Modern Releases)

- **Modern 2024/25 World Database:** Germany down to **D6 Verbandsliga**, **Ukraine Druha Liha A/B**, **Russia June 2024** autumn–spring start, Serbia rebuilt, 205 playable nations, 459k exact DOBs, 22,383 restored unemployed staff roles, **29,022** native Preferred Moves, **323** clubs with UEFA 5-year coefficients across 55/55 nations, bidirectional **Dynamic League Reputation**.
- **Modern Economy, `FinanceSync` & Universal `×2.80` Currency Scaling:** Scales all **53** UI currencies identically with exact reverse input and cross-currency invariance.
- **HD 2D++ Broadcast Renderer (`F9`) & VAR v2:** Hardware-accelerated Direct2D 60–144 FPS pitch with **30 iconic real stadiums** + **50 regional stadium variations across 12 geographic regions** (`~1.0 ms/frame` sprite-cached pipeline) + VAR v2 overlays.
- **Massive Engine Speedups (DLL v58+):** `53.8×` faster launch with huge graphics packs (`~171 s → 3.2 s`), `3.66×` faster New Game creation, `2.5×–3.5×` faster weekly simulation, SIMD `zlib-ng` level-1 saving (~1 s), Save Fortress atomic saves, HiDPI scaling up to 4K/8K.

**Target game version:** Football Manager 2006 **`6.0.2f72973`** (32-bit Windows build, `fm.exe` = 15,904,768 bytes, SHA-256 `3c20470ae0c730d03eb548bc9a80b56e06ab653bbca89c95f1bd38481fae5b90`).

---

## Verification & Key Checksums (`v0.4.1.6` / `v0.5.5`)

- **`167/167`** x86 automated engine, UI & regression tests PASS (incl. `452`-screen Native UI layout audit `clipped=0, overlaps=0, hit_overlaps=0, odd_wording=0`, `dGDI=+0, dUSER=+0`).
- **`31/31`** DB integrity audit PASS (`0 UID drift`, `0 B` delta, `Holland=SELECTABLE`, `54/54` UEFA UCL nations, `0` lower-div clubs in UCL).
- **`7/7`** 60-Year (2025–2084) Anti-Inflation & AI Parity invariants PASS + **`8/8`** Dual Live Smoke (Vanilla Parity `4/4` + Full Ecosystem `4/4`, `VEH_FAULTS=0`).
- **`2/2`** Headless Reference Seasons PASS (`UCL 36t/144m`, `UEL 36t/144m`, `UECL 36t/108m`, `d2_bad=0`, `cross_dupes=0`, `7/7` negative detectors caught).
- **CC0 1.0 Clean-Room Export:** `74` files in [`src/speedup/`](src/speedup/), `0` local path leaks, `0` 3D/Godot symbols.

| File | SHA-256 |
|---|---|
| `fm2006_speedup.dll` | `84E492054C8D5696210C0870E0AB90E32311F1AC0DDC78B7ABBCEACC577F8E36` |
| `fm2006_speedup.ini` | `DCE1EF2E7D8CE660F8A03B3074401A6B5B6C2FDC92FE402CAD324E9713F89782` |
| `fm2006_2024.exe` | `B0D1597EC0D77726EBDFC3F6621C8FA16578955490F73EF65682BC2C5D67E5A9` |
| `data/db/server_db.dat` | `BFEFD89DED5EA26C947C3AD600B59834755EB25888E2338603E2A7A3F5386C18` |
| `data/db/client_db.dat` | `CC31F0D5F4C669759FDE2988FA904C6AE49941927864853CC6D20DD17FBF0D2B` |
| `data/db/lang_db.dat` | `4A2CC720DC36A754C708AE05348E2D3B8EDEC681AA58DF81A447CAA07BD33038` |
| `data/db/people_db.dat` | `64881DE8BAB8DEFF2EB5DC269524501884C495B39CD8534CA5545D824B893AD3` |

---

## Match & Ecosystem Controls

| Key / Control | Action |
|---|---|
| **`F9`** *(in match)* | Toggle **HD 2D++** broadcast pitch ↔ native FM 2006 2D pitch |
| **`F6`** / **`Shift+F6`** | Cycle **MatchAnalytics** overlays (Off → Shot Map → xG Timeline → GPU Heatmap → Pass Network) |
| **`Alt+LMB`** | Click any player on pitch for personal GPU Heatmap |
| **`F7`** / **`F8`** | Tactical Shape & Compactness (`F7`) / Live "As It Stands" Table (`F8`) |
| **`Ctrl+Shift+S`** | Export `1600×960` Dark Broadcast PNG + JSON Post-Match Report |
| **`Ctrl+Shift+I`** | Native Turbo **Instant Result** with smart auto-subs (`ESC` to abort cleanly) |
| **`Ctrl+Alt+=`** / **`-`** / **`0`** | Adjust HiDPI UI scaling (1080p / 1440p / 4K / 8K) |
| **Main Menu Card** *(v0.5.5)* | Select Career Mode (`Manager` / `Director of Football` / `Club Owner`) & opt-in Ecosystem modules before New Game (locked per-save in atomic sidecar JSON) |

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
