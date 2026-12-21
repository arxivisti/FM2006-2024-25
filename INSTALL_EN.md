# Installation — FM 2006 (2024/25) Beta 0.1.31 (Core + 3D Match Viewer & DLL v50)

Back to [README.md](README.md) · Русский: [INSTALL_RU.md](INSTALL_RU.md)

## 1. Back up your game folder

1. Close Football Manager 2006 completely.
2. Copy the **entire** game folder (the folder containing `fm.exe`, e.g. `…\Football Manager 2006\`) to a safe location such as `Football Manager 2006_BACKUP`.
3. Back up your save games (`games` folder) separately if you want to keep them.

This backup is the only guaranteed one-step rollback.

## 2. Fresh install (or upgrade from Beta 0.1.27)

> **Note:** Upgrading from Beta 0.1.27 requires starting a **New Game** because the 0.1.31 database adds Germany Tiers 5–6, EU/Brexit updates, UEFA 2024/25 coefficients, and recalibrated club/national data.

1. Download **`FM2006_2024_Beta0.1.31_Core.zip`** from the [v0.1.31-beta release](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1.31-beta).
2. Extract **everything** into your game folder (next to `fm.exe`), choosing **Replace existing files**.
3. *(Recommended)* Also extract **`FM2006_2024_Beta0.1.31_v50_Update.zip`** into the same game folder (with replace) to apply the latest **DLL v50** Large-DB engine speedups and updated `fm2006_speedup.ini`.
4. Verify the root game folder now contains:
   - `fm2006_2024.exe`
   - `fm2006_speedup.dll` (v50)
   - `fm2006_speedup.ini`
   - `fm2006_3d_viewer.exe` (64-bit DirectX 11 PBR 3D Match Viewer)
   - `assets\player_appearance.bin` (285,117-player facepack appearance cache)
   - `data\` (updated database, `.lnc` files, German D1–D6 logos, skin `fm2006_modern_wide`)
5. *(Optional)* Verify file integrity against [MANIFEST_SHA256.txt](MANIFEST_SHA256.txt) in PowerShell:
   ```powershell
   Get-FileHash -Algorithm SHA256 ".\fm2006_speedup.dll", ".\fm2006_3d_viewer.exe", ".\data\db\people_db.dat"
   ```

## 2b. Quick save-compatible update (already on Beta 0.1.31 v44–v49)

1. Close Football Manager 2006.
2. Download **`FM2006_2024_Beta0.1.31_v50_Update.zip`** (~1.9 MB) from the [v0.1.31-beta release](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1.31-beta).
3. Extract into the game folder replacing existing files (`fm2006_speedup.dll`, `fm2006_3d_viewer.exe`, `fm2006_speedup.ini`, `assets\player_appearance.bin`).
4. Load your existing Beta 0.1.31 save directly — **no new game required**.

## 3. First launch & skin setup

1. Always launch the game via **`fm2006_2024.exe`** (never vanilla `fm.exe`).
2. Open **Preferences → Display & Sound**:
   - select the skin **“FM 2006 Modern Wide”**;
   - untick **Use Skin Cache**;
   - tick **Always Reload Skin On Confirm** and click **Confirm**.
3. Restart the game once. Once the skin and icons look crisp, you may re-enable *Use Skin Cache* for faster screen switching.
4. If stale graphics remain, close the game and delete the contents of `data\cache\` (rebuilt automatically).

## 4. Basic check & match renderers (HD 2D++ & 3D Viewer)

1. Start a **New Game** (any leagues; start date must be **June/July 2024**).
2. During any live match:
   - Press **`F9`** to toggle **HD 2D++** (Direct2D / DirectWrite 60–144 FPS) ↔ classic FM 2006 2D pitch.
   - Press **`F10`** (or **`Ctrl+F9`**) to launch/toggle the **64-bit DirectX 11 PBR 3D Match Viewer** seamlessly over the pitch.
   - While 3D is active, press **`C`** or **`F11`** to cycle 4 broadcast cameras (*TV Broadcast*, *Tactical High*, *Behind Goal*, *Pitchside Dynamic*) and **`F12`** to override lighting (*Auto Real Time*, *Daylight*, *Golden Dusk*, *Night Floodlights*).
   - Pressing **`F10`** again immediately returns to 2D with zero interruption to the match.
3. You can also preview the 3D engine outside of FM 2006 by running:
   ```powershell
   .\fm2006_3d_viewer.exe --demo
   ```
   *(Keys in `--demo`: `[1–4]` stadium tier, `[T]` architecture style, `[5–7]` attendance, `[8–0]` weather, `[C/F11]` cameras, `[F12]` lighting, `[Space]` pause, `[Esc]` exit.)*
4. Check that `crash_newgame.log` and `perf_profile.log` are created cleanly in the game folder (`Speedup v50 installed:` confirms the v50 engine speedup suite is active).

## 5. Toggling or disabling individual modules (`fm2006_speedup.ini`)

Every runtime module can be switched off cleanly in `fm2006_speedup.ini` (save and restart the game):

- **Disable 3D Match Viewer completely:**
  ```ini
  [Match3D]
  enabled=0
  ```
- **Disable HD 2D++ (use vanilla 2D only):**
  ```ini
  [HD2D]
  hd2d_enabled=0
  ```
- **Disable Dynamic League Reputation (Module 18):**
  ```ini
  [DynamicLeagueRep]
  enabled=0
  ```
- **Disable Balance Hooks (Module 17) or Competition Audit (Module 21):** set `enabled=0` under `[BalanceHooks]` or `[CompAudit]`.
- **Disable any v32–v50 speedup individually:** set any key under `[Speedup]` (`rtti_cache`, `direct_alloc`, `db_ram_cache`, `mmap_fast_open`, `fast_player_attr`, `fast_player_attr_weighted`, `fast_contract_lookup`, `fast_person_club`, `fast_string_intern`, `filestream_guard`) to `0`, or set `[Memory] allocator=windows` to revert from `mimalloc` to the stock Windows allocator.

All database fixes (2024/25 squads, 4-tier nations, PA/CA, calibrated economy, Germany D1–D6) continue working regardless of INI toggles. See [CHANGELOG_EN.md](CHANGELOG_EN.md#settings-reference-fm2006_speedupini) for the complete reference.

## 6. Uninstalling / rolling back

**Recommended:** delete the modded folder and restore your full backup from Step 1.

**Manual rollback:**
1. Delete added files: `fm2006_2024.exe`, `fm2006_speedup.dll`, `fm2006_speedup.ini`, `fm2006_3d_viewer.exe`, `assets\player_appearance.bin`, `data\skins\fm2006_modern_wide\`, `data\db\lnc\all\fm2024_*.lnc`, the `.md` files and `MANIFEST_SHA256.txt`.
2. Restore original game files listed in `MANIFEST_SHA256.txt` (`data\db\*.dat`, stock `.lnc`, `data\match events\`, `data\graphics\flags\config.xml`, `data\graphics\pitch\`).
3. Remove generated runtime logs/dumps (`crash_minidump.dmp`, `hang_minidump_*.dmp`, `crash_newgame.log`, `perf_profile.log`, `dynamic_league_rep.log`, `dynamic_league_rep_state.dat`, `season_audit.log`, `fm2006_gfx_debug.log`, `comp_audit.log`) and empty `data\cache\`.
4. Launch `fm.exe` and switch back to a stock skin. *(Modded saves will not load in vanilla FM 2006.)*

## How to report a bug

Please attach the relevant diagnostic files from your game folder:

- `crash_minidump.dmp` (and any `FM 2006 v6.0.2.72973 (...).dmp` from `Documents\Sports Interactive\Football Manager 2006\crash dumps\`);
- `hang_minidump_*.dmp` (written automatically if processing stalls);
- `crash_newgame.log` — startup / hook / 3D bridge trace;
- `perf_profile.log` — startup & weekly CPU/memory telemetry (for performance reports);
- `dynamic_league_rep.log` / `season_audit.log` (if present).

Please also mention:
- selected **leagues** and **database size** (`Small` / `Medium` / `Large`);
- exact **in-game date** and what you were doing (continuing a day, live 2D/3D match, tactics, loading a save);
- whether **HD 2D++ (`F9`)** or **3D Match Viewer (`F10`)** was active;
- whether the optional graphics pack is installed.

*(Copy logs/dumps away before relaunching, as the next run overwrites `crash_newgame.log` and `crash_minidump.dmp`.)*
