# Pixel 2.5D match viewer: sources

`fm2006_pixel25d_viewer.exe` draws a live match of FM 2006 in 16-bit pixel art (`F10`). All sprites are computed or drawn in the code: there is no image file here. CC0 1.0, see `LICENSE_CC0.txt`.

## Build

Python and one package:

```powershell
pip install ziglang
python -B build.py viewer tests
build\pixel25d_tests.exe
.\fm2006_pixel25d_viewer.exe --demo
.\fm2006_pixel25d_viewer.exe --showcase
```

`python -B tools/make_showcase.py` turns the four scenes of `--showcase` into a video. It needs `ffmpeg` and no game.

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

## Two eras

Up to 2012 the men look as they did then, wear leather boots and play with another ball; from 2013 on nothing is different. The telemetry has a month but no year, so `src/era.h` looks it up when a highlight begins: `--year`, the date in the memory of the game (four bytes, read only), the log or the settings of the mod. When nobody knows, it is a match of today.

The looks of those years are a second table of the same kind, made from a pack of that time and the databases of 2005 and 2008. A thousand labels are enough to tune the net to its pictures:

```powershell
python -B tools/tune_face_net.py --net tools/face_net.npz --faces RETRO_PACK --labels tools/face_labels_retro.csv --out tools/face_net_retro.npz
python -B tools/build_player_traits.py --people 2005_06/people_db.dat 2008_09/people_db.dat --bodies people_db.dat --faces RETRO_PACK --net tools/face_net_retro.npz --labels tools/face_labels_retro.csv --out assets/pixel25d_player_traits_retro.bin
python -B tools/build_leaders.py --database 2005 DIR --database 2008 DIR --database 2024 DIR --out assets/pixel25d_leaders.bin
```

The last one is the list of those the others listen to: the armband goes to the first of them on the pitch, unless the game says who the captain is. For that it sets bit 5 (`0x20`) of `Fm3dPlayer::role_flags`, which the contract leaves free (`kRoleCaptain` in `src/telemetry.h`). None of the three files is part of the sources, and the viewer runs without them.

## Where things are

| File | What it does |
|---|---|
| `src/telemetry.h`, `src/shm_client.h`, `src/extra.h` | reading the game, smoothing, cuts |
| `src/anim.h`, `src/sprite_poses.h`, `src/sprite_forge.h` | 51 movements, 259 poses, drawing them for 16 figures |
| `src/appearance.h`, `src/heads.h`, `src/palette.h` | looks, haircuts and beards, tones and kits |
| `src/era.h` | the year of a match, then or now, captains |
| `src/drama.h` | restarts, cards, flags, a keeper's hands, the woodwork, near misses, falls, joy after a goal |
| `src/scene.h`, `src/stadium.h`, `src/goal.h`, `src/crowd.h` | the picture as a whole, the order of drawing, room for everybody in a full box |
| `src/fx.h` | one pool of 512 particles: grass, water, snow, dust |
| `src/camera.h` | the camera, the zoom with the wheel, `+`, `-` and `0`, and how it leans in by itself (`V`) |
| `src/gpu.h` | Direct3D 11: shadows that are the men themselves laid on the grass, the leaning camera |
| `src/boards.h`, `src/warmup.h`, `src/weather.h` | painted boards and bands of light, substitutes who warm up, rain, snow and fog |
| `src/showcase.h`, `tools/make_showcase.py` | thirty seconds that show version 2.3, and how they become a video |
| `src/clubs.h`, `src/cloth.h` | founding years and nicknames out of the player's own database, the lettering of the banners |
| `src/selftest.h` | `--self-test`, seven checks on finished pictures |
| `tests/test_main.cpp`, `tests/test_juice.h`, `tests/test_retro.h`, `tests/test_v23.h` | unit tests; `frames` proves that nothing is allocated or read from disk while a match runs |

## Clubs on the banners

The telemetry has nothing but a club's short name. When the viewer starts it reads `server_db.dat` and the English part of `lang_db.dat` from `..\data\db` beside its own folder (or from the databases of the season the game was started with), or from `--db FOLDER`, and keeps a table of years and nicknames in memory. No club data is part of the sources: the tests write a small database with invented clubs. Set `PX25_DB` to the folder with your own files and the group `clubs` looks at eleven real ones as well.
