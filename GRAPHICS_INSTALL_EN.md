# Graphics pack — FM 2006 (2024/25) Beta 0.1.27

Back to [README.md](README.md)

The core release contains no heavy graphics. The separate graphics pack (**≈17.9 GB**) adds:

- national flags (incl. the new and restored nations),
- player and staff faces,
- club and competition logos,
- kits,
- stadium, city and trophy pictures used by the `fm2006_modern_wide` skin panels.

## Download

- **FEX.NET:** <https://fex.net/uk/s/dde1cs5> — a public folder `graphics` with the pack split into **zip parts** (`FM2006_2024_Graphics_Beta0.1.27_part01.zip` … `part06.zip`, up to ~3.5 GB each). Download **all** parts. Sizes and SHA-256 checksums are in `PARTS_SHA256.txt` in the same folder.

> ## ⚠️ Tested with this pack only
> The mod was tested **exclusively with this graphics pack**. Other graphics packs (face packs, logo packs, kit packs for FM 2006 or for newer FM versions) have **not** been tested: you may get UID mismatches, missing badges/flags, or need to edit `config.xml` files by hand.

## Installation

1. Install the core release first (see [INSTALL_EN.md](INSTALL_EN.md)) and close the game.
2. Make sure you have ≈18 GB free on the drive with the game, plus room for the part you are unpacking (you can delete each zip after unpacking it).
3. Unpack **every** part into the game's `data` folder (e.g. `…\Football Manager 2006\data`). The paths inside the zips start with `graphics\`, so the files land exactly in `data\graphics\flags\` and `data\graphics\pictures\`. Order does not matter. Allow existing files to be replaced.
4. Do **not** overwrite `data\graphics\flags\config.xml` with an older file — the core release's version is synced with the 2024/25 nation IDs.

## Reset the skin cache

1. Start the game with `fm2006_2024.exe`.
2. **Preferences** → turn **Use Skin Cache** **off**, tick **Reload Skin**, confirm.
3. Restart the game. If pictures still do not appear, close the game and empty `data\cache\`.
4. Once everything shows correctly you can turn *Use Skin Cache* on again.

## Troubleshooting

- **Blank pictures:** check that the files are under `data\graphics\` of the same installation you launch, and that the cache was reset.
- **Slow screens after install:** the first visit to each screen builds the cache; it gets faster afterwards.
- **Out-of-memory crashes:** close other programs; the patched exe can use up to 4 GB on 64-bit Windows, but very large face packs still need memory.

## Credits and terms

- **Club and competition logos:** TCM24 megapack by **[TCMLogos.com](https://www.tcmlogos.com/)** and its contributors, included in this pack **with the authors' permission**. Please support them and get updates from their site.
- Other graphics belong to their respective authors. Club logos and names are trademarks and/or copyright of the respective clubs.
- The pack is shared free of charge, for personal use within the game, in good faith and with no commercial purpose. If you are a rights holder and want something removed or credited differently, open an issue on GitHub and it will be done.
- See also [LICENSE.md](LICENSE.md).
