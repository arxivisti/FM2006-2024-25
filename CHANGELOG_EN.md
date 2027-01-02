# Changelog — FM 2006 (2024/25)

Back to [README.md](README.md) · Русский: [CHANGELOG_RU.md](CHANGELOG_RU.md)

Target: Football Manager 2006 `6.0.2f72973`. Addresses are virtual addresses in that build (`ImageBase 0x00400000`).

## v0.7.5.7 (Full) / base-0.5.7 (Base) / era-0.2.5.7 (Multi-Era Beta)

### Shared Stability Fixes (`main` + `exp/multi-era`)
- **Fix `GROUP_STAGE::record_result` crash (`0x00B588EF`, `0xC0000005`):** Auto-heals out-of-bounds `group_index` (`fixture+0x69`) by matching fixture teams to their valid `LEAGUE_STAGE`, safely skips unrecoverable indices without triggering the `DEL_ARRAY<LEAGUE_STAGE*, int8_t>` OOB warning or `NULL` dereference crash, and guards the `group_index == -1` broadcast loop against `NULL` group slots (reported by `BoldFatCat`, June 11, 2027).
- **Fix `RULE_GROUP_LIST` `"Array access out of bounds"` (`0x00ACB1DE`):** Replaces signed `int8` indexing on `RULE_GROUP_LIST::get_at` (`0x01113988 -> 0x0049A540`) with a safe `uint8` bounds check returning a clean `NULL` fallback on save loads (zero OOB dialogs, plus safe `>127` rule-group support).

### Multi-Era Beta (`era-0.2.5.7`, `exp/multi-era`)
- **Dynamic Era Graphics (`dynamic_era_graphics=1`, rollback `=0`):** Era/year-aware `logos/`, `flags/`, `players/`, `kits/` (`data/graphics/era_overrides/`, 758 clean normalized PNGs + user-editable `[EraCutoffs]` in `era_graphics.ini`), deterministic `config.xml` resolution priority, clean July 1 cache flush (`dGDI=+0`, `dUSER=+0`), and direct per-row historical club badges in career/competition history tables (including `Juventus 1139` / `Inter 1135` fix).
- **Emerging UEFA Nations — European Spots & Live Coefficients (`eur_mne_hooks=1/1`):** Resolved `0x00B662D0` hook collision between `Module 13` and `Module 48` for Montenegro (`2007/08+`), Gibraltar (`2014/15+`), and Kosovo (`2017/18+`), added native `EUR_SEEDING+0x48` registration (`0x2C` `UEFA_NATION_COEFF` + `NATION+0x148 >= 6`), seasonal coefficient denominator (`+0x16`) tracking (including `UECL-32`), and clean `<2021` / `2021–2023` (`UECL-32`) / `2024+` (`Swiss-36` / `UECL-36`) coordination.

### Release Archives (`release_out/v0.7.5.7/`)
- `OSFM_v0.7.5.7_Full_AllInOne_CC0.zip` (`133.87 MB`, SHA-256 `495E7E88C7FBAAD43CF0B74BB549BD35B81F7B2D52F223FADFBFE3B25EBD379F`)
- `OSFM_base-0.5.7_Base_AllInOne_CC0.zip` (`129.37 MB`, SHA-256 `1DD8184FEB57E0BD2DE4B3B3DFB873CB9275CEDF76FF0E71069B16349853FC9A`)
- `OSFM_MultiEra_era-0.2.5.7_AllInOne_CC0.zip` (`466.96 MB`, SHA-256 `DEA94ACB95F147F01A212D54AE9FF69172C63D1E8D23E22B3F5E9CE6C75F41D2`)

## v0.4.1.5 (Latest — Community Bugfix Batch 2+3 + HD 2D++ Goal Replay GPU Optimization)

> **Plug-and-Play All-in-One Package (`FM2006_2024-25_v0.4.1.5_HD2D.zip` — HD 2D++ Only, `3D_symbols=0`):** Fixes **5 high-impact community playtest issues** reported by **`BoldFatCat` (Reddit, Batch 2 + 3)** across live 5-in-3 substitution slots, World Cup 2026/2030+ neutral host stadiums & Sunday Final schedule, UEFA Coefficients bottom-table slots, and `people_db.dat` (birth dates off by +1 day, 22,383 unemployed staff roles incl. Zidane/Mourinho/Conte/Flick, and aging free agents), plus a **4× GPU optimization for HD 2D++ goal replays** (`p50 = 0.997 ms`, `p95 = 1.275 ms`, `0` rebuilds, `0` GDI/USER leaks). **Start a New Game** to apply the updated `people_db.dat`.

### 1. Live 5-in-3 Substitution Slot Counter Fixed (`match_rules_v04_mod.h`)
- **Root Cause:** In *Only Commentary* or between *Key Highlights*, `cur_slice` could remain frozen across distinct match minutes, causing `stoppage_key` to collide and stick the window counter at `1/3` instead of blocking the 4th in-play window.
- **Fix:** Keyed substitution stoppages deterministically by `(period, minute, cur_slice)` (`mr_compute_stoppage_key_pure`) with stale-slice minute reconciliation; Half-Time (`45' HT`) remains free while the 4th in-play window is strictly blocked (`36'=1/3 -> 45'HT=1/3 -> 72'=2/3 -> 85'=3/3 | 89' blocked=1 | commentary_win=3/3`).

### 2. World Cup 2026/2030+ & Euro 2024+ Neutral Host Stadiums on ALL Stages (`modern_formats_common.h`, `modern_wc48_mod.h`, `modern_euro24_mod.h`)
- **Root Cause:** `CS_CTOR` (`0x00B49B85`) initialized `cb[0x32]=1` and `LEAGUE_STAGE` (`0x00B5B709`) hardcoded `venue_type=1`, causing `FIXTURE_SCHEDULER::assign_stadium` (`0x00B4E730`) to exit early before reaching our host-stadium hook and assign non-host home venues (such as Johan Cruijff ArenA in Amsterdam) in knockout / 3rd Place Play-off ties.
- **Fix:** Hooked `FIXTURE_SCHEDULER::assign_stadium` (`0x00B4E730`, verified live `asgn=1`), forced `venue_type` `6..15`, set `cb[0x32]=6u` in Stage 1, and post-verified `fx[0x14]=1` (`neutral=1`) + host-nation `STADIUM*` (with direct DB `0x014EAA78` fallback) across **every** stage (`Group Stage, R32, R16, QF, SF, 3rd Place Play-off, Final`). Verified `363/363` matches (`2026/2030/2034 + Euro 2028`), **`0` foreign stadiums, `0` non-neutral fixtures, `3/3` host 3rd-place venues**.

### 3. World Cup 48 Dynamic Gregorian Schedule — Sunday Final, Saturday 3rd Place & `>= 3d` Gap (`modern_wc48_mod.h`)
- **Root Cause:** FM 2006 offsets competition dates by `Anchor(comp_yr) - Anchor(template_yr)` (`0x00AF5280`, nearest Saturday to Jan 1). Passing template year `2000` (a leap year) shifted 2030+ cycles by `-2 days` (producing a 1-day MD3→R32 turnaround and a Wednesday Final).
- **Fix:** Added `wc48_build_cycle_calendar_pure(yr)` and passed the true tournament year `yr = mf_comp_year(comp)` to `LS_CTOR`/`CS_CTOR`/`LS_ADD_MATCH_DATE`/`CS_SET_ROUND_DATE` (zero anchor drift). Verified `5/5` Sunday Finals (`2026=Sun Jul 19`, `2030=Sun Jul 21`, `2034=Sun Jul 16`, `2038=Sun Jul 18`, `2042=Sun Jul 20`), `5/5` Saturday 3rd-Place matches, and `min_gap_MD3_R32 = 3 days`.

### 4. HD 2D++ Goal Replay & Viewer GPU Optimization (`hd2d_overlay_mod.h`, `match_analytics_mod.h`, `instant_result_mod.h`)
- **Zero-Rebuild & Sprite-Cached Pipeline:** Latched `bench_side` (eliminating `144–172 ms` `static_bg_bmp` rebuild freezes when bench icons hide during replays), added clean timecode-jump/rewind reset (`hd2d_detect_timecode_jump_pure`), and moved per-frame player shadows, matte discs+numbers (`tok_pool_bmp[64]`), surnames+shadows (`name_pool_bmp[64]`), rim facing pointers (`ptr_bead_bmp[8]`), 11-bucket stamina arcs (`stam_arc_bmp[11]`), static goal canopies (`goal_over_bmp[2]`), seamless scrolling weather (`ID2D1BitmapBrush`), crowd occupancy pill, Analytics Sidebar (`sb_cache_bmp`), and `[Skip to FT]` button into pre-baked GPU sprite caches with batched Pass B1/B2/B3 and 1:1 `NEAREST_NEIGHBOR` background blits.
- **Measured Real GPU Impact (120-frame goal replay w/ rain, active net wobble, bench-hide & mid-replay rewind):**
  - `p50`: `4.176 ms -> 0.997 ms` (**`4.19×` faster**)
  - `p95`: `6.095 ms -> 1.275 ms` (**`4.78×` faster**, strictly `<= 2.0 ms`)
  - `max spike`: `6.356 ms` (and `144–172 ms` on rebuild) -> **`1.643 ms`** (`rebuilds = 0`, `dGDI = +0`, `dUSER = +0`)

