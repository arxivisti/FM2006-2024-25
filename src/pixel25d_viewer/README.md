# Pixel 2.5D match viewer: sources

`fm2006_pixel25d_viewer.exe` draws a live match of FM 2006 in 16-bit pixel art (`F10`). All sprites are computed or drawn in the code: there is no image file here. CC0 1.0, see `LICENSE_CC0.txt`.

## Build

Python and one package:

```powershell
pip install ziglang
python -B build.py viewer tests
build\pixel25d_tests.exe
.\fm2006_pixel25d_viewer.exe --demo
```

`build.py` compares `contracts_readonly/fm2006_3d_shm.h` with its pinned checksum. The viewer opens the shared memory of the game for reading only.

## Who is who

Every man on the pitch has his own height, build, skin tone, haircut, hair colour and beard. Known players come from `assets/pixel25d_player_traits.bin`, 8 bytes each: an id and 32 bits of palette numbers. The file is not part of the sources, you make it from your own copy of the game:

```powershell
pip install numpy opencv-python torch
python -B tools/train_face_net.py --faces FACEPACK --labels tools/face_labels.csv --first player_appearance.bin --work TEMPDIR --out tools/face_net.npz
python -B tools/build_player_traits.py --people people_db.dat --faces FACEPACK --out assets/pixel25d_player_traits.bin
```

Both scripts only read the face pack and the database. `player_appearance.bin` ships with the mod. Training takes about half an hour on eight cores and needs doing once; the table itself takes a few minutes. Delete `TEMPDIR` afterwards, it holds thumbnails of the pictures. Without `--faces` the table has heights and weights only.

A player who is not in the table (a newgen, a later signing) is dealt one of 64 real looks of his countrymen by his id, so he looks the same in every match. Without the table the older `player_appearance.bin` and odds by region are used.

## Where things are

| File | What it does |
|---|---|
| `src/telemetry.h`, `src/shm_client.h`, `src/extra.h` | reading the game, smoothing, cuts |
| `src/anim.h`, `src/sprite_poses.h`, `src/sprite_forge.h` | 41 movements, 215 poses, drawing them for 16 figures |
| `src/appearance.h`, `src/heads.h`, `src/palette.h` | looks, haircuts and beards, tones and kits |
| `src/drama.h` | restarts, cards, flags, a keeper's hands, the woodwork, near misses, falls, joy after a goal |
| `src/scene.h`, `src/stadium.h`, `src/goal.h`, `src/crowd.h` | the picture as a whole, the order of drawing, room for everybody in a full box |
| `src/fx.h` | one pool of 512 particles: grass, water, snow, dust |
| `src/camera.h` | the camera, and the zoom with the wheel, `+`, `-` and `0` |
| `src/clubs.h`, `src/cloth.h` | founding years and nicknames out of the player's own database, the lettering of the banners |
| `src/selftest.h` | `--self-test`, six checks on finished pictures |
| `tests/test_main.cpp`, `tests/test_juice.h` | unit tests; `frames` proves that nothing is allocated or read from disk while a match runs |

## Clubs on the banners

The telemetry has nothing but a club's short name. When the viewer starts it reads `server_db.dat` and the English part of `lang_db.dat` from `..\data\db` beside its own folder, or from `--db FOLDER`, and keeps a table of years and nicknames in memory. No club data is part of the sources: the tests write a small database with invented clubs. Set `PX25_DB` to the folder with your own files and the group `clubs` looks at eleven real ones as well.
