# FM 2006 (2024/25) Clean-Room CC0 Executable Patcher (`create_fm2006_2024_exe`)

A tiny, standalone Windows utility (~50 KB, zero external runtime dependencies) that creates `fm2006_2024.exe` locally from the player's own legitimate Football Manager 2006 (`6.0.2f72973`) `fm.exe`.

## Why This Exists
- **Zero copyrighted third-party binaries distributed:** No Sports Interactive / SEGA `.exe` is included in our GitHub releases or repository.
- **Zero original executable bytes in the patcher:** `fm2006_2024_patch_table.h` contains only our own CC0 1.0 binary delta bytes (~5 KB total) plus 4-byte CRC32 site-verification checksums; the 200-byte original PE Import Descriptor array is copied in memory directly from the player's own `fm.exe`.
- **Non-destructive:** Your original `fm.exe` is never modified or overwritten.
- **Full mod activation:** Sets the `LARGE_ADDRESS_AWARE` (4 GB RAM) PE header flag, adds the `fm2006_speedup.dll` import table entry, and applies all 2024/25 static engine hooks in one atomic write, producing the verified `fm2006_2024.exe` (`SHA-256: B0D1597EC0D77726EBDFC3F6621C8FA16578955490F73EF65682BC2C5D67E5A9`).

## Usage
1. Extract the mod archives (Part 1 + Part 2 + Part 3) into your FM 2006 (`6.0.2f72973`) folder (next to `fm.exe`).
2. Double-click **`create_fm2006_2024_exe.exe`** once.
3. Always launch the mod via **`fm2006_2024.exe`**.

### Optional CLI Flags
- `create_fm2006_2024_exe.exe --silent` - run headless without popups (exit code `0` on success).
- `create_fm2006_2024_exe.exe --check` - verify whether `fm2006_2024.exe` already matches the expected SHA-256.
- `create_fm2006_2024_exe.exe <input_fm.exe> <output_fm2006_2024.exe> --silent` - patch explicit paths.

## Reproducible Build
Requires Python 3 + `ziglang` (`pip install ziglang`):
```bash
python build_patcher.py
```

## License
Dedicated to the Public Domain under **CC0 1.0 Universal**.