### 5. Database Polish (`people_db.dat` — `0 B` delta, `0 UID drift`) & UEFA Coefficients Bottom Table (`modern_uecl36_mod.h`)
- **Birth Dates Fixed (`-1 day`):** Corrected the systematic `+1 day` conversion offset across **`459,211`** FM24-imported people (`32,406` stock FM06 records untouched) — verified exact real dates for Messi (`1987-06-24`), Mbappé (`1998-12-20`), Haaland (`2000-07-21`), Bellingham (`2003-06-29`), Yamal (`2007-07-13`), Rodri (`1996-06-22`), Salah (`1992-06-15`), Kane (`1993-07-28`), Zidane (`1972-06-23`), Mourinho (`1963-01-26`), Conte (`1969-07-31`), Flick (`1965-02-24`), and Lopetegui (`1966-08-28`).
- **Unemployed Manager & Staff Roles Restored (`22,383` staff):** Restored exact roles from FM24 `basic_people_db.dat` for unemployed staff that previously appeared as generic Coach/None — including **`8,234` Managers (`cl_job=16`)** (Zidane, Mourinho, Conte, Flick, Lopetegui, Sampaoli, Frank de Boer, Villas-Boas, etc.), `7,792` Coaches, `3,346` Assistant Managers, `1,055` Directors of Football, `819` Scouts, and `649` Physios (`0` mislabeled roles).
- **Aging Unemployed Free Agents Calibrated (`3,560` age `32+`):** Calibrated `473` retired FM06 legends (`age 38+`: Ronaldinho, Buffon, Eto'o, Figo, Ballack, Totti, Nedvěd, Cafu -> `rep <= 25, CA <= 30`) and aging free agents (e.g. Gareth Bale `rep 180->112, CA 142->122`) so top clubs stop bidding for retired ghosts; contracted players untouched.
- **UEFA Coefficients Bottom-Table UI (`#51–#55` & San Marino `792`):** Updated `uecl36_post_set_nation_slots` in `modern_uecl36_mod.h` so active associations at the bottom of the UEFA coefficients table display their real `1 UCL Q1 + 2 UECL Q1` slots instead of vanilla `0`.

### 6. Verification Summary (100% PASS)
- **x86 Automated Suite (`run_x86_tests.exe`):** **`127/127` PASS** (`0` GDI/USER/Handle leaks, `3D_symbols=0`).
- **Live v0.4.1.5 Verification Harness (`tools/verify_v0415_harness.py`):** **`4/4` GATES PASS in `6.88s`** (`GOAL_REPLAY_PERF`, `SUB_SLOTS_5_IN_3`, `WC48_HOST_VENUES_AND_SUNDAY_FINAL`, `CLEAN_EXIT_ZERO_LEAKS`, `VEH_FAULTS=0`, `5/5` SHA-256 anchors).
- **DB Audit (`fm2006_diag.py`):** **`31/31` tables PASS** (`0 UID drift`, `0 B` delta on `people_db.dat`, `CA>PA=0`, `zero_all_pos=0`, `PPM=29,022`, `Holland=SELECTABLE`).
- **Clean-Room CC0 1.0 Source (`src/speedup/`):** `62` files (`local_path_leaks=0`, `third_party_hits=0`).
- **Key Artifact SHA-256:**
  - `fm2006_speedup.dll`: `84514AA308D0D151B6CDE6B26EA22FE603DD56E511B2EB0CEC6739699D439678`
  - `fm2006_2024.exe`: `B0D1597EC0D77726EBDFC3F6621C8FA16578955490F73EF65682BC2C5D67E5A9`
  - `data/db/server_db.dat`: `CF4B98F23B01B2D9304682C6BAFEA3E939212007686BB2060A8DB60E02F55547`
  - `data/db/people_db.dat`: `64881DE8BAB8DEFF2EB5DC269524501884C495B39CD8534CA5545D824B893AD3`
  - `data/db/client_db.dat`: `0B5368A1D43CB591ABF2922141FCAC10F516B31D6B17278FFEA5F33022DE2DF9`
  - `data/db/lang_db.dat`: `52B055A0A8D984678ECBCF99CE7C016999E9EEF00847F64EF2990AC21A99CAEC`

*Special thanks once again to **`BoldFatCat` (Reddit)** for the thorough Batch 2 & 3 live playtesting reports that drove every fix in `v0.4.1.5`!*

## v0.4.1.4 (Latest — Community Hotfix + Shared Opt-In Director of Football Mode)

> **Plug-and-Play All-in-One Package (`FM2006_2024-25_v0.4.1.4_HD2D.zip` — HD 2D++ Only, `3D_symbols=0`):** Fixes **6 critical live-playtest bugs** reported by **`BoldFatCat` (Reddit)** across the database, World Cup 2026 / Euro 2024+, UEFA 2024/25 qualifying & history, HD 2D++ highlights, and Russian First League relegation. Also includes the shared opt-in **Director of Football (DoF) Career Mode** (**disabled by default: `[CareerMode] Mode=manager`** -> 0 DoF hooks, 100% vanilla Manager parity). **Start a New Game** to restore Holland in selectable leagues and pick up the `server_db.dat` fix.

### 1. Holland Restored in New Game League Selection *(CRITICAL — `server_db.dat`)*
- **Root Cause:** Marking `AGOVV Apeldoorn` (`100936`) extinct left Dutch Tier 4 Group C (`862768`, Vierde Divisie C) with `13` clubs instead of the `14` minimum enforced by `HOL_get_minimum_division_teams` (`0x00BDEC60`), causing FM 2006 to hide the Netherlands on the New Game screen.
- **Fix:** Reassigned `VV OJC Rosmalen` (`8161092`, active Dutch amateur club) from Lower Division (`1301432`, `113 -> 112 >= 100`) to `862768` (`13 -> 14`), verified `0 B` size delta & `0 UID drift` (`Holland=SELECTABLE`: Eredivisie=18, Eerste Divisie=20, 6×Hoofdklasse=14, Lower=112).

### 2. World Cup 2026 (`WC-48`) & Euro 2024+ Podium, Venues, Dates & Confederation Draw
- **Correct Winner vs 3rd Place Play-off:** Fixed `CS_BUILDER::set_round_finishing_pos` (`0x00B3BAD0`) and outcome registration so 3rd Place (`0x13`) assigns strictly 3rd/4th place and never overrides the World Cup / Euro Final (`0x14`) winner.
- **Neutral Host Stadiums:** Fixed Stage 1 venue flags (`cb+0x22 = 6u`), neutral fixture flag (`fx[0x14] = 1u`), and single/multi-host stadium routing (`mh_stadium_pick_inner`, `total_hosts >= 1`) so WC-2026 plays strictly in USA/Mexico/Canada and Euro-2024 / WC-2034 in their host stadiums (no random home venues).
- **Exact Group-Stage Dates:** Fixed `VA_MF_LS_ADD_MATCH_DATE` `arg5` weekday-snap bug (`arg5 = 0`) so MD2->MD3 no longer collapses into a 1–2 day gap (`wc_gs_gap = 5d`, `e24_gs_gap = 4d`).
- **Confederation Separation in WC-48 Group Draw:** Enforced strict FIFA confederation separation (<= 1 per non-UEFA confed, <= 2 UEFA per group) — verified **`0/100`** confederation violations (`0/100` CAF violations) across 100 randomized seeds.

### 3. UEFA 2024/25 Qualifying Drop-Down & Micro-Nation Slots (`UCL` / `UEL` / `UECL`)
- **Save/Load-Invariant UCL Q3 Loser Drop-Down (Rangers Fix):** Replaced volatile global Q3 tracking with a deterministic 52-club UCL Stage 0 slot partition (`0..37` & `48..51` Champions Path, `38..47` League Path) plus tie-partner deduction and `UEL Direct <= 13` cap, guaranteeing UCL Q3 League Path losers drop cleanly into UEL League Phase even across Save/Load cycles.
- **Bottom-4 UEFA Associations (Ranks 52–55 / San Marino):** Whitelisted San Marino (`nat_uid=792`, global Lower Division `0x64`) in UEFA eligibility checks and prioritized bottom-4 Q1 allocation so ranks `#52..#55` (Wales, Montenegro, Gibraltar, San Marino) always receive their `1 UCL Q1 + 2 UECL Q1` spots (`bot4_ucl_q1=4/4`, `bot4_uecl_q1=8/8`).

### 4. UEFA Conference League (`1301398`) Past Winners / History Tab Restored
- **Root Cause:** `server_db.dat` already stored all 3 real winners (`2022 Roma`, `2023 West Ham`, `2024 Olympiacos`), but `EUR_INTERTOTO_CUP` vtable `slot[59]` (`+0xEC`, `VA 0x01122E38`) pointed to `0x0084E950` (`return false`), causing `0x008ADB71` to strip `'cshi'` (Past Winners) from the competition menu.
- **Fix:** Patched vtable `slot[59]` at `0x01122E38` to `0x0074EBE0` (`return true`, matching UCL and UEL), restoring the full Conference League History / Past Winners screen.

### 5. HD 2D++ Highlights Smoothness & Realistic Goal Net Wobble
- **Post-Goal Highlight Lag Fixed:** Clamped EMA `tick_interval_s` to `[0.016, 0.095]`s, added highlight transition reset on `HIDN`/`HIDP` & `dt > 0.25s`, cleared stale VAR phase between highlights, and reset per-match goal state cleanly (`max_stall_iv=0.050s`, `post_hl_iv=0.050s`).
- **Realistic Goal Net Physics:** Switched net impact detection to rising-edge trigger with a 2.0s cooldown and `exp(-3.45 * t)` damping so the net settles naturally in `~1.35s` instead of vibrating endlessly while the ball rests inside the goal.

### 6. Russian First League (FNL) Relegation `5 -> 3` & B-Team Popup Guard + Vanilla Crash Shield
- **FNL Relegation Fixed (`5 -> 3`):** Added code patches #22 (`0x00BABC14`) & #23 (`0x00BABC40`) in `russia_pyramid.h` so 3 clubs (not 5) are relegated from the 18-team Russian First League.
- **B-Team Modal Warning Suppressed:** Replaced the modal alert call at `0x00B0A519` (`"B team relegated to actual division after league has finished"`) with a clean log-only stub in `bteams_global_mod.h` while preserving native `stage->update_table(1)`.
- **Vanilla Half-Time Screen-Transition Crash Shield (`0x00CF2270` -> `0x00CF2290`):** Guarded `POPUP_BUTTON::update_layout` against NULL `active_screen->window` during screen teardown.

### 7. Shared Opt-In Director of Football (DoF) Career Mode *(Default OFF: `Mode=manager`)*
- Includes the complete **Director of Football Mode** (`dof_mode_mod.h`, `dof_events_mod.h`, `data/dof_events.json` with 30 bilingual EN/RU dilemmas, Head Coach tactical delegation, Bosman Radar, Deal Grader, Project Players, Watch from Director's Box, atomic sidecar JSON) behind `[CareerMode] Mode=manager` (0 DoF hooks installed by default; switchable in Main Menu or via `Ctrl+Shift+M`).

### 8. Verification Summary (100% PASS)
- **DB Audit (`fm2006_diag.py`):** `31/31` tables PASS, `0 UID drift`, `0 B` delta on `server_db.dat` & `people_db.dat`, `Holland=SELECTABLE`, `UECL_HIST=3 [2022, 2023, 2024]`, `RUS_FNL=18`.
- **x86 Regression Suite (`run_x86_tests.exe`):** **`110/110` PASS** (`0` GDI / USER / Kernel Handle leaks, `3D_symbols=0`).
- **Dual Live Smoke Test (`Mode=manager` & `Mode=dof`) + L6 Auto-Soak (`verify_dof_live.py`):** **`8/8` PASS** (`77.8s`, `VEH_FAULTS=0`, `steady_dGDI=+0`, `steady_dUSER=+0`, both live matches `xi=11`, `subs=5`).
- **Clean-Room CC0 1.0 Source (`src/speedup/`):** `55` source/build/manifest files + `README.md` (`local_path_leaks=0`, `third_party_hits=0`).
- **Key Artifact SHA-256:**
  - `fm2006_speedup.dll`: `B71AA3FAD3A6175B89B3F0906E827F0C577523E6B6B08CDA4FDA969ED407AE1F`
  - `fm2006_2024.exe`: `B0D1597EC0D77726EBDFC3F6621C8FA16578955490F73EF65682BC2C5D67E5A9`
  - `data/db/server_db.dat`: `CF4B98F23B01B2D9304682C6BAFEA3E939212007686BB2060A8DB60E02F55547`
  - `data/db/people_db.dat`: `E4B22D98BE39BF50DD1CA56F186883B51C266000E5784181A68BE8FAD675286E`
  - `data/db/client_db.dat`: `0B5368A1D43CB591ABF2922141FCAC10F516B31D6B17278FFEA5F33022DE2DF9`
  - `data/db/lang_db.dat`: `52B055A0A8D984678ECBCF99CE7C016999E9EEF00847F64EF2990AC21A99CAEC`

*Special thanks to **`BoldFatCat` (Reddit)** for the detailed live playtesting and bug reports that directly shaped every fix in `v0.4.1.4`!*

## v0.4.1.3 (Experimental / Pre-release — MatchAnalytics, Live UEFA Homegrown, Turbo Instant Result + Auto-Subs, Preferred Moves, HiDPI & Save Fortress, Skin v3.2 & Full CC0 Source) — pre-release

> **Plug-and-Play All-in-One Package (`FM2006_2024-25_v0.4.1.3_HD2D.zip` — HD 2D++ Only, `3D_symbols=0`):** Major cumulative upgrade over `v0.3.0-beta.3`. **Start a New Game** to activate all 29,022 FM 2006 Preferred Moves (PPM) in `people_db.dat` along with all modern tournament formats. Stable `Beta 0.1.33` remains available for classic 2006 tournament structures.

### 1. Direct2D MatchAnalytics (`[MatchAnalytics]`, Module 35)
- **Live xG & Shot Map:** 6-feature logistic xG model calibrated to **`±2.72%`** error across 500 matches (`sum_xG = 1159.6` vs `1192` actual goals), with live sidebar xG counter and Shot Map overlay (`F6` — circle size = xG, green = goal, yellow = save, grey = miss).
- **GPU Heatmaps & Pass Network (`F6` / `Shift+F6` / `Alt+LMB`):** smooth Direct2D 24×16 team/attack/defense/half heatmaps, `Alt+LMB` click on any player for personal heatmap, and 11-node labeled Pass Network synced automatically to user team side & half-time pitch flip.
- **Auto VAR v2 Offside Lines, Calibrated PPDA & Tactical Overlays:** automatic VAR offside reference lines, calibrated PPDA (median **`10.51`**; High Press `8.19`, Mid Block `10.51`, Low Block `15.12`), Attack Momentum / Field Tilt, Tactical Shape & Compactness lines (`F7`), and Live "As It Stands" Table (`F8`).
- **Broadcast Post-Match Report Export (`Ctrl+Shift+S` / `[SAVE PNG]`):** exports a crisp **`1600×960` Dark Broadcast PNG + JSON** summary card to `screenshots\match_reports\` (`0.273 ms` avg D2D frame budget at 1080p, `0` GDI/User/Handle leaks).

### 2. Native Turbo Instant Result & Smart Auto-Subs (`[InstantResult]`, Module 39)
- **Pre-Match & In-Match Instant Result:** `[Instant Result]` button directly on the pre-match Team Selection screen (`Ctrl+Shift+I`) plus in-match `[Skip to FT]`, with 3 tactical plans (**`Play for Win`**, **`Defend`**, **`Rotate`**) and instant **`ESC`** abort with 100% state rollback.
- **Real Engine Playback Acceleration (No Fake Scores / No Holiday Hacks):** drives FM 2006's native `MATCH_CONTROLLER::master_playback_step` (`0x006452A0`) in batched ticks with automatic Half-Time / Team Talk advancement and 2D render skipping during turbo mode.
- **Native Smart Auto-Substitutions:** executes substitutions strictly through FM 2006's native pipeline (`can_make_more_subs 0x00623480`, `make_sub 0x006264D0`, `receive_human_tactics 0x00648150` + native `msg_type=3` packet) using native slot-state getters (`0x006230E0` / `0x00624A40` / `0x00624A90`), live condition (`[tb+0x6BC+slot*0x50]`), ironclad Double-Lock GK isolation (`ACTUAL_PLAYER::get_pos_gk 0x00A46A60` + `PLAYER_DATA+0x1C`), compatible line matching, and full adherence to both **5-subs-in-3-windows** and **Friendly** limits.

### 3. Modern Match Rules & Live UEFA Homegrown Evaluator (`[MatchRules]`, Module 35B)
- **Live 5-Subs-in-3-Windows Enforcement:** supports native 23-man (`11+12`) matchday squads, enforces 5 substitutions across at most 3 stoppage windows (plus free Half-Time window and +1 sub/+1 window in Extra Time) in official matches, while preserving native Friendly substitution rules.
- **Live UEFA Homegrown Hook (`0x00A51080`):** evaluates rules `0x26` (club-trained) and `0x27` (nation-trained) directly on the live UEFA Champions League / Europa League / Conference League squad registration screen, with automatic B/C-team lineage resolution via `CLUB->teams[]` (e.g. Real Madrid Castilla / C, Barcelona Atlètic, Bayern II), UEFA Art. 45.03 birth-date rules, and season-keyed cache hygiene (`Real Madrid: HGC=10, HGN=12` verified on live DB).

### 4. Preferred Moves (PPM) in `people_db.dat` *(New Game Required)*
- **29,022 Players Mapped to Native 48-Bit FM 2006 PPMs:** mapped cleanly to FM 2006's native 48-bit Preferred Moves bitfield inside `people_db.dat` (`0 B` size delta, `0 UID drift`, `0` runtime hooks required, `0` invalid bits across `676,529` person records).

### 5. HiDPI UI Scaling & Save Fortress (`[Display]`, `[SaveGuard]`)
- **Per-Monitor DPI v2 Scaling up to 4K/8K (`[Display]`):** removes FM 2006's `1600×1200` window cap, supports borderless/resizable windowed mode, sharp HiDPI scaling (`Ctrl+Alt+=` / `Ctrl+Alt+-` / `Ctrl+Alt+0`), startup small-screen fix, and intro-slide skip (`tip`: set `sharp_filter=0` for maximum scroll speed at 1440p/4K).
- **Save Fortress (`[SaveGuard]`):** 64-bit `>2 GB` save file offsets, checked `WriteFile`/`Z_FINISH`, antivirus file-lock sharing retry, and atomic `(Backup).fm` swap (never overwrites backup until the new `.fm` is flushed and verified).

### 6. Skin `fm2006_modern_wide v3.2` + Automatic WCAG Header Contrast (`[Skin]`, `[MatchUI]`)
- **Skin v3.2 Polish:** fixed layout clipping across 6 screens, added 40 crisp setup menu buttons + translucent glass `background.png`, and bundled **3 selectable themes** (`midnight`, `emerald`, `obsidian_crimson`) switchable via `[Skin] theme=...` in `fm2006_speedup.ini`.
- **Automatic WCAG 2.1 Header Contrast (`[MatchUI] HeaderContrastFix=1`):** guarantees `>= 4.5:1` contrast (verified `minCR=5.62:1` across 8 test clubs, `4.53:1` full sweep) on white/light clubs (Real Madrid, Tottenham, Valencia, Leeds, etc.) without touching dark clubs.

### 7. Optional `[MatchEngine]` Presets (`Enabled=0` by Default)
- **Opt-In Physics / Calibration Presets:** defaults to `Enabled=0` / `Preset=vanilla` (**100% bit-identical vanilla FM 2006 Match Engine**). Optional presets: `modern_balanced` (`2.50 goals/match`) and `fm08` (real constants extracted from `fm.exe 8.0.2`, `2.82 goals/match`, `70.8%` GK save rate, `0` NaNs).

### 8. Full CC0 1.0 Open-Source Release & Verification
- **Full Clean-Room Source Published (`src/speedup/`):** all **52** clean-room C++/Python/docs files of `fm2006_speedup.dll` released under **CC0 1.0 Public Domain** (`local_path_leaks=0`, `third_party_hits=0`, `3D_symbols=0`).
- **Verification Suite:**
  - **`89/89`** automated x86 DLL tests PASS (`run_x86_tests.exe`)
  - **`19/19`** negative detectors CAUGHT (`15/15` Neg15 suite + `4/4` UEFA HG negative guards)
  - **`5,000/5,000`** dense Swiss stress draws PASS (`0` failures), **`10,000/10,000`** MatchRules fuzz iterations PASS (`0` errors)
  - **5-season Reference CMD Harness** parity & **`0`** GDI / User / Kernel Handle leaks across 10 full lifecycle cycles
- **Key Artifact SHA-256:**
  - `fm2006_speedup.dll`: `8FEDBC6991E019812178CB72A0730EB898D2ABA6F864CDA2169D2978318125A9`
  - `fm2006_2024.exe`: `B0D1597EC0D77726EBDFC3F6621C8FA16578955490F73EF65682BC2C5D67E5A9`
  - `data/db/people_db.dat`: `E4B22D98BE39BF50DD1CA56F186883B51C266000E5784181A68BE8FAD675286E`
  - `data/db/server_db.dat`: `AE4350CA5B5F6845A01D2321B4668A6F34204D0867EB90E0EB1CA230D603D39E`
  - `data/db/client_db.dat`: `0B5368A1D43CB591ABF2922141FCAC10F516B31D6B17278FFEA5F33022DE2DF9`
  - `data/db/lang_db.dat`: `52B055A0A8D984678ECBCF99CE7C016999E9EEF00847F64EF2990AC21A99CAEC`

## v0.2.0-beta.3 (Experimental / Pre-release — 4-Round Eurocups Qualifying & 55/55 Nations, WC-48 Live Qualifiers & Confederation Draw, Euro-24 Qualifying Play-off & Calendar Fix, Clickable National Team Staff) — pre-release

> **Experimental Pre-release (Plug-and-Play All-in-One + lightweight Update):** Start a **New Game** for all fixes (especially clickable national team staff from DB load and Season 1 Eurocups qualifying/draws). Bundles the stable 64-bit **DX11 3D Match Viewer (`F10`)**; the experimental Godot 3D Viewer is in separate development and is **not** included in this release. Stable `Beta 0.1.33` remains `Latest` for classic formats.

- **1. European Competitions Qualifying (`UCL 1301394`, `UEL 1301396`, `UECL 1301398` — `modern_uefa36_mod.h`, `modern_uecl36_mod.h`, `modern_formats_common.h`):**
  - **4 qualifying rounds (`Q1 → Q2 → Q3 → PO`) across all 3 tournaments:** upgraded UEL (`52` entrants → `12` PO winners) and UECL (`112` entrants → `20` PO winners) from 3 rounds to full 4-round ladders (`0x95/0x96/0x97/0x15`), matching UCL (`58` entrants → `7` PO winners) with calibrated 4-round prize tables (`euro_prize_uel_qual_gbp`, `euro_prize_uecl_qual_gbp`).
  - **Fixed broken seeding & entry rounds:** Top-15 associations never drop into `Q1`; Top-5 nations are strictly capped at `1` UECL PO entrant; live UEFA 5-year coefficient round seeding (`0x00B66AB0`) and same-nation draw avoidance (`draw_flags = 0x400A`) enforced across all 3 tournaments (`UEL::vt[69] = 0x011233D0`, `UEL::slot115`, `UECL::slot115`).
  - **All 55/55 UEFA associations represented:** fixed `EUR_SEEDING` rank reader (`es+0x48` / `es+0x50`) + full 55-nation table; strict Liechtenstein (`778`) enforcement (`0 UCL / 0 UEL / 1 UECL Q2`); cross-competition `UefaQualSeasonRegistry` guarantees `0` duplicate club overlaps across UCL / UEL / UECL.
  - **Exact non-snapped qualifying & league-phase dates (`arg5 = 0`, `arg6 = 0`):** eliminates weekday-snap bunching (`UCL Q1 Jul 9 → PO Aug 27`, `UEL MD1 Sep 26`, etc.).
- **2. FIFA World Cup 48 (`1301385` — `modern_wc48_mod.h`):**
  - **Real World Cup Qualifiers + fixed FIFA ranking fallback:** corrected WCQ competition UIDs (`100100..100105`: `OFC=100100, NAM=100101, ASI=100102, SAM=100103, AFR=100104, EUR=100105`), added live WCQ standings scanner (`wc48_collect_live_wcq_standings`) BEFORE FIFA ranking fallback, and fixed FIFA score offsets (`NATION+0x11E` FIFA pts, `TEAM+0x6C`, `NATION+0xFC` — removing garbage `+0x54`).
  - **True 4-Pot Confederation-Balanced 12×4 Draw (`wc48_draw_groups_12x4_pure`):** enforces `UEFA <= 2` and all other confederations `<= 1` per group (`0` violations), flattened row-major (`pots = nullptr`, `gss[0x0A] = 0x0200u`) matching vanilla `WC_WORLD_CUP::pick_teams`.
  - **Fixed Tournament Calendar Chronology (`arg5 = 0`, `arg6 = 0`):** exact spacing (`GS Jun 11–27`, `R32 Jun 28`, `R16 Jul 4`, `QF Jul 9`, `SF Jul 14`, `3rd Place Jul 18`, `Final Jul 19`, minimum 4-day gap, `SF < 3rd < Final` strictly preserved).
- **3. UEFA Euro 24 (`1301388` & Qualifying `100109` — `modern_euro24_mod.h`, `modern_youth_mod.h`):**
  - **Fixed inverted Play-off (`Pl`) badge in Euro Qualifying:** cleared stale `lss[0x12]` slot, enabled best-placed qualification routing (`gss[0x0A] |= 0x0200u`, `VA_MF_GS_ADD_BEST_PLACED`), and explicitly synced `row[+0x46]` fate bytes (`euro24_sync_qual_fate_byte_pure`) so ONLY genuine play-off entrants display `Pl`.
  - **Fixed Euro-24 Finals & Euro U-21 KO Calendar (`arg5 = 0`, `arg6 = 0`):** eliminates weekday-snap compression (`R16 Jun 29 → QF Jul 5 → SF Jul 9 → Final Jul 14`, `9` days `QF → Final`, `4–5` days rest between group matches).
- **4. Clickable National Team Staff (`comp_integrity_mod.h`, `[CompAudit] keep_nt_staff=1`):**
  - **Root cause (binary-verified):** `DATABASE::prune_unused_people` (`0x00A0541D`) pruned active national team staff (coaches, scouts, physios, youth managers such as Dino Ziska / Nikola Jerkan across ~230 nations) whenever `DATABASE::must_keep_person (0x009E5A90)` returned `0`, leaving grey/unclickable placeholder rows on national team staff screens.
  - **Fix:** added VEH-guarded hook on `DATABASE::must_keep_person (0x009E5A90)` checking verified `PERSON` vtable `[+0xE0]` (`0x00A46F00` `get_nt_team`) and `[+0xE4]` (`0x00A46F10` `get_nt_job`) to preserve every active national team staff member (`nt_team != nullptr && nt_job > 0`). Toggleable via `[CompAudit] keep_nt_staff=0` or env `FM2006_NO_KEEP_NT_STAFF=1`.
- **Diagnostics & Verification:**
  - Added compact `[V02_BETA3_FORMATS_AUDIT]` and `[NT_STAFF_AUDIT]` diagnostic blocks to `season_audit.log`.
  - Added Regression **Test #57** (`fm2006_test_v79_v020_beta3_fixes`) — **`57/57` automated x86 tests PASS**, **`30/30` DB diagnostics PASS (`0 UID drift`)**, **`14/14` live binary hook signatures PASS**, **`0` non-comment `%P`**, **`0` `.dat`/`.exe` edits**.

## v0.3.0-beta.3 (Experimental / Pre-release — Living World, 2024/25 UEFA Qualifying & Zero-Deadlock Swiss Solver, WC-48/Euro-24 & Clickable NT Staff, HD 2D++ Yard×10 Geometry & DB Polish — HD 2D++ Only) — pre-release

> **Plug-and-Play All-in-One Package (`FM2006_2024_25_v0.3.0-beta.3.zip`):** Cumulative major update over `v0.2.0-beta.2`. **3D Match Viewer is intentionally compiled out (`FM2006_NO_3D_BUILD=1`) and removed from this release** for maximum stability, zero overhead, and focus on the **HD 2D++ (`F9`)** broadcast renderer. Start a **New Game** for all database, qualifying, Living World, and clickable national team staff fixes. Stable `Beta 0.1.33` remains `Latest` for classic 2006 formats.

### 1. Living World — Unplayable Leagues, Cups & Club Honours (`[InactiveLeagueSim]`, Module 32)
- **Realistic Simulation of Inactive Domestic Competitions (`inactive_league_sim_mod.h`):**
  - Runs at June 15 season rollover strictly BEFORE `EUR_SEEDING::alloc_ucl` / `UCL-36 / UEL-36 / UECL-36` draws (`< 10 ms/season`, benchmarked at **`17.96 ms` for 100 full seasons**).
  - Honestly simulates unplayable **Domestic Top Divisions** (double round-robin with matchday form momentum), **Main National Cups**, **Active League Cups**, and **Active Domestic Super Cups** (Golden Double no-self-match rule → League Runner-Up).
  - **Strict Safety Guards:** NEVER touches active playable leagues (`vt[+0xF4] == 0x005598D0`), NEVER duplicates `COMP_HISTORY` for `current_year`, and NEVER resurrects abolished/historical/lower/reserve cups (`DFB-Ligapokal 109135`, `Coupe de la Ligue 1301408`, Austrian/Danish/Hungarian/Greek/Irish/Slovak/Korean Super Cups & League Cups, USSR `583`, etc.).
- **Native Competition Past Winners & Club Honours (Trophies) Persistence:**
  - Writes winners via native `COMP_HISTORY_MGR::record_history (0x00AF9D90)` — updating BOTH Competition Past Winners AND Club Honours with 100% native `.fm` save/load persistence.
- **Eurocup Sync, Calibrated Upsets, Spring–Autumn & Multi-Season Evolution:**
  - Writes exact finishing positions (`1..N`) to `TEAM+0x60` (`last_pos`) and prioritizes simulated inactive Main Cup winners in Eurocup allocation.
  - Honest `TeamPower` (70% squad [50% Top-11 + best GK + 20% bench 12..18, smooth grey-squad fallback] + 15% rep/facilities + 15% manager/U23 PA/finances).
  - Calibrated upset rates: **`4%`** non-Top-4 league champions (20-team reference; `22.9%` live Main Cup across 750 cup-seasons, `29%` League Cup), **Spring–Autumn** calendar year handling (`record_yr = june_year - 1` for all **12/12 UEFA Spring–Autumn leagues**: SWE, NOR, FIN, IRL, ISL, LVA, LTU, EST, KAZ, FRO, BLR, GEO), European Hangover, Consolidation (`+1` max 1/3yr, cap `18`), and 30-season anti-inflation within `±2%`.

### 2. 2024/25 UEFA Qualifying Ladders, Drop-Down Cascade, UCL LP / UEL Thursday Fixes & Zero-Deadlock Swiss Solver
- **Authentic 4/4/4 UEFA Qualifying (`Q1 → Q2 → Q3 → PO`) & Exact Weekdays:**
  - `UCL (1301394)`: `29` direct + `52` qual → `7` PO winners, `dow=3` Tue/Wed (`0` Mondays), guaranteed 36-club **League Phase** creation (`UCL::vt[69]` exact 52-slot hook, `0` trailing `0xFF` entries).
  - `UEL (1301396)`: `13` direct + `52` qual → `12` PO winners + `11` UCL drop-downs, `dow=5` strictly Thursday (`0` September qual rounds; all `MD1–MD8` strictly Thursdays with `>=7`-day spacing via fixed `LS_BUILDER::add_match_date 0x00B0F650`).
  - `UECL (1301398)`: `150` qual → `24` PO winners + **strictly ONLY `12` UEL PO losers** (`dow=5` strictly Thursday across Q1–PO and `MD1–MD6`, `0` Sundays, `5` Top-5 ×1 strictly in PO, `<=2`/small nation in Q1).
- **Live Drop-Down Cascade, Path-Separated Seeded Draw & Geopolitical Separation:**
  - Live drop-downs across all 4 rounds (`UCL Q1l→UECL Q2/Q3 CP`, `UCL Q2l→UEL Q3`, `UCL Q3 CPl→UEL PO`, `UCL Q3 LPl + UCL POl→UEL LP`, `UEL Q1l/Q2l/Q3l→UECL Q2/Q3/PO`, `UEL POl→UECL LP`), Champions Path vs League/Main Path separation, live 5-year coefficient seeding (`0x00B66AB0`), `0` same-nation ties, `0` cross-tier overlaps, and all **6 UEFA geopolitical exclusions** (`UKR↔RUS`, `UKR↔BLR`, `ARM↔AZE`, `ESP↔GIB`, `SRB↔KOS`, `BIH↔KOS`) enforced in Q1–PO and Swiss League Phase (`4×9` pots for UCL/UEL, `6×6` pots for UECL).
- **Russian UEFA Suspension Toggle:** `[ModernFormats] SuspendRussianClubsUEFA=1` (default `1`, 54 active UEFA associations with shifted Access List; set `0` to include Russia by coefficient). Strict Liechtenstein rule (`0 UCL / 0 UEL / 1 UECL`).
- **P0 Zero-Deadlock Swiss Solver Upgrade (`modern_uefa36_mod.h`):**
  - Eliminated a rare ~2–3% `swiss_color_matchdays` Kempe-loop failure caught during 15-season multi-seed testing (`seed=777777`, `2027/28`, UEL).
  - Upgraded with intra-pot-first edge coloring, 32-step fan-eviction repair, conflict-targeted 2-opt swaps, multi-graph coloring + 2-opt graph repair, and a mathematically guaranteed $K_{36}$ 1-factorization + Hierholzer Eulerian orientation fallback (`4H+4A` / `3H+3A`).
  - **Stress-tested across `5,000` dense worst-case draws (`3,000 × 4×9` + `2,000 × 6×6`):** **`0 / 5,000` failures**, worst-case latency `38.28 ms` (`4×9`) / `24.33 ms` (`6×6`).

### 3. FIFA World Cup 48, UEFA Euro 24 & Clickable National Team Staff
- **FIFA World Cup 48 (`1301385`, `modern_wc48_mod.h`):** fixed live WCQ competition UIDs (`100100..100105`), live WCQ standings scanner BEFORE FIFA ranking fallback, fixed FIFA score offsets, 4-pot confederation-balanced `12×4` group draw (`UEFA<=2`, others `<=1`, `0` violations), and exact non-snapped tournament chronology (`GS Jun 11–27 → R32 Jun 28 → R16 Jul 4 → QF Jul 9 → SF Jul 14 → 3rd Jul 18 → Final Jul 19`, `>=4d` rest).
- **UEFA Euro 24 (`1301388` & Qualifying `100109`, `modern_euro24_mod.h`):** fixed inverted Play-off (`Pl`) badge in Euro Qualifying and exact non-snapped calendars for Euro-24 Finals (`QF Jul 5 → SF Jul 9 → Final Jul 14`) & Euro U-21 KO.
- **Clickable National Team Staff (`comp_integrity_mod.h`, `[CompAudit] keep_nt_staff=1`):** VEH-guarded hook on `DATABASE::must_keep_person (0x009E5A90)` preserves active national team coaches, scouts, physios, and youth managers across all ~230 nations so staff rows are no longer pruned into grey unclickable entries.

### 4. HD 2D++ (`F9`) Geometry Fixes & NO-3D Clean Build (0% Match Engine Changes)
- **3D Match Viewer Compiled Out (`FM2006_NO_3D_BUILD=1`):** zero 3D binaries (`fm2006_3d_viewer*.exe`, `fm3d_godot/`, `player_appearance.bin`), zero `F10`/WndProc 3D hooks, zero Shared Memory overhead — clean, fast **HD 2D++ (`F9`)** with **30 iconic real stadiums + 50 regional stadium variations across 12 geographic regions**.
- **Exact FM 2006 Native Yard×10 Penalty Box (`hd2d_overlay_mod.h`):** replaced legacy meter×10 constants (`165/201.6/55/91.6/110/91.5/36.6`) with binary-verified Imperial Yard×10 constants (`180/220/60/100/120/100/40`) across all stadium sizes (`0.0000 px` projection error) — eliminates the 1.5-yard box mismatch where goalkeepers appeared to handle outside the box.
- **Corner Taker Visibility & Goal Net Containment:** restricted dugout detection strictly to midfield `wy ∈ [0.18..0.82]` with `±80` run-off margin so corner takers never vanish on any of the 4 corners; synced goal net cavity and visually clamps low goal-scored balls inside the net mesh (Z-under) while leaving wide and over-crossbar shots completely unclamped (Z-over).

### 5. Database & League Pyramid Polish (`0 UID drift`, `25/25` `fm2006_diag.py` PASS)
- **Fixed `"Double Marseille"` & `0` Duplicate Club Names:** corrected `fm2024_modern_names.lnc` (`865 → Olympique Lyonnais`, `866 → Olympique de Marseille`) and eliminated all remaining same-nation non-extinct duplicate club names worldwide.
- **Season 1 Actual 2023/24 Standings:** updated `last_pos` & `cc_rid` across **359 clubs in Top-23 European D1 leagues** (incl. Hungary `Ferencváros=1, Paks=2, Debreceni=5`), cleared stale `last_pos` on all 14 relegated D2 clubs, and enforced strict D1 / verified domestic cup-winner eligibility in UEL/UECL.
- **Authentic Netherlands D2 (`uid=30`, 20 teams):** restored **`Jong Ajax`, `Jong PSV`, `Jong AZ`, `Jong FC Utrecht`** (linked in `[BTeams]`, 19–20 real U22 players incl. 2 GKs each, `0 B` `people_db.dat` delta) and marked defunct **`AGOVV Apeldoorn (100936)`** extinct.
- **Serbia D2 Fix (`world_leagues_data.h`):** replaced inactive `0`-team `5745020` with active 16-team **`5776050` (`Prva liga Srbija`)** (`zero_team_wl_leagues = 0`).

### 6. Verification
- **`64/64` automated x86 DLL tests PASS** (`run_x86_tests.exe`, explicitly verifying 3D is compiled out & HD 2D++ renders cleanly)
- **`5,000 / 5,000` dense Swiss stress cases PASS** (`0` failures across `4×9` and `6×6`)
- **`15` seasons multi-seed Reference CMD Harness (`3 seeds × 5 seasons`, `7/7` negative detectors, byte-identical determinism):** **`0` CRITICAL bugs**, `1,397/1,397` DB competition coverage
- **`25/25` `fm2006_diag.py` DB integrity tables PASS (`0 UID drift`)**

## v0.2.0-beta.2 (Hotfix — Active Playable League Clubs in UCL/UEL/UECL-36 & VAR/BTeams/DynRep Active-Comp Fix) — pre-release

> **Drop-in Hotfix over `v0.2.0-beta.1`:** extract `FM2006_2024_25_v0.2.0-beta.2_Hotfix.zip` (~700 KB) over your `FM2006sg` folder (replaces `fm2006_speedup.dll` only; `0` `.dat`/`.exe`/`.ini` changes). Recommended to start a **New Game** if your save has already passed the August 2024 European draws.

- **Fixed active playable league clubs vanishing from UCL-36, UEL-36, and UECL-36 (`modern_uefa36_mod.h`):**
  - **Root cause (binary-verified on FM 2006 `6.0.2f72973`):** inactive leagues (base `COMP`, `sizeof 0x80`, `vtable[+0xF4] = 0x005598D0`) store their 0-based division level at `[comp + 0x74]`. Active playable leagues selected on New Game (`COMP_ACTIVE`, `vtable[+0xF4] = 0x00ACEBD0`) initialize `[comp + 0x74] = 0xFF` in `COMP::init (0x00A8B27A)`, never overwrite `+0x74` in `COMP::copy_from (0x00A8C360)`, and store the real division level (`0 = D1, 1 = D2, ...`) at **`[comp + 0xB8]`** (`0x00ACF531`).
  - Reading raw `cur_div[0x74]` inside `uefa_extract_live_eligibility()` caused every club from every selected playable nation (e.g. England Premier League, Spain, Italy, Germany, France, Ukraine, etc.) to evaluate as `div_level = 0xFF` and get dropped from `UCL36_ALLOC_MODERN` (`direct=27` instead of `29`), `UEFA36_SELECT`, `UEL36_SLOT115`, and `UECL36_STAGE0`.
  - **Fix:** added universal OOB-safe `fm_read_comp_div_level_0based()` dispatching on `vtable[+0xF4]` (`0x00ACEBD0 → [+0xB8]`, `0x005598D0 → [+0x74]`, zero OOB reads on `0x80`-byte inactive comps) and `uefa_resolve_team_div_level_live()` checking `[TEAM + 0x54]` (current div) → `[TEAM + 0x58]` (rollover next div) → `[TEAM + 0x5C]` (last div).
- **Fixed 4 sibling active-league division-level readers across the DLL:**
  - `var_mod.h`: `var_read_comp_from_mi_inner` now resolves active playable `srv_comp` via `fm_read_comp_div_level_0based` so VAR tier gating reads true `D1/D2` level on active leagues instead of `0xFF`.
  - `bteams_global_mod.h`: `bteams_read_comp_level_0based` now uses `fm_read_comp_div_level_0based` (100% OOB-safe on inactive cups).
  - `dynamic_league_rep.h`: `dynrep_find_top_domestic_comp` now detects active stock D1 leagues.
  - `world_leagues_mod.h`: `stale_club_audit` / `balanced_releg` division buckets now read true active league level.
- **Verification:** added Regression **Test #56** (`fm2006_test_v78_active_league_euro_clubs`, including `PAGE_NOACCESS` guard-page OOB test + full UCL/UEL/UECL-36 active-England allocation test: `UCL_dir=29`, active ENG `UCL=4 UEL=2 UECL=1`, `0` Reserves/D2 leaks) — **`56/56` x86 unit tests PASS**, `0` non-comment `%P`, `0` `.dat`/`.exe` changes (`0 UID drift`).

## v0.2.0-beta.1 (Experimental / Pre-release — Modern Formats: UCL/UEL/UECL-36, WC-48, Euro-24, Multi-Host, VAR v2 & Stability Fixes) — pre-release

> **Experimental Pre-release:** Stable `Beta 0.1.33` remains available for classic FM 2006 tournament formats. Starting a **New Game** is required for all new tournament formats. Bundles the stable DX11 3D Match Viewer (`F10`); the experimental Godot 3D Viewer is developed separately and will release later.

### Modern Tournament Formats (Out of the Box, 0 New C++ Classes, 0 `.exe`/`.dat` Format Breaks)
- **UEFA Champions League (36 teams, 8-match Swiss League Phase):** 6-pot Eulerian-oriented Swiss schedule (`0` same-nation clashes, `<=2` foreign opponents per nation, exact `4H + 4A`), Top 8 direct to R16, places 9–24 two-legged knockout play-offs → R16.
- **UEFA Europa League (36 teams, 8-match Swiss League Phase):** full qualifying rounds + 36-team 8-MD League Phase + Top 8 direct / 9–24 play-offs → R16.
- **UEFA Conference League (`UEFA Conference League`, 36 teams, 6-match Swiss League Phase):** full 3rd-tier European competition on `EUR_INTERTOTO_CUP (1301398)` with original English competition name preserved, qualifying rounds + 36-team 6-MD League Phase (`3H + 3A`) + Top 8 direct / 9–24 play-offs → R16.
- **Modern 3-Tier European Linkage & Access List:** qualification-only drop-downs (`UCL → UEL → UECL`), **zero** League Phase drop-downs, 55-association UEFA coefficient quotas & seeding, 2 European Performance Spots (EPS), strict Liechtenstein rule (`0 UCL / 0 UEL / 1 UECL`), calibrated `[EuroPrizes]` & TV pool (`UCL > UEL > UECL`), and persistent competition history (`MF_COMP_HISTORY`).
- **FIFA World Cup (48 teams):** 12 groups of 4 + 8 best 3rd-placed teams + Round of 32 knockout bracket (`495/495` rematch-free R32 combinations verified).
- **UEFA Euro (24 teams):** 6 groups of 4 + 4 best 3rd-placed teams + Round of 16 knockout bracket (`15/15` official UEFA R16 combinations verified).
- **Multi-Host Support (2–3+ host nations):** automatic host qualification for co-hosts (e.g. WC 2026, Euro 2028, WC 2030), venue/match distribution across host stadiums, and clean rollover into future cycles.
- **VAR v2 (`[VAR]`, Module 24):** broadcast-style VAR checks & verdicts in live matches (including IFAB 2nd-yellow protocol from `2026-07-01`) with 0% impact on match determinism; skip via `Enter` or LMB on banner.
- **Global B-Teams (`[BTeams]`, Module 29), 30 Iconic HD 2D++ Stadiums (`F9`), and 2024/25 FIFA World Rankings (`[FifaRanking]`, Module 31).**

### Stability, Holiday Testing & Key Fixes
- **Holiday-tested up to 2030** across multiple complete seasons of UCL-36, UEL-36, UECL-36, UEFA Euro U-21, Euro-24, and WC-48 with **0 `VEH_GUARDED` faults** and steady memory (`~580–615 MB`).
- **Fixed UEFA Euro U-21 (`150783`) qualification & knockout stages:** prevented vanilla `COMP_YOUTH_FILL` from truncating 16-team U-21 fields down to 8, and deferred 8-team QF → SF → Final bracket attachment cleanly to `slot[72]`.
- **Fixed `.cmt` RAM-disk & persistent-mmap ABA aliasing (`perf_speedup_mod.h`):** added ~3 ns backward-comparing `FM_STRING` content verification (`perf_fm_wstr_equals_lower`) to Fast-Path A so in-place/recycled `StringData*` buffers (`fixtures_2025` → `fixtures_2026`, `transfers_2027` → `transfers_2028`) can never alias across year rollovers.
- **Fixed vanilla Sports Interactive 2006 crash (`Guard F`, `CLUB_FINANCE_BASE::calc_wage_budget` at `0x008ABFA2`):** vanilla FM 2006 dereferenced a `NULL` domestic division pointer (`[esp+0x10]+0x70`) during July 1 transfers for clubs with a continental competition but no domestic league (e.g. Liechtenstein / relegated clubs); fixed cleanly via a 34-byte RAM PIC stub in `g_tramp_page` (0 `.exe`/`.dat` edits).
- **Fixed `UECL::setup_stages` (`0x00B66260`) hook & `CLUB`/`NATION` name offsets:** migrated `UECL::setup_stages` from inline hook to clean vtable `slot[69]` (`0x01122E60`) and fixed all `CLUB`/`NATION` string reads to verified `+0x20/+0x30`.
- **Verification:** **`55/55` automated x86 tests PASS** (`run_x86_tests.exe`), **`30/30` database integrity checks PASS** (`fm2006_diag.py`, `0 UID drift`).

## Beta 0.1.33 (DLL v62 — Russia June 2024 & Eurocups, UEFA 323 Clubs, Economy/FinanceSync, Universal ×2.80 Currency Scaling & HD 2D++ 50 Stadiums) — current

Summary of all stable builds since Beta 0.1.31 (DLL v50 → v62). **Upgrading from Beta 0.1.31 requires starting a New Game** to receive all database updates (UEFA 323-club coefficients, recalibrated wages/budgets, Russia `n184` cleanup, 18,441 repaired player positions, Ukraine Druha Liha & FC Druzhba Myrivka).

### Russia Start Date, Eurocups & Season 2+ Rollover (DLL v60–v61)
- **Fixed Russia New Game start date & missing UCL/UEL/Intertoto (`russia_pyramid.h`, patches `#19–#21`, 21 total):**
  - Patched `RUS_TR_setup_windows (0x00BAB0F0)` close-season (`Dec 17 → Mar 17` ⇒ **`Jun 20 → Jul 7`**, matching Ukraine's autumn–spring structure) and modern transfer windows (`Jan 25 → Feb 22`, `Jun 25 → Sep 12`).
  - **Before:** New Game offered legacy `Russia (February 2024)` / `February 2025`, halting 4 months before `Jun 15, 2024` (`EUR_SEEDING::init`) and causing `UEFA=0` (no UCL/UEL/Intertoto/Super Cup) and `RPL/FNL rds=0 fix=0`.
  - **After:** New Game offers **`Russia (June 2024)`** (starts `Jun 27, 2024 >= Jun 15`), cleanly creating UCL, UEL, Intertoto, Super Cup, RPL (16), and FNL (18) from Season 1; starting in February via another spring–autumn nation also keeps Russia synchronized in `2024/25`.
- **Season 2+ Rollover & Save Load Parity (v60):** fixed `May 24 Sat → May 31 Sun` season-end conflict in RPL/FNL, disabled legacy June 5 `RUS_CUP` reset (`0x00BAABEB`), replaced empty zone `130493` with active `8055759` (Ural/Volga), added `rus_refresh_flags()` on Save Load (`RGM_load`), and fixed `world_leagues_data.h` (`d2_cnt: 22 → 18`).
- **Global DB Cleanup (v60):** removed **11,336 → 0** foreign `Regional Divisions` (`n184`) leaked from the cloned template and cleared leaked nicknames on 12,253 clubs; assigned accurate Russian Second Division zones to **139** clubs; restored natural positions (`20`) for **18,441 → 0** players globally with `max(pos15) < 10` (strictly in-place, `0 UID drift`).

### UEFA 5-Year Club Coefficients — Variant A (DLL v61)
- Cleared all **380** obsolete 2000–2005 `+0x190` club coefficient records in `server_db.dat` (`211` removed, `169` overwritten).
- Wrote official **2019/20–2023/24** 5-year UEFA club coefficients for **323 European clubs across all 55/55 UEFA nations** directly into `server_db.dat` (`CLUB + 0x190`, preserving FM 2006's `0.33 × nation_a3` floor and `0 UID/RID drift`): Man City `148.000`, Bayern `144.000`, Real Madrid `136.000`, PSG `116.000`, Liverpool `114.000`, Chelsea `101.734`, AS Roma `101.000`, Inter `101.000`, Dortmund `97.000`, RB Leipzig `97.000`, Shakhtar `63.000`, Aston Villa `45.686`, Zenit `30.666`, Dynamo Kyiv `26.500`.
- Synchronized `uefa_club_coeffs_2024.h` (`323` entries) as a safe `was_null == true` fallback on `0x00A28B90` so New Game, Load Game, and Season 2+ native recalculation (`0x00B63AA0` / `0x00A96270` / `0x00A96390`) work natively without overwriting progress.

### Economy Calibration, `FinanceSync` & Universal `×2.80` Currency Scaling (DLL v61–v62)
- **Universal Currency Inflation Scaling (`currency_scale_mod.h`, Module 23 `[CurrencyScale]`):**
  - Scales all **53** UI currencies uniformly — including base **GBP**, **EUR**, **USD**, **RUB**, **PLN**, **JPY** — by **`×2.80`** (`GBP 1.00 → 2.80`, `EUR 1.45 → 4.06`, `USD 1.93 → 5.404`) via VEH-guarded hooks on `CASH::set_currency (0x00C6BA10)` and `CURRENCY_RECORD::sync_to_cash (0x00AAEAB0)` without mutating `g_currencies[53]` (zero double-scaling risk) and keeping `unit_step` clean for `+/-` arrows.
  - Hook on `CASH::set_from_display_amount (0x00C6C750)` upgrades reverse input (transfer offers, contract wages, budget sliders) to nearest-integer rounding (`llround`) with `INT32_MIN..INT32_MAX` saturation.
  - Preserves exact `M / M = 1.000` invariance across all 229 internal `CASH::convert_between_currencies (0x00C6CA00)` calls (UEFA CHF prize money, MLS USD cap).
  - Top valuations on screen: **Haaland `~€42M → ~€118M` (`~£81M` / `~$157M`)**.
- **Targeted Club Finance Repair & Recalibration (strictly in-place `0 B` delta, `0 UID drift`):**
  - Fixed **1,868** anomalous clubs (`bal == 1`: `1,490 → 0` incl. Aston Villa, Nottingham Forest, Bournemouth, Burnley, Luton; `bal == 0` waged: `48 → 0`; `ann_wage / bal > 2×`: `326 → 0`; extreme overdrafts `< -£15M`: `2 → 0`).
  - Recalibrated **53,405** player + **14,760** staff contracts (`0.56×` internal + smooth outlier compression above `£95k/wk` internal) and **12,714** club balances/budgets (`0.50×` balance capped `£120M` int, `0.48×` TB with realistic tier ceilings):
    - Displayed superstar wages: **`€270k–€320k/wk`** (Haaland `€271k`, Real Madrid `€318k`, Bayern `€288k`), single peaks capped **`< €600k/wk`** (Mbappé `€508k`, Saudi top-3 `€565k`), mid-table top-league medians **`€40k–€80k/wk`** (Villa `€80k`, Palace `€48k`, Brighton `€44k`, Forest `€40k`).
    - Displayed transfer budgets: giants **`€52M–€170M`** (Man City `€152M`, Liverpool `€127M`, Real Madrid `€120M`, Arsenal `€104M`, PSG `€80M`, Bayern `€70M`, Chelsea `€57M`, Man Utd `€52M`), mid-table **`€10M–€40M`** (Aston Villa `€40M`, Forest `€29M`, Shakhtar `€23.4M`, Schalke `-€3.1M` / `€0` TB).
- **Division-Aware `[FinanceSync]` (Module 22, `finance_sync_mod.h`):** hooks `CLUB_FINANCE::process_monthly_update (0x00A84C00)` and `calc_wage_budget (0x00A7C3D0)` using live senior division `COMP*`, crediting via native `add_merchandising_income (0x00A7CA20)` with wealth-saturation ceiling (`£75M → £175M` internal = `€305M → €710M` displayed). 4-season worst-case stress simulation (zero UCL/player sales): **`0 / 24` insolvencies**.

### HD 2D++ Broadcast Renderer Overhaul & 50 Regional Stadiums (DLL v59–v60)
- Broadcast-grade Direct2D overhaul (`hd2d_overlay_mod.h`): soft mowed turf stripes, 5 mow patterns, 4 pitch quality grades, trapezoidal perspective goals with diamond mesh & ball-impact net wave, dark perimeter surround, aligned dugouts/benches/medics, clustered home & away fan blocks, and club banners.
- Expanded from 20 archetypes to **50 deterministic stadium variations (`0..49`) across 12 geographic/architectural regions** (GPS-driven via `STADIUM → CITY`, including dedicated Galicia/Carpathians, British Isles, DACH/Alpine, Mediterranean, Balkans, Eastern Europe, Nordic, Western Europe, South America, East Asia, MENA/Arid, Americas) and **4** club reputation tiers — **50/50** reachable across all 31,500 DB stadiums, 100% baked into `static_bg_bmp` (**`~1.34 ms/frame`**, `0` steady rebuilds, `0` COM leaks).
- Updated vanilla 2D broadcast goal net assets (`data/graphics/pitch/nets/`).

### Ukraine Druha Liha, Feedback Fixes & Engine Speedups (DLL v51–v58)
- **Ukraine Druha Liha (`ukraine_pyramid.h`, v55–v58):** restored active Group A & Group B (`2 × 10` teams, 18 rounds / 90 matches per group) with balanced multi-tier amateur promotion lottery (`190`-club pool) and **FC Druzhba Myrivka (`UID 1900020514`)** founding year (`1961`) + authentic crests.
- **Community Beta Feedback Fixes (Stage 2):** restored real 15 positions + 54 attributes for 3,408 players and filled 9,113 synthetic D5/D6/UKR D3 profiles; relinked 281 clubs to real stadiums (`0` foreign ALPI Arena); fixed 29,022 PPMs (`0` invalid/mutex); updated 2024 competition winners history (65 rows) and 141 2024/25 division placements across 13 nations.
- **L3 AI & I/O Speedups (v51–v58):** 15-byte in-place position getters, devirtualized `plays_position`/`can_sign_nation_rules`, O(1) string-pool & symbol-map shadow indexes, SSE2 2D blit kernels, `.cmt` read/write RAM-disk (`550×–15,800×` faster), and flat L3 AI transfer & staff bucket indexes (`3.7×–8.5×` faster, `87–92%` L3 skip rate).
- **Verification:** **`39/39` x86 unit tests PASS**, **`30/30` DB diagnostics PASS**, **`0 UID drift`**, **`0` `%P` asm modifiers**.

### New Settings Reference (`fm2006_speedup.ini`, Beta 0.1.33)

| Section | Key | Default | Meaning |
|---|---|---|---|
| `[CurrencyScale]` | `enabled` | `1` | `0` disables Module 23 universal currency scaling (env: `FM2006_NO_CURRENCY_SCALE=1`) |
| `[CurrencyScale]` | `multiplier` | `2.80` | Display scale applied uniformly to all 53 currencies (incl. GBP, EUR, USD) |
| `[CurrencyScale]` | `round_input` | `1` | Nearest-integer rounding + `int32` saturation on reverse input (`0x00C6C750`) |
| `[FinanceSync]` | `enabled` | `1` | `0` disables Module 22 recurring broadcast/commercial & wage-budget sync (env: `FM2006_NO_FINANCE_SYNC=1`) |
| `[FinanceSync]` | `wealth_taper_start_m` | `75` | Internal GBP (£M) balance where monthly sync starts tapering (`€305M` displayed) |
| `[FinanceSync]` | `wealth_ceiling_m` | `175` | Internal GBP (£M) hard saturation ceiling (`€710M` displayed, `£0` credit above) |

## Beta 0.1.31 (DLL v50 + 64-bit 3D Match Viewer v49)

Summary of all builds since Beta 0.1.27. **Upgrading from Beta 0.1.27 requires starting a new game** (the database changed substantially). Upgrading from earlier Beta 0.1.31 builds (v44–v49) to v50 is 100% save-compatible.

### Standalone 64-bit DirectX 11 PBR 3D Match Viewer (v47–v49, Module 22 `[Match3D]`)
- **Full process isolation (`fm2006_3d_viewer.exe`):** all 3D rendering, shaders, animations and post-processing run in a separate 64-bit process synced pixel-for-pixel over FM 2006's match pitch via lock-free 32↔64-bit shared memory (`Local\FM2006_Match3D_Telemetry_v1`). Strictly lazy when toggled off (`F10` OFF = zero memory reads, zero overhead).
- **Live match hotkeys:** **`F10`** or **`Ctrl+F9`** toggles 3D ↔ 2D instantly (intercepts `WM_SYSKEYDOWN` so Windows never steals focus and FM 2006 stays on the match screen); **`C` / `F11`** cycles 4 cameras (*TV Broadcast*, *Tactical High*, *Behind Goal*, *Pitchside Dynamic*); **`F12`** cycles lighting (*Auto Real Time*, *Daylight*, *Golden Dusk*, *Night Floodlights*).
- **Real player anthropometry & appearance (v48):**
  - Reads binary-verified `MATCH_PLAYER → PERSON → ACTUAL_PLAYER` height (`160–205 cm`), weight (BMI girth scaling), real database UID and primary/second nationality (full 32-bit UIDs supporting Montenegro `68002127`, Kosovo `68002128`, Gibraltar `68002129`).
  - Ships with an offline facepack-scanned binary cache (`assets/player_appearance.bin`, **285,117 players**, loads in ~1.3 ms at startup with zero runtime image I/O) plus a deterministic multicultural demographic generator for regens.
- **32-bone GPU-skinned players & expressive biomechanics (v48–v49):**
  - 6 3D hairstyles (bald/buzz, short, medium, long/ponytail with dynamic movement sway, afro/curls, headband), goalkeeper gloves, winter long sleeves (`≤ 5 °C`) and high-contrast 00–99 varsity shirt/shorts numbers.
  - 14 animations (`IDLE`, `WALK`, `JOG`, `SPRINT`, `KICK`, `PASS`, `HEADER`, `CONTROL`, `THROW_IN`, `JOCKEY`, `TACKLE`, `GK_DIVE`, `PROTEST`, and 3 goal celebrations), organic turn banking, acceleration lean and live ball head-tracking.
  - **v49 gliding-legs fix:** smooth EMA velocity hold across duplicate 60 Hz GDI repaints in the DLL + viewer-side displacement fallback, shared gait clock across `WALK ↔ JOG ↔ SPRINT`, distance-driven stride cadence (eliminating foot-sliding) and amplified broadcast-legible leg/arm stride cycles.
- **Pause & highlight persistence (v49):** separated persistent user 3D preference (`g_match3d_user_pref`) from transient pitch visibility (`g_match3d_pitch_vis`), so pausing, opening tactics or transitioning between highlights suspends the overlay cleanly and auto-resumes 3D seamlessly when play returns.
- **PBR lighting, `2048×2048` mipmapped turf & organic stadium scenery (v47.1–v49):**
  - Linearized sRGB-to-Linear Cook-Torrance GGX PBR with 3-cascade shadow maps (`1536²` + 5-tap PCF), soft boot/ball contact AO, 4× MSAA HDR, depth SSAO, bloom, ACES filmic tonemapping and FXAA.
  - **v49 evening & wet-turf overhaul:** realistic golden-to-indigo **19:30 twilight**, uniform stadium floodlight rig (4 soft-falloff corner towers + 2 overhead stadium light banks + subtle player rim-light + backlit club adboards), `2048×2048` PBR pitch textures with hardware **GPU mipmaps**, dry `+32 °C` `0x0040` false-waterlogged fix, wet turf minimum roughness raised (`0.06 → 0.28`) and GGX specular clamp eliminating white glare blobs.
  - **4 stadium architectures** (*Classic British*, *Continental Olympic* with running track, *Modern Bowl Arena*, *Provincial Ground*) with real-attendance hardware-instanced animated crowds, live Verlet spring-mass 3D goal nets, wind-driven corner flags, safe club-branded adboards (`MATCHDAY`, `FAIR PLAY`, `RESPECT`, `FOOTBALL 2006`), and **organic surroundings** (multi-lobe broadleaf trees, 3-tier conifers and pitched-gable European cottages with glowing evening windows — zero cube trees/houses).
  - **1080p performance:** zero per-frame heap allocations in `render_frame()`, exterior scenery split out of CSM shadows, verified at **`2.79 ms/frame` (`359.1 FPS`)** @ `1920×1080` in Tier-3 night rain (`--demo-smoke`).

### Database (Beta 0.1.28 / DLL v30)
- New diagnostic tool `tools/fm2006_diag.py`: 25-table binary integrity check, UID/RID drift, economy, tactics, EU and staff audits. All database work keeps **0 UID drift**.
- EU/EEA membership updated to 2024 (47 → 43): Bulgaria, Romania and Croatia added; England, Scotland, Wales and Northern Ireland removed (Brexit).
- Duplicate/excess General Managers removed (14,512 → 0).
- Manager tactics diversified: 89% of managers now use a formation other than 4-4-2 (was 0.14%); all 11,628 active managers have non-zero tactical tendencies.
- 184,912 legacy veterans and ghosts retired (staff aged 70+, ghost players born 1988 or earlier); legendary managers born 1951 or earlier retire at runtime.
- No more zero attributes: 313,611 → 0 across all active players.
- +5,821 career-history rows; 2005/06 ghosts removed (e.g. Dynamo Kyiv players born ≤1988: 39 → 0).
- First calibration of micro-nations (e.g. San Marino 2050 → 900, Norway 5400 → 6350).

### UEFA 2024/25 and international qualifying (0.1.28 / v30)
- Official UEFA coefficients 2018–2024 (55 nations in the database, 104 clubs in the DLL) and the real 2024/25 European entrants (74 UCL / 117 UEL / 61 UECL).
- Euro 2028 qualifying fix (also AFCON 2026 and Asian Cup 2027): ghost teams are pruned in three layers; works for new games and existing saves.

### Russia (0.1.28 / v30)
- Premier League, FNL (22 → 18 clubs), Second League (5 zones), Super Cup and reserve/U19 competitions moved to an autumn–spring calendar (July → May with a winter break).

### Germany: Oberliga (D5) and Verbandsliga/Landesliga (D6) (0.1.29–0.1.31 / v31–v43)
- **D5 Oberliga playable:** 14 real groups, 245 clubs, competitions `1970000035–1970000039` (incl. the D6 pool), no new clubs. Promotion/relegation D4 ↔ D5 matches exactly (14 = 14).
- **D6 Verbandsliga/Landesliga playable:** 35 real groups, 594 clubs, competitions `1970000040–1970000075` (incl. a D7 pool). D5 ↔ D6 parity 35 = 35, three-level regional routing of clubs.
- Squads filled: every non-B club in D5 and D6 has at least 16 players (free agents and German amateur youth players).
- **Native two-legged relegation play-offs:** Bundesliga 16th vs 2. Bundesliga 3rd and 2. Bundesliga 16th vs 3. Liga 3rd (uses the game's own Allsvenskan play-off code; can be switched off with the environment variable `FM2006_NO_GER_PLAYOFFS`).
- Missing stage-0 tables and fixtures in all 14 Oberliga and 35 Verbandsliga/Landesliga groups fixed (v38).
- **Reserve (II) teams:** FM 2006 assumed a three-level pyramid and wrongly blocked promotion of II teams three or more levels below their first team; fixed while keeping the real DFB rules (no II team in the 2. Bundesliga, no promotion into the first team's level). Promoted/relegated II teams now go to their own region's group instead of all landing in the RL Südwest (v43).
- Competition logos for all German leagues D1–D6 (66/66, normal and small), included in the Core zip.

### Economy (0.1.29 / v31)
- 22 broken amateur club balances (£298M–£497M) fixed.
- Recalibrated: club balances ×0.75, transfer budgets 40% (max £100M), wages ×0.35 (max £700k/week). There is still a 6× margin below the 32-bit overflow and the big-5 clubs stay solvent for 5+ years.

### National teams (0.1.31 / v33)
- All 220 active nations (210 FIFA + 10 non-FIFA) calibrated to their 2024/25 strength; no ghost free agents in the 99 smallest nations.

### Crash & stability fixes (v34–v46)
- **New-game crash at `0x00A53816`** (use-after-free when the game prunes unused clubs): cleaned in `DATABASE::prune_unused_clubs` (`0x009FC9E8`) before the clubs are freed (v34).
- **Crash at `0x01113588`** when managers are appointed: dangling pointers in the manager-appointed news items cleared (v35).
- **Pre-season extinct-club crashes at `0x00637E8E` (`MATCH_TEAM::setup`) and `0x00635553` (`MATCH_PLAYER::setup_person`) (v44–v45):** 21 clubs dissolved after 2005 (e.g. Dublin City F.C., Kildare County, Merthyr Tydfil) were kept alive by stock minimum-division and cup rules (Ireland League Cup, Welsh Cup, Santa Catarina state championship) and entered matches with a `NULL` nation. Fixed across 7 points: dissolved clubs are filtered before retention/cup draws so live 2024 clubs fill the slots, and all 3 unchecked `TEAM::get_nation()` call sites in the Match Engine (`0x00637E89`, `0x0063538A`, `0x00635546`) safely fall back to the competition's nation (kill-switch: `FM2006_NO_EXTINCT_MATCH_GUARD=1`).
- **Crash at `RtlEnterCriticalSection(0x20)` via `FILE_STREAM::raw_fwrite @ 0x00C5F180` (v46):** hardened temporary `DATA_FILE` (`.cmt`) handling across 4 layers — automatic missing parent-directory creation, read-only clearing and transient Defender/NTFS sharing-lock retries in `_wfopen`; recovery of 0-byte/corrupt `.cmt` files and cleanup of leaked unopened `FILE_STREAM*` slots across all 16 `DATA_FILE<T>` call sites; and `NULL`/virtual-sentinel guards in `raw_fwrite`/`raw_fread` (kill-switch: `[Speedup] filestream_guard=0` or `FM2006_NO_FILESTREAM_GUARD=1`).

### Youth and Olympic competitions, names (v42, Module 21 `[CompAudit]`)
- Senior national teams no longer leak into the Euro U-19 and the Olympic Games, and host nations are no longer duplicated; youth teams are created in advance for UEFA and CONMEBOL.
- Outdated "Holders" lines are hidden for competitions that no longer exist (e.g. DFB-Ligapokal 2007, Coupe de la Ligue 2020, Confederations Cup 2017); past winners stay.
- 49 competition names corrected (`data\db\lnc\all\fm2024_v42_comp_real_names.lnc`); Russian nation names updated (Нидерланды, Эсватини).

### HD 2D++ match view (v39–v49, section `[HD2D]`)
- Hardware-accelerated 2D match view (Direct2D / DirectWrite) at 60/120/144 FPS with smooth movement, mowed pitch, ball height and shadow, and ball trail.
- Referees, linesmen, physios and benches drawn separately; optional surnames for all 22 players.
- Weather and temperature taken from the real fixture (no more summer snow), subtle grass tint, compact stadium occupancy & arena-scale indicator.
- **v49 upgrade:** full native 1:1 cached turf resolution (up to `2560×1600`) with 2-octave micro-grain grass blades, goalmouth & centre-spot wear, darkened stadium apron, technical dugouts, athletic shoulder silhouettes, directional facing markers and crisp halo outlines behind shirt numbers.
- **`F9`** during a match switches between HD 2D++ and the original 2D view.

### Speed (v32–v50, section `[Speedup]`)
- **DLL v50 Large-DB Second-Pass Speedup Suite (from live Large-DB `perf_profile.log` hotspots):**
  - **Fixed `mmap_fast_open` (`vopen`) 2-byte `wchar_t` alignment bug + O(1) pointer-tuple cache (`FILE_STREAM::open @ 0x00C5FFA0`):** FM 2006's internal string pool allocates `wchar_t*` buffers at 2-byte alignment, which previously caused 4-byte pointer validation to reject `pl_hist*.dat` opens (`vopen=0` across `94,188+` weekly opens). Fixed with 2-byte `perf_is_plausible_wptr` + an O(1) `(dir, name, ext, name_sd, ext_node)` CoW-guarded cache — **`187.28 ms → 0.75 ms` (`249.4×` faster** on 2,000 real `pl_hist_dt.dat` opens, eliminating `CreateFileW` / `_alloc_osfhnd` / `CloseHandle` / 4 KB buffer churn).
  - **Devirtualized `PERSON::get_club_contract` / `get_club` / `get_club_team` / `get_contract_for_team` / `get_league_contract` (`0x00A537E0/9A0/9D0/920/A10`, `[Speedup] fast_person_club=1`):** replaces 3–4 indirect virtual calls per contract across all 5 verified `CONTRACT` classes and `CLUB`/`NATION` with 1-cycle vtable compares (with exact virtual fallback for unknown subclasses) and directly indexes `club->teams.data[0]` (eliminating `TINY_ARRAY::get_at @ 0x0049A540`) — **`11.12 ms → 5.45 ms` (`2.04×` faster** on 500k calls).
  - **Full-coverage `PLAYER::get_attribute` (`0x00A3CB50`) for weighted attributes `0x19..0x30`, `0x4D`, `0x4E` (`[Speedup] fast_player_attr_weighted=1`):** precomputed bit-exact 192-byte LUTs matching `0x00A3D720` (`(2*raw + weight) * 0.1 + 0.5`) for both `ACTUAL_PLAYER` and `ACTUAL_PLAYER_AND_NON_PLAYER` without virtual-base calls or x87 `fnstsw`/`_ftol2` — **`1.72 ms → 0.63 ms` (`2.73×` vs SSE2 double / `>10×` vs x87)** across `1.42B+` New-Game calls.
  - **Frameless `TEAM::get_nation (0x00A18CE0)` hot path** (cold fallback/logging split into `noinline` helper) + non-volatile single-threaded telemetry counters across `3.5B+` hot calls.
  - Verified with **`23/23` x86 unit tests PASS**, **`13/13` x64 viewer tests PASS**, **`25/25` DB integrity checks PASS (0 UID drift)**.
- `mimalloc` memory allocator by default, plus a direct fast path for `new`/`free`.
- Faster database look-ups by ID, lock-free RTTI cast cache, faster file reading at start-up (persistent memory-mapped database files & zero-syscall `mmap_fast_open`), faster player attributes (`PLAYER::get_attribute` 256-entry + 192-entry LUTs), contract look-ups and string interning.
- Faster saving: compressed `.fm` saves use `zlib-ng` level 1.
- Start-up/new-game profiler and a weekly CPU hot-spot profiler (`perf_profile.log`).
- Every speed-up can be switched off individually in `fm2006_speedup.ini`.

### Interface
- Fixed the narrow black window on start-up (broken window size in the registry is repaired automatically).
- New main-menu branding for `fm2006_modern_wide`.

### Logs
- `season_audit.log` is no longer cut at 1,024 bytes; the yearly audit also runs on uncompressed saves.
- Dynamic league reputation: wrong 19-year gaps on non-international competitions fixed; UEFA ranks 53–55 no longer give undeserved promotions to Andorra or San Marino.

### Settings reference (`fm2006_speedup.ini`)
All new sections can be switched off without rebuilding anything; restart the game after editing.

| Section | Key | Default | Meaning |
|---|---|---|---|
| `[Memory]` | `allocator` | `mimalloc` | `windows` = the game's own memory allocator |
| `[Speedup]` | any key | `1` | `0` switches that speed-up off (incl. v50 `fast_player_attr_weighted`, `fast_person_club`, `mmap_fast_open`) |
| `[HD2D]` | `hd2d_enabled` | `1` | `0` = original 2D view only (`F9` switches during a match) |
| `[HD2D]` | `hd2d_fps` | `60` | `60`, `120`, `144` or `0` (VSync) |
| `[HD2D]` | `hd2d_all_names` | `1` | `0` = only the player on the ball has a name |
| `[CompAudit]` | `enabled` | `1` | `0` switches Module 21 off |
| `[Match3D]` | `enabled` | `1` | `0` disables the 3D Match Viewer telemetry bridge completely (env: `FM2006_NO_3D_VIEWER=1`) |
| `[Match3D]` | `auto_launch` | `1` | `1` launches `fm2006_3d_viewer.exe` automatically when `F10` / `Ctrl+F9` is pressed |
| `[Match3D]` | `viewer_exe` | `fm2006_3d_viewer.exe` | Filename of the 64-bit 3D viewer binary located next to `fm2006_speedup.dll` |

## Beta 0.1.27 (Core) — first public beta

### 2024/25 database
- Rebuilt world database for the 2024/25 season (`client_db.dat`, `server_db.dat`, `people_db.dat`, `lang_db.dat`, `pl_hist_*.dat`, `lnc\all\*.lnc` incl. `fm2024_modern_names.lnc`).
- Zero shift of `UID` / `RID` identifiers: existing records keep their IDs, new records are appended.
- 4-tier model for all **230 nations**.
- Clean-up of `PA` / `CA`, salaries/contracts, competition reputation and club/stadium infrastructure.
- These database fixes work on their own — even with all DLL hooks switched off in `fm2006_speedup.ini`.

### Nations and competitions
- **205 playable countries.**
- **+20 missing countries restored**, including:
  - 83 `div_r` (division / rule-group) fixes;
  - 2024 three-letter country codes;
  - Japan set to `is_stock=0`;
  - French overseas territories kept: patch of `DATABASE::post_load_fixups` at `0x009F78AD` preserves the 7 French overseas D1/D2 divisions.
- Flag mapping `data\graphics\flags\config.xml` synced to the new nation IDs.
- Executable patches (see below): Montenegro and Kosovo rule-group slots, start year 2024, UEFA away-goals rule removed.

### Germany: full pyramid down to the Regionalliga
- New levels: **3. Liga** (20 clubs) and **five Regionalliga groups** — Nord, Nordost, West, Südwest, Bayern (18 clubs each), with clubs placed into their 2024/25 leagues. The original game only had the Bundesliga, the 2. Bundesliga and two Regionalliga groups.
- Promotion and relegation: Bundesliga 3 down ↔ 2. Bundesliga 3 up; 2. Bundesliga 3 down ↔ 3. Liga 3 up; 3. Liga 4 down ↔ 4 champions up from the Regionalliga. West and Südwest champions always go up; the third and fourth places rotate between Nord, Nordost and Bayern every season (the engine cannot play the real promotion play-off).
- **Reserve (II) teams:** never promoted to the 2. Bundesliga; can be promoted from the Regionalliga to the 3. Liga unless the 3. Liga already has 4 reserve teams; never in the same league as their first team.
- **DFB-Pokal** draws the 3. Liga clubs too.
- **Squad rules** per level (non-EU players and home-grown U24 players in the match squad).
- New competitions use IDs `1970000031–1970000034` (the database tables stay sorted); their logos are mapped in the graphics pack.
- Fixed the season-end move: the engine cancels every promotion/relegation between two leagues unless the numbers going up and down match. The counts for the 2. Bundesliga, the 3. Liga and the Regionalliga groups now match.
- Not yet: Oberliga and lower levels (planned), the real promotion play-off.

### Serbia: own league system without Montenegro
- **SuperLiga** (16), **Prva liga** (16) and **Srpska liga** in four groups (16 each) as a playable third level; the Montenegrin groups of the old Serbia & Montenegro structure are detached.
- Promotion and relegation: SuperLiga 2 down ↔ Prva liga 2 up; Prva liga 4 down ↔ the four Srpska liga champions up. The season-end counts match (same fix as Germany).
- All 436 Serbian clubs carry correct regional league lists; old duplicate competitions moved to the lowest level.
- Kup Srbije: both qualifying paths fill, no club enters both.
- Real league names for Serbia, Montenegro, Kosovo and Gibraltar (`data\db\lnc\all\fm2024_v16_balkan_gibraltar_names.lnc`).

### Stability (new game and first season)
- Brazilian state championships: the engine expects a fixed number of places, some clubs are missing in 2024/25 → empty or garbage table rows. Guards on table building, sorting, fixture creation, group draws, tie rules, venues and nation checks (fixes crashes at `0x00C55D9B`, `0x00B07E55`, `0x00AFFAC6`, `0x00B4C3C6`, `0x00A18CD0`, `0x00A18CE9`, `0x00B0EA5E`, `0x00B0BD06`).
- Oceania: division-by-zero on an empty division (`0x00BC933C`).
- Club / nation null guards (`0x00A29E90`, `0x00A7B300`, `TEAM::get_nation 0x00A18CE0`); staff of removed clubs are released.
- **Hang on 13 September** (endless kit-clash retry): after 300 failed attempts the last kit option is used (`KIT_LOOP_CAP` in the log).
- Automatic hang watchdog: if the game date does not move for 75 s / 300 s / 900 s while the game is busy, it writes `hang_minidump_N.dmp` and a note in the log.

### Economy and regens (Module 17, `17A–17D` + year patch)
- Economy scaled to **0.25×** (database values).
- `17A` — transfer filter `(RUS/BLR) ↔ UKR` (`ukr_rus_filter`).
- `17B` — hard-kill curve (`hard_kill_curve`).
- `17C` — isolation of cross-nation regens `(RUS/BLR) ↔ UKR` (no regens of one side generated for the other).
- `17D` — dynamic reputation threshold with minimum raw reputation `5500` (`dynrep_threshold`, `dynrep_raw_rep_min`).
- **Year-constant fix in `REGENERATION_MANAGER`:** three remaining constants `2005/2006/2007 → 2024/2025/2026` at `0x00774AFE`, `0x00774B0B`, `0x00774B2D`, so free agents are correctly recycled into regens during seasons 1–2.

### Module 18 — `DynamicLeagueRep`
- Two-way league reputation dynamics (rise **and** fall) for all **6 confederations** (UEFA, CONMEBOL, CONCACAF, CAF, AFC, OFC); UEFA nations are ranked by coefficient, other confederations by a score.
- Per-confederation caps on league standard (`lstd`).
- Hysteresis on decline: a nation must have more consecutive bad seasons to fall than good ones to rise.
- Floor for starting Tier-1 leagues (ENG, ESP, GER, ITA, FRA) via `tier1_min_lstd`.
- Targeted `enable_regen_guard`: only acts when a nation's `lstd` grows above its base value (`lstd > base_lstd`); inactive nations at their starting level are not throttled.
- State persistence in the `.fm` save and in the sidecar `dynamic_league_rep_state.dat` (game folder); the 5-year state is reconstructed when an older save is loaded.
- Changes are logged to `dynamic_league_rep.log` (`log_changes=1`).

### Stability
- Fix for the crash at `0x007C664C` (67,219 staff records with `ctype=0`).
- Fix for the crash at the start of season 3 (access violation at `0x00C2B196`, NULL dereference in the U21 European Championship group setup `0x00C2B150` when the senior qualifying competition has no stage 0 / hosts): the setup is guarded, stage 0 is recovered where possible, otherwise the step is skipped safely. Verified on a save played through to 2028/29.
- Protection of `TM::expire_loan_contract` at `0x007C5F10`; additional safety hooks for `ASI_SEEDING::load` (`0x00C1B940`) and `GROUP_STAGE::draw_4000` (`0x00B5A4D0`); null-team guards in the continental seeders.
- `VEH` (vectored exception handler) that writes `crash_minidump.dmp` automatically and guards risky post-load passes.
- Suppressed the `EUR_SEEDING::set_continental_cup()` warning on the **Small** database (hook at `0x00B5EC00`, empty-slot guard).
- DLL self-tests: **6/6 PASS**.
- Diagnostic logs in the game folder: `crash_newgame.log`, `season_audit.log`, `fm2006_gfx_debug.log`.

### Executable (`fm2006_2024.exe`)
- Large-Address-Aware flag (up to 4 GB RAM) and removal of the Recommended Setup league cap.
- New game starts in **2024**; World Cup and Euro cycles align automatically (2026/2030, 2024/2028).
- Modern substitution rules: **5 substitutions** and an expanded bench; the Competition Rules screen shows the new values.
- Serbia keeps its full rule group with code `SRB`; new rule-group slots for **Montenegro** (`MNE`) and **Kosovo** (`KOS`).
- **Away-goals rule removed** in UEFA Champions qualifying/knock-out rounds, Europe League and Conference League (extra time + penalties).
- Imports `fm2006_speedup.dll`, which installs the runtime modules (UEFA qualifying/U21 fixes, continental seeding, relegation balancing, new-game setup, Modules 17 and 18).

### Interface and skin (`fm2006_modern_wide`)
- Dark widescreen 16:9 skin (1080p/1440p) with Unicode fonts; parent skin `metallic2006`.
- Layout fixes for match and play-off screens: `cup stage.xml`, `fixture competition.xml`, `competition fixtures.xml`.
- Fixed mirrored icon alignment in `attach_icon_to_button`.
- Updated match-pitch visuals: balls (incl. winter), grass textures, 2D kit icons.

## DynamicLeagueRep settings reference

File: `fm2006_speedup.ini`, section `[DynamicLeagueRep]`. Restart the game after editing.

| Key | Default | Meaning |
|---|---|---|
| `enabled` | `1` | `0` disables Module 18 completely — no hooks are installed, behaviour is identical to the game without Module 18. |
| `max_step_per_season` | `1` | Maximum change of a league's standard (`lstd`) per season, in either direction. |
| `up_streak_required` | `1` | Consecutive strong seasons needed before a league rises. |
| `down_streak_required` | `2` | Consecutive weak seasons needed before a league falls (hysteresis: falling is slower than rising). |
| `tier1_min_lstd` | `13` | Floor for the starting Tier-1 nations (ENG, ESP, GER, ITA, FRA). `0` = no floor, they may fall freely. |
| `enable_regen_guard` | `1` | Limits regen quality boosts only for nations whose `lstd` has grown above their base; inactive nations at the starting level are not affected. |
| `enable_non_uefa` | `1` | `1` = apply to all 6 confederations; `0` = UEFA only. |
| `log_changes` | `1` | Write every change to `dynamic_league_rep.log` (useful for bug reports). |

Section `[BalanceHooks]` (Module 17):

| Key | Default | Meaning |
|---|---|---|
| `enabled` | `1` | `0` turns off all Module 17 runtime hooks (database fixes stay active). |
| `hard_kill_curve` | `1` | `17B` hard-kill curve. |
| `dynrep_threshold` | `1` | `17D` dynamic reputation threshold. |
| `dynrep_raw_rep_min` | `5500` | Minimum raw reputation used by `17D`. |
| `ukr_rus_filter` | `1` | `17A` / `17C` `(RUS/BLR) ↔ UKR` transfer and regen isolation. |
