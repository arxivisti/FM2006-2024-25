# Installation — FM 2006 (2024/25) Beta 0.1.27 (Core)

Back to [README.md](README.md)

## 1. Back up your game folder

1. Close Football Manager 2006.
2. Copy the **whole** game folder (the one with `fm.exe`, e.g. `…\Football Manager 2006\`) to a safe place, e.g. `Football Manager 2006_BACKUP`.
3. Back up your saves separately (the `games` folder inside the game folder) if you want to keep them.

This backup is the only fully reliable way to roll back.

## 2. Unpack with replace

1. Open the release archive. Its root contains `fm2006_2024.exe`, `fm2006_speedup.dll`, `fm2006_speedup.ini`, the `data` folder and these `.md` files.
2. Extract **everything** into the game folder (next to `fm.exe`), allowing it to **replace existing files**.
3. Check: `fm2006_2024.exe`, `fm2006_speedup.dll` and `fm2006_speedup.ini` must sit in the same folder as `fm.exe`. The DLL is loaded by the patched exe from that folder; the game will not start without it.
4. Optional: verify the files against `MANIFEST_SHA256.txt`, e.g. in PowerShell from the game folder:
   ```powershell
   Get-FileHash -Algorithm SHA256 ".\data\db\people_db.dat"
   ```

No paths need to be edited: all files are located relative to the game folder.

## 3. First launch

1. Start the game with **`fm2006_2024.exe`** (not `fm.exe`). You may create a desktop shortcut to it.
2. Open **Preferences** and, in the display/skin settings:
   - select the skin **“FM 2006 Modern Wide”**;
   - turn **Use Skin Cache** **off**;
   - tick **Reload Skin** (reload skin when confirming changes) and confirm.
3. Restart the game once. After the skin looks right you may switch *Use Skin Cache* back on for faster screens.
4. If old graphics still appear, close the game and delete the contents of `data\cache\` (it is rebuilt automatically).

## 4. Basic check

1. Start a **new game** with a few leagues and the **Small** database size.
2. The start date must be in **2024** (season 2024/25).
3. Open a club and a nation screen — names, competitions and the 2024 three-letter codes should be modern.
4. Process a few days and play one match. Substitutions should allow **5 changes**.
5. In the game folder you should now see `crash_newgame.log` (a normal start-up trace) and, after the first season ends, `dynamic_league_rep.log`.

## 5. Disabling DynamicLeagueRep quickly

Open `fm2006_speedup.ini` in Notepad and set:

```ini
[DynamicLeagueRep]
enabled=0
```

Save and restart the game. With `enabled=0` Module 18 installs no hooks at all and the game behaves as before Module 18. Database changes are not affected.

All other hook balance switches are in `[BalanceHooks]` (`enabled=0` turns them off). The 2024/25 database fixes (4-tier nations, PA/CA, 0.25× economy, contracts, infrastructure) keep working even then. A full explanation of every key is in [CHANGELOG_EN.md](CHANGELOG_EN.md#dynamicleaguerep-settings-reference).

## 6. Uninstalling / rolling back

**Recommended:** delete the game folder and restore the backup from step 1.

**Manual rollback** (if you have no full backup but have the original files):

1. Delete the files the mod **adds**: `fm2006_2024.exe`, `fm2006_speedup.dll`, `fm2006_speedup.ini`, the folder `data\skins\fm2006_modern_wide\`, `data\db\lnc\all\fm2024_modern_names.lnc`, `data\db\lnc\all\fm2024_v16_balkan_gibraltar_names.lnc`, the `.md` files and `MANIFEST_SHA256.txt`.
2. Restore the originals of the files the mod **replaces**: everything in `data\db\` (`*.dat`, `lnc\all\*.lnc`), `data\match events\events.cfg`, `data\match events\matchevents-ENGLISH.dat`, `data\graphics\flags\config.xml`, and the files under `data\graphics\pitch\` (`balls\`, `textures\`, `icons\kit\`). The exact list is in `MANIFEST_SHA256.txt`.
3. Delete the files the mod creates while running: `crash_minidump.dmp`, `hang_minidump_*.dmp`, `crash_newgame.log`, `dynamic_league_rep.log`, `dynamic_league_rep_state.dat`, `season_audit.log`, `fm2006_gfx_debug.log`, and empty `data\cache\`.
4. Start the game with `fm.exe` and switch the skin back to a stock one.

Saves made with the mod will **not** load correctly in the vanilla game.

## How to report a bug

Please attach from the game folder:

- `crash_minidump.dmp` — written automatically on a crash;
- `hang_minidump_*.dmp` — written automatically if the game hangs (date not moving for minutes);
- `crash_newgame.log` — start-up / new-game trace;
- `dynamic_league_rep.log` — if present;
- optionally `season_audit.log`.

And tell us:

- the **leagues** you selected when starting the game;
- the **database size** (`Small` / `Medium` / `Large`);
- the **in-game date** when the problem happened;
- what you were doing (screen, continuing a day, match, etc.);
- whether the graphics pack is installed and which skin is used.

Each new crash overwrites the files, so copy them away before trying again.
