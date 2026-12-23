# Installation — FM 2006 (2024/25)

Back to [README.md](README.md) · Русский: [INSTALL_RU.md](INSTALL_RU.md)

## 1. Back up your game folder & saves

1. Close Football Manager 2006 completely.
2. Back up your FM 2006 `6.0.2f72973` game folder (where `fm.exe` is located).
3. Back up your saves folder (`Documents\Sports Interactive\Football Manager 2006\games`).

---

## 2A. Option A — Install `v0.2.0-beta.1` (Experimental Modern Formats — All-in-One Plug-and-Play)

> **Best for:** UEFA Champions League / Europa League / Conference League 36-team League Phases, 48-team World Cup, 24-team Euro, Multi-Host (2–3+ hosts), VAR v2, Global B-Teams, and 2024/25 FIFA World Rankings. **No Base Core required and no manual `.ini` edits needed!**

1. Download **`FM2006_2024_25_v0.2.0-beta.1.zip`** (`140.33 MB`) from the [v0.2.0-beta.1 pre-release](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.2.0-beta.1).
2. Extract **everything** directly into your Football Manager 2006 `6.0.2f72973` game folder (next to `fm.exe`), choosing **Replace existing files**.
3. Launch **`fm2006_2024.exe`** and start a **New Game** *(required for all modern tournament formats)*.

**`v0.2.0-beta.1` SHA-256 checksums:**
- `FM2006_2024_25_v0.2.0-beta.1.zip`: `D21433FE0CA5D9D48259B83205CAF4A45656D20832D4315557EFEE35FC2E8363`
- `fm2006_speedup.dll` (`1,473,536` B): `E55315229208543CC59672E3B9C8AD64716E38705F09ADEEED165BAE610293C7`
- `fm2006_speedup.ini` (`8,319` B): `DDC1FFEDE13DB934F937925DC4ED739B7ACC9934C72ACFFE3306347E639C8124`
- `fm2006_3d_viewer.exe` (DX11, `1,179,136` B): `46E7ED765591B946EB609A815541C1E20E2E57C7E1EB10AF85586326C9E9D9CD`
- `fm2006_2024.exe` (`15,904,768` B): `B0D1597EC0D77726EBDFC3F6621C8FA16578955490F73EF65682BC2C5D67E5A9`

---

## 2B. Option B — Install `Beta 0.1.33` (Stable `Latest` — Classic FM 2006 Formats)

1. **First-time install only:** download and extract **`FM2006_2024_Beta0.1.31_Core.zip`** from the [v0.1.31-beta release](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1.31-beta) into your clean FM 2006 `6.0.2f72973` folder.
2. Download and extract **`FM2006_2024_25_Beta_0.1.33.zip`** (`127.09 MB`) from the [v0.1.33 release](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1.33) over it, choosing **Replace existing files**.
3. Launch **`fm2006_2024.exe`** and start a **New Game**.

---

## 3. Live Match Controls & Configuration

- **`F9`** — Toggle **HD 2D++** hardware renderer live.
- **`F10`** *(or `Ctrl+F9`)* — Toggle the stable **64-bit DX11 3D Match Viewer** (`fm2006_3d_viewer.exe`). *(The experimental Godot 3D Viewer is in separate development and will ship later.)*
- **`C` / `F11` / `F12`** — Cycle 3D camera angles / lighting override.
- **`Enter` or Left-Click on VAR banner** — Skip an active VAR check (`v0.2.0-beta.1`).

## How to report a bug

Open an issue at [GitHub Issues](https://github.com/arxivisti/FM2006-2024-25/issues) and attach `crash_newgame.log` plus any `.dmp` crash dump files from your game folder.
