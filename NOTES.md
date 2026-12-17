# N2O: Nitrous Oxide (PS1, SLUS-00637) static recomp: working notes

Started 2026-12-11 from the dmrecomp PS1 runtime (dmrecomp commit 8440012).

## Resume note (2026-12-15, branch modern-port)

- Reviews: commits up to e0bb87e had Codex reviews. f1b5df9, addbfe2 and 7e644d1, and every commit of 2026-12-15, had
  Claude reviews only (the owner asked for no Codex that day); each owes a Codex pass (`codex exec -s read-only`).
- 2026-12-15: review fixes for those three; the DualShock plan (PlayStation names in the menu and launcher, README
  Controllers, Controller report form); ported from dmrecomp v1.2.14: small minidump, log levels, version in the log
  and title, F12 screenshot, Copy log, About page, monitor picker, user folder as %USERPROFILE% in the log, unplug
  pause. Contents and open items: `work/release-next-contents.md` (work/ is not in git).
- Worktrees from 2026-12-12, still uncommitted (each based as noted):
  - ../n2o-wt-pg (on 7e644d1): vertex precision ported from dmrecomp b734623; two Claude review rounds applied; tests
    passed then. Next: a review, rebase onto modern-port (host_common.c, launcher), commit. The goldens in
    ../n2o-wt-golden/testrun were recorded with its exe (this folder's `testrun\mp\pg.exe`, not in git): race-4x differs without it
    (re-recorded in this folder's testrun from 7e644d1 on 2026-12-15).
  - ../n2o-wt-about (on e0bb87e): superseded by 0c676e2 (About page from dmrecomp, version from the launcher at run
    time). Keep for reference or remove.
  - ../n2o-wt-fxaa (on e0bb87e): FXAA from dmrecomp bc80edb; window-grab tests not run. Next: tests, review, commit.
  - ../n2o-wt-golden, ../n2o-wt-lic, ../n2o-wt-vk: clean (their work is committed); removable, but keep n2o-wt-golden
    while its goldens are wanted.
  - LAUNCHER_VERSION: v0.1.2 shipped 2; v0.1.3 shipped 8 (5 to 7 were taken by these worktrees); 9 has the folder-swap fix.
- Tools outside the repo: glslang `..\tools\glslang\bin\glslang.exe` (`tools/shaders.py build`), embeddable Python
  for mkrelease `..\tools\pyembed`.
- Left with the owner: Redump hashes, saves under the user profile, a separate 2D pass under FSR.

## Disc

- Image used: `..\N2O Nitrous Oxide (U)\N2O.img` (CloneCD: `.ccd` + `.img` + `.sub`). A `.cue` with one `.bin` per
  track (Redump style) also works: tested with a split copy, same CD audio behaviour.
- Extracted files: `..\disc` (`python -I tools/extract_iso.py <img> ..\disc`).
- `SLUS_006.37` (boot, 80010880) is a loader. It Execs `NEW.EXE` (front end, attract, movies) and then `N2O.EXE`
  (the game). Both load at 80021500, so they are two modules told apart by a signature read at their entry point.
- Music is CD audio, tracks 2 to 11. Movies: `N2O.STR`; XA streams: `*.SXA`.

## Build and run

```
python -I tools/regen.py --game n2o ../disc gen
cmake -S . -B build -G "MinGW Makefiles"      (gcc from WinLibs, as dmrecomp)
cmake --build build -j 16
build/n2orecomp.exe "C:/.../N2O.img"         (or a .cue; settings in n2orecomp.ini)
```

Test runs: work in `testrun/` (ignored by git). Use `DMRECOMP_GFX_TEST=nopad`, `--turbo`, `--set volume=0`,
`--shot-every N`, `--script`, `RECOMP_DISCOVER=1`. `tools/iterate.sh <img> <secs> <rounds>` adds missing entries.

Script additions made here: `frame:btn*N` holds a button N frames; `frame:2x` presses player 2's X only
(`1x` player 1 only). Two-player modes need `--set player2=2` (a second pad), or the main menu skips them.

Menu facts for scripts (turbo, nopad, no card): title "press X" from about frame 3200; X at 3600 opens the main menu.
The first down press after the menu opens moves the wheel 3 places (one player -> load saved game); later presses
move 1. Pad bytes are clean (checked with --log-sio), so this is the game's wheel, not input: check it by hand.
Main menu order: one player, two player, split two player, load saved game, view high scores, game options,
view credits, tutorial.

## What was fixed for this game

- recomp.py: a branch whose delay slot is not an instruction (data taken for code) gave C that did not compile.
- Pad driver (new 8002dde4, n2o 8007cdf4, and their delay loops) waits for the pad's acknowledge by counting loop
  turns: with the CPU assist halving instruction cost, 84% of polls timed out and the game said "please insert
  controller". These are `fullcost` in games/n2o.json, as are the libetc VSync wait loops (main 8001a59c,
  new 80027184, n2o 80071f34).
- CD audio: the runtime had a fixed 2-track table and ignored Play. Now cdrom.c has the real track list (from the
  .cue, or the .ccd with pregaps from the .sub), GetTN/GetTD/GetlocP answer from it, and Play streams the sectors to
  the SPU with autopause and reports.
- HLE BIOS: an event handler is now called with DeliverEvent's class and spec in a0/a1. N2O's music handler
  (n2o 8004cb54) checks a0 is the CD-ROM class before it sets the flag that starts the next track (8004cc34 picks it).

## Verified (scripted runs, screenshots, logs)

- Boot, FOX/Gremlin movie with sound, title, attract mode, main menu.
- One player race, game over, ship select, back to attract; tutorial; credits; high scores; game options.
- Two player (shared screen) and split-screen two player, to the high-score name entry.
- Music: every track plays to its end and the game moves on to the next (tracks 2 to 11, then round again).
- Memory card: options -> save set-up writes `BASLUS-00637` ("ok saved"); a fresh boot loads it ("ok done").
- No missing functions in any of these runs (RECOMP_DISCOVER=1).

## Sound crackle at intro scene changes (2026-12-12)

- Reported by hand: crackling for about 2 s after each intro scene change. The intro is the start of three movies
  (FOX.SXA, N2O.SXA, CRYSTAL.SXA); their XA sound, recorded with --wav, matches an independent decode of the disc
  (correlation 0.999), so the decoding was right.
- Cause: the Windows sound output (plat_win32.c, waveOut) had no reserve. Sound arrives at 44056 frames a second
  (735 a frame at 59.94 Hz) against the device's 44100, so its queue sat near empty and a slow frame left gaps.
  It now has the cushion and rate steering plat_sdl.c already had (target 3072 frames; logged underruns).
  Measured over a 40 s real-time intro: queue 2497 to 4180 frames, no underrun.
- spu.c: the CD/XA ring also waits for 0.1 s of sound after running empty (two 10 ms gaps at scene starts went).
- The quick switching itself: `skip_intro = always` (the old default, from Dave Mirra) presses Start during the
  start-up movies. The player new_80022350 takes Start only once the counter at 8005eb94 reaches 181 (about 3 s
  after power-on), so each logo was cut after 2 to 3 s, mid-sound. Default is now `after_first`: the first start
  plays all three to their end frames (16x16 marker; FOX 1291, N2O 1261, Crystal 1736 sectors), later starts skip.
  Checked in a fresh folder: run 1 full, run 2 skipped, intro_seen set. Existing settings files keep their value.
- Ruled out on the way: instant MDEC decoding (the player does not end on missed frames here; modelling decode time
  only made movies choppier, so it was not kept).
- Not checked by ear by me. Dave Mirra (dmrecomp) has the same plat_win32.c audio code.

## Widescreen (2026-12-11, not released)

- The GTE squeeze from dmrecomp widens the 3D. games/n2o.json adds: `hud_slot` 438 (the race list has 443 slots;
  3D up to 437, the HUD and help box from 438), `menu_backdrop` [10, 16] and `split_4x3`.
- N2O draws its HUD as sprites, which the runtime did not squeeze (Dave Mirra uses polygons). cmd_rect now squeezes
  a sprite in the flat part: the workers draw it column by column (rect_run, `sq`), so rows stay exact (drawn as a
  quad it gained a stray row under each digit). The GL renderer draws a rectangle with the same edges (gv_emit),
  which picks the same texels.
- The window shows each picture in the shape it was drawn in (gpu_kq_at: the squeeze of the drawing area last
  started in the shown rows), so the frame where widescreen comes on or goes off is not stretched or squeezed.
- Ship select and level select show a 3D model in the same 443-slot list, with the menu as 1000 sprites in slot 3:
  16 or more sprites drawn before slot 10 (counted in cmd_rect) keep the picture 4:3 (mem.c `g_ws_menu`). A race has none there.
- Split screen moves the drawing area (GP0 e3 left edge 0 and 256) between frames; with widescreen each view showed
  black gaps where the game leaves out scenery, so it stays 4:3 (`gpu_area_spread`, this frame against the one before).
- Checked by screenshots: 1P race 16:9 at 1x, 2x (software and GL renderer), 21:9 at 4x; title, main menu, ship and
  level select, name entry stay 4:3; split screen 4:3. With widescreen off, 14 to 15 race pictures match v0.1.0 exactly (after each change).
- Not checked: by hand; two player (shared screen) in widescreen; 16:10 and 32:9; the game culls objects by its
  own 4:3 view, so enemies may appear late at the far sides (no view-cone hook found for N2O). At 1x the squeezed
  HUD loses pixel columns (as in Dave Mirra); 2x or more is clean.

## Not verified / open

- Nothing played by hand yet: input feel, the 3-place jump of the menu wheel, sound balance, frame pacing.
- Track 11: the disc's table of contents puts it at 43:00:00, but the subchannel says track 10 until 43:30:08
  (sector 195608). A drive pauses where the subchannel changes track, and so does the runtime now (the .sub is read
  for this). So track 10 plays in full, and when the game asks for track 11 it gets the last 30 s of track 10, then
  moves on: track 11 is never heard, as on a console with this disc (assumed from the dump; not checked on hardware).
- "Load saved game" (game progress, not set-up) not tried with a save present; how progress is saved not found yet.
- Hi-res `scale=2`: a race renders correctly (screenshot). FSR: inherited from dmrecomp, not checked for this game.
- After the Codex review (2026-12-11): fixed track 10 cut short, cue PREGAP at a file start, Play overwriting an
  unread data sector, report timing, .cue file-name case on Linux, skipped tracks in a table, holds over 255 frames.
  The PREGAP and file-case paths were not run (no such image at hand).
- Launcher (2026-12-11): launcher/ from dmrecomp 8440012, one package n2o; Windows zip packed with
  `python -I launcher/mkrelease.py n2o <tag> <out> --python-dir <pinned embeddable Python 3.12.8>` (files from
  git HEAD). Checked from the unpacked zip with the compiler and project placed by hand: prepare from the CloneCD .img
  (77 files, about 10 s), run as RecompLauncher starts it (python/N2O Nitrous Oxide.exe), game closes when it ends.
  Not checked: a fresh setup that downloads the compiler and the project from a GitHub tag; RecompLauncher itself;
  a .cue or .chd through the launcher; Linux packages (need WSL, build_exe.sh).
- Repo: github.com/ADHD-TISM/N2O-Nitrous-Oxide-Recomp (public, created 2026-12-11).
