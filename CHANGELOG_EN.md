# Changelog — FM 2006 (2024/25) Beta 0.1.27 (Core)

Back to [README.md](README.md)

Target: Football Manager 2006 `6.0.2f72973`. Addresses are virtual addresses in that build (`ImageBase 0x00400000`).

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
