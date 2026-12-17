# Graphics pack — FM 2006 (2024/25) Beta 0.1

Back to [README_EN.md](README_EN.md) · Russian: [GRAPHICS_INSTALL_RU.md](GRAPHICS_INSTALL_RU.md)

The core release contains no heavy graphics. The separate graphics pack (**≈17.9 GB**) adds:

- national flags (incl. the new and restored nations),
- player and staff faces,
- club and competition logos,
- kits,
- stadium, city and trophy pictures used by the `fm2006_modern_wide` skin panels.

## Download

- **Torrent:** [`FM2006_2024_Graphics_Pack_Beta0.1.torrent`](https://github.com/arxivisti/FM2006-2024-25/releases/download/v0.1-beta/FM2006_2024_Graphics_Pack_Beta0.1.torrent) — also attached to the [GitHub Release v0.1-beta](https://github.com/arxivisti/FM2006-2024-25/releases/tag/v0.1-beta). DHT and PEX are on, so magnet/DHT clients work too.
- **Mirror:** [Mirror (FEX.NET) — COMING SOON]

> ## ⚠️ Tested with this pack only
> The mod was tested **exclusively with this graphics pack**. Other graphics packs (face packs, logo packs, kit packs for FM 2006 or for newer FM versions) have **not** been tested: you may get UID mismatches, missing badges/flags, or need to edit `config.xml` files by hand.

## Installation

1. Install the core release first (see [INSTALL_EN.md](INSTALL_EN.md)) and close the game.
2. Make sure you have ≈18 GB free on the drive with the game (≈36 GB if you unpack from an archive on the same drive).
3. Open the `.torrent` in your client and set the **save / download location to the game's `data` folder** (e.g. `…\Football Manager 2006\data`). The torrent's root folder is `graphics`, so the files land exactly in `data\graphics\flags\` and `data\graphics\pictures\`. Allow existing files to be replaced if the client asks.
4. Do **not** overwrite `data\graphics\flags\config.xml` with an older file if the pack asks — the core release's version is synced with the 2024/25 nation IDs. Keep the newer one unless the pack's readme says otherwise.

## Reset the skin cache

1. Start the game with `fm2006_2024.exe`.
2. **Preferences** → turn **Use Skin Cache** **off**, tick **Reload Skin**, confirm.
3. Restart the game. If pictures still do not appear, close the game and empty `data\cache\`.
4. Once everything shows correctly you can turn *Use Skin Cache* on again.

## Troubleshooting

- **Blank pictures:** check that the files are under `data\graphics\` of the same installation you launch, and that the cache was reset.
- **Slow screens after install:** the first visit to each screen builds the cache; it gets faster afterwards.
- **Out-of-memory crashes:** close other programs; the patched exe can use up to 4 GB on 64-bit Windows, but very large face packs still need memory.

The graphics are distributed under the terms set by their respective authors — see [LICENSE.md](LICENSE.md).
