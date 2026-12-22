# Installation — FM 2006 (2024/25) Beta 0.1.33 (DLL v62)

Back to [README.md](README.md) · Русский: [INSTALL_RU.md](INSTALL_RU.md)

## 1. Back up your game folder

1. Close Football Manager 2006 completely.
2. Copy your entire game folder (where `fm.exe` is located) to a safe backup directory.
3. Back up your `games` folder separately if you want to keep previous saves.

## 2. Install Beta 0.1.33 (DLL v62)

> **Note:** Upgrading from Beta 0.1.27 or Beta 0.1.31 requires starting a **New Game** to receive all Beta 0.1.33 database updates (323 UEFA club coefficients, recalibrated wages/budgets, Russia `n184` & 18,441 player positions, FC Druzhba Myrivka).

1. **First-time install only:** download and extract **`FM2006_2024_Beta0.1.31_Core.zip`** from the [v0.1.31-beta release](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1.31-beta) into your clean FM 2006 `6.0.2f72973` game folder (provides `fm2006_2024.exe`, skin `fm2006_modern_wide`, `assets/player_appearance.bin`, and German D1–D6 logos).
2. Download **`FM2006_2024_25_Beta_0.1.33.zip`** (`127.09 MB`) from the [v0.1.33 release](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1.33).
3. Extract **everything** into your game folder (where `fm2006_2024.exe` is located), choosing **Replace existing files**.
4. Verify integrity against [MANIFEST_SHA256.txt](MANIFEST_SHA256.txt) in PowerShell:
   ```powershell
   Get-FileHash -Algorithm SHA256 ".\fm2006_speedup.dll", ".\fm2006_speedup.ini", ".\data\db\server_db.dat", ".\data\db\people_db.dat"
   ```
   Expected Beta 0.1.33 hashes:
   - `fm2006_speedup.dll`: `DF94C5D4B82A925D2187EC273030BC8426157327CEC7AD3A2586E230136E9559`
   - `fm2006_speedup.ini`: `F808B6004135FD03E6D66CEBD58B06C3373022D34DDEC24A347D25B405FCB81D`
   - `data/db/server_db.dat`: `DB44087A973B94F0DF381CB1C0ACBDF5D7ED733FFA45FCC655E95451A3C2579A`
   - `data/db/people_db.dat`: `F5633C3B6E40CF99DCCDD4676660A96AE827427FE801004B39FA2EE9976DBF0E`

## 3. First launch & skin setup

1. Always launch via **`fm2006_2024.exe`** (never vanilla `fm.exe`).
2. In **Preferences → Display & Sound**: select **“FM 2006 Modern Wide”**, untick *Use Skin Cache*, tick *Always Reload Skin On Confirm*, confirm, and restart once.
3. Start a **New Game** — verify start dates are **June/July 2024** (including **`Russia (June 2024)`**).

## 4. Match renderers & hotkeys

- **`F9`** — toggle **HD 2D++** (Direct2D 60–144 FPS, 50 regional stadium variations) ↔ classic 2D pitch.
- **`F10`** / **`Ctrl+F9`** — toggle **64-bit DirectX 11 PBR 3D Match Viewer** (`fm2006_3d_viewer.exe`).
- **`C`** / **`F11`** — cycle 3D cameras; **`F12`** — cycle 3D lighting.

## 5. Configuration & kill-switches (`fm2006_speedup.ini`)

Every runtime module can be tuned or cleanly disabled without rebuilding (save and restart the game):

- **Universal Currency Scaling (Module 23):**
  ```ini
  [CurrencyScale]
  enabled=1
  multiplier=2.80
  round_input=1
  ```
  *(Kill-switch env var: `FM2006_NO_CURRENCY_SCALE=1`.)*
- **Recurring Broadcast/Commercial & Wage-Budget Sync (Module 22):**
  ```ini
  [FinanceSync]
  enabled=1
  monthly_rev_sync=1
  wage_budget_sync=1
  wealth_taper_start_m=75
  wealth_ceiling_m=175
  ```
  *(Kill-switch env var: `FM2006_NO_FINANCE_SYNC=1`.)*
- **3D Viewer / HD 2D++ / Dynamic League Rep / Balance Hooks / Speedups:** set `enabled=0` (or individual flags to `0`) under `[Match3D]`, `[HD2D]`, `[DynamicLeagueRep]`, `[BalanceHooks]`, `[CompAudit]`, or `[Speedup]`.

## How to report a bug

Attach `crash_minidump.dmp`, `crash_newgame.log`, `season_audit.log`, and `perf_profile.log` from the game folder along with your selected leagues, database size, and exact in-game date.
