# N2O: Nitrous Oxide — PC recompilation

A static recompilation of **N2O: Nitrous Oxide** (PlayStation, USA, SLUS-00637) to native PC code.
The game's MIPS code is translated to C and built together with a small runtime that stands in for the
PlayStation's hardware. It is built from the runtime of the
[Dave Mirra Freestyle BMX recompilation](https://github.com/ADHD-TISM/Dave-Mirra-Recomp).

**No game data is in this repository.** You need your own copy of the game: the translated code is made on your
PC, from your disc image.

## Status

Early. In scripted test runs: intro movie, menus, one-player races, both two-player modes, tutorial, credits,
high scores, options, CD music (every track, one after another) and memory card saves all work. It has not had
much play by hand yet. See [NOTES.md](NOTES.md) for what is checked and what is open.

Widescreen (experimental): set `widescreen = 16:9` (or 16:10, 21:9, 32:9) in the settings, the in-game menu or
RecompLauncher's Picture settings. Races show more of the tunnel with the HUD kept in shape; menus and split screen
stay 4:3. Use 2x or 4x resolution for a clean HUD.

Monitor (Windows): `monitor = auto` (where Windows puts the window), `primary`, or a monitor's own name or any part
of it, such as `AW3418` (the log lists the names at start; `Name#2` for the second of two with one name; a name not
connected gives the primary monitor). The in-game menu (More... > Monitor) and the launcher set it too; it takes effect
at the next start.

## Controllers

Keyboard, mouse and gamepads all work. On Windows, Xbox pads are read through XInput; other pads through SDL 2 when
`SDL2.dll` is beside the game (the launcher puts it there). N2O reads a digital pad: the left stick works the d-pad.
Our own menus (the in-game menu and the launcher's settings) name pad buttons as on a PlayStation pad (Cross, Circle,
Square, Triangle, L1, R1, L2, R2, L3, R3, Select, Start), whatever pad is attached; keyboard rows show key names. The settings file keeps the Xbox spelling (`a`, `b`, `lb`, `back`).

Escape opens the in-game menu; on player 1's gamepad hold Select and Start (Back and Start on an Xbox pad, Share and
Options on a DualShock 4, Create and Options on a DualSense). `pad_menu` changes that.

When the gamepad a player used in the last minute is unplugged (or another pad takes its place), the game pauses in
the in-game menu and says so. Plug it back in and choose Resume (with player 1's pad or the keyboard).

PlayStation pads (DualShock 4, DualSense) should work but are untested: please tell us how yours works (Issues > New
issue > Controller report). If a pad acts wrong when the game is started from Steam, turn off Steam Input for the game.

F12 (`key_screenshot`) saves what the window shows, without the in-game menu, as
`screenshots/n2o-<date>-<time>.png` in the folder the game runs in (the game folder; under RecompLauncher its data
folder).

## Disc image

- A `.cue` with its `.bin` tracks (one file per track, as most dumps are, or one file), or
- a CloneCD image (`.img` with its `.ccd` and `.sub` beside it).

The music is on the disc's CD audio tracks: an image with the data track only plays silent races.

## Playing with RecompLauncher (Windows)

1. Download `N2ONitrousOxide-<version>-Windows-x64.zip` from this repo's Releases.
2. In [RecompLauncher](https://recomplauncher.com), add it as a build, pick your disc image and let it set the game
   up. Setup downloads a C compiler (about 200 MB) and this project's source, translates the game from your disc
   and builds it: a few minutes.
3. Press Play. Saves and settings are under the game's "Saves and settings" folder.

The release has no program of ours: it is the official Windows embeddable Python (its `pythonw.exe` renamed
`N2O Nitrous Oxide.exe`) running `dmlauncher.py`.

By hand, without RecompLauncher: from the unpacked folder,
`python\python.exe -I dmlauncher.py prepare --n2o="N2O.cue" --accept-downloads`, then
`python\python.exe -I dmlauncher.py run --game n2o --disc "N2O.cue"`.

## Building by hand (Windows)

Needs Python 3, CMake and a MinGW gcc (for example WinLibs).

```
python -I tools/extract_iso.py "N2O (Track 01).bin" ../disc      (the data track: the .bin of track 1, or the .img)
python -I tools/regen.py --game n2o ../disc gen
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build -j 16
build/n2orecomp.exe "path/to/N2O.cue"
```

Settings are in `n2orecomp.ini` in the working folder (written on the first start), or `--set name=value`.

## Logs and crash reports

The window title and the log's `[version]` line name the release the game was built from (set by the launcher). A game
built by hand or from `main` shows none in the title and logs "developer build".

When the game crashes, it makes a folder `crash-YYYYMMDD-HHMMSS` in the game folder with `crash.txt` (the error and
where the game stood), `n2orecomp.dmp` (a small minidump for a debugger, Windows only: thread stacks and the module
list, about 0.2 MB, up to 17 MB after a stack overflow) and copies of `n2orecomp.ini` and (when the launcher keeps
one) `last-run.log`. It stays on this PC: nothing is sent anywhere. Send that folder with a bug report.

`log_level = verbose` (RecompLauncher: Log detail) adds every change of player 1's buttons and a timing line each
second to the log, for a bug report (about 1 MB an hour). `normal` (the default) keeps the log as before.

In-game menu > More... > Copy log puts the end of this run's `last-run.log` (1 MB at most) on the clipboard, for a
bug report. Only a game started from the launcher has a log of its own.

In the log's path lines and in what Copy log puts on the clipboard, your user folder is written as `%USERPROFILE%`
(Linux: `$HOME`), so a pasted log does not show your user name.

In-game menu > More... > About shows the version and the licences of the code the game uses (the full list:
[THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md)).

## Licence

MIT, see [LICENSE](LICENSE). `third_party/` keeps its own licences.
N2O: Nitrous Oxide is © 1998 Gremlin Interactive / Fox Interactive. This project is not affiliated with them.
