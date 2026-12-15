# Modern port status

Where n2orecomp stands against `docs/modern-port-checklist.md`.
Section numbers match the checklist. Status as of modern-port `711734e` (2026-12-15; first written at main `1f5a54e`, 2026-12-12, after v0.1.2), taken from the code and
`NOTES.md`. The runtime was copied from dmrecomp `8440012` (2026-12-11), so many rows match dmrecomp's
`docs/modern-port-status.md`; each row here was checked against the N2O code, and N2O-specific gaps are named.

| Mark | Meaning |
|------|---------|
| Done | Built and checked. |
| Partial | Some of the section exists. The "Missing" column lists the rest. |
| None | Not started. |
| Blocked | Not possible with the current design. |

## P0

| # | Section | Status | Have | Missing |
|---|---------|--------|------|---------|
| 1 | Settings menu | Partial | Overlay menu from dmrecomp (Escape, `back+start`), game pauses; live scale, filter, aspect, FSR, widescreen, fullscreen, volume, rumble, vsync; Undo changes, Reset to defaults, Card backup, Open log folder, Copy log, About (version and licences), Monitor, Exit game; Controls page with PlayStation names for pad controls; mouse moves and clicks in the menu | Nothing tried by hand on N2O (a hand-test sheet is in the local `work` folder, not in git); performance page; mouse buttons and `pad_menu` cannot be rebound in the menu; F10 skips 16:10, which the menu offers |
| 2 | Graphics API | Partial | Vulkan and OpenGL presentation (`renderer = auto`), GDI fallback; GPU renderers `gpu_gl.c` and `gpu_vk.c` (prototype, `gpu_gl = 1`, 2x and 4x only); the OpenGL one checked on N2O by screenshots of a 2x widescreen race | Vulkan GPU renderer not checked on N2O; D3D12; NVIDIA and Intel runs on N2O |
| 3 | Display and window | Partial | Windowed; fullscreen at the desktop size is borderless (Win32 and SDL), at another `fullscreen_size` it changes the display mode; window size; `vsync` (Vulkan and OpenGL); `monitor` by the monitor's own name (Windows; menu and launcher); version in the window title | VRR, adaptive vsync, frame cap, HDR |
| 4 | Resolution scaling | Partial | Internal 1x, 2x, 4x, 8x and `scale = match` (the smallest scale whose picture is as tall as the window shows it; shown as "fit" in the menu) on the CPU renderer and both GPU renderers (power of two only: the hi-res copy is indexed with masks); `scale_auto` (not with vsync on, not in turbo; with match it caps the scale for the session); output filters sharp (nearest), smooth (bilinear) and sharp bilinear (`filter = sharp_bilinear`, OpenGL and Vulkan; the software window shows it smooth); `integer_scale`; FSR 1 (EASU + RCAS, OpenGL and Vulkan); 2x checked by one race screenshot. 4x at 3440x1380 (window on the 3440x1440 monitor) holds 60 fps on a Ryzen 7 7800X3D + RX 7900 XTX: worst 60-frame race block 928 ms on the CPU renderer, 390 ms on the Vulkan GPU renderer (1001 = 60 fps, turbo run). 8x: CPU 1747 ms worst (drops to 4x with `scale_auto`), Vulkan GPU 272 ms. No seams in the HUD, help box or its text at 4x and 8x (screenshots) | Lines (GP0 0x40-0x5f) are drawn as blocks at every scale; 2D layers scaled apart from 3D (sprites, text and movies are enlarged as blocks, which keeps them free of seams); PGXP-style vertex precision; FSR on N2O unchecked; 8x and match not played by hand. Main item, see below |
| 5 | Widescreen | Partial | 16:9, 16:10, 21:9, 32:9 (setting, menu, F10, launchers); GTE squeeze; HUD sprites squeezed column by column; menus with a 3D model and split screen kept 4:3; shown shape follows the drawn shape (v0.1.1) | Hand play; two player (shared screen) widescreen; 16:10 and 32:9 not checked; the game culls by its 4:3 view (no view-cone hook found), so objects may appear late at the sides; FOV slider; HUD anchoring |
| 9 | Save files | Partial | Card slots 1 and 2 as `.mcd` images; RecompLauncher passes `--data`, so its saves sit outside the game folder; atomic write through `.tmp`, flushed (`_commit` on Windows, `fsync` elsewhere), then renamed; 3 rotating backups `.bak1` to `.bak3`; bad files renamed to `.bad`; restore from the menu; set-up save and load checked (NOTES) | Saves under the user profile when started without RecompLauncher (the project's own launcher keeps them in the game folder); "Load saved game" (progress) untried with a save; the 50-kill test; save states blocked (guest runs on the host stack) |
| 10 | Controllers | Partial | XInput pads, player 2, rumble, key and mouse remap, `pad_*` remap, `pad_menu`, `stick_deadzone`, SDL2 pads when `SDL2.dll` is beside the exe; PlayStation names in our menus and the launcher (DualShock plan 2026-12-14); pause in the menu when a player's pad is unplugged; GitHub Controller report form. N2O reads a digital pad (no 0x43 seen up to a race) | Hand test with 2 Xbox pads; a DualShock 4 or DualSense report; profiles, glyphs |
| 11 | Optimizations | Partial | CPU assist with `fullcost` loops for N2O's pad and VSync waits; worker threads for polygons and sprites; `--stats` | Frame-time graph; measured 99th percentile on N2O; hand check of frame pacing |
| 11 | Multithreaded rendering | Partial | Worker threads per row band at every scale (dmrecomp design); squeezed sprites go through the same workers | Game/render thread split; thread-count setting; sanitizer run |
| 13 | Skip intros | Done | `skip_intro = after_first` default (v0.1.2): run 1 plays FOX, N2O and Crystal Method to their end, run 2 skips them; `intro_seen` in the settings file | Movies from the game's own menus (credits, attract) not rechecked after the change |
| 14 | Disc handling | Partial | Serial check (the launcher looks for the game's executable, `SLUS_006.37`, on the disc) with a wrong-game message; CloneCD `.ccd/.img/.sub`, `.cue/.bin`; `.chd` converted to bin/cue by the launcher, with messages for some damaged images | Known-dump hash table (Redump) with region and revision; bad and modified dump messages |
| 15 | Logging and crashes | Partial | `last-run.log` and `previous-run.log`; crash folder with `crash.txt`, minidump (Windows only), settings and log, dialog; stall watchdog; `--crash-at` test option (checked: 0.16 MB dump, 16 MB after a stack overflow); "Open log folder", Copy log; `log_level = verbose`; `[version]` line; user folder written as `%USERPROFILE%` / `$HOME` | Linux path untested; Copy log's clipboard not tried by hand |
| 16 | Regression tests | Partial | `--script` (with N2O's held-button and player-2 additions), `--shot-every`, nopad, `tools/iterate.sh`; scripted runs of one player, two player and split screen (NOTES); `tools/cardtest.py`, `padtest.c`, `gltest.c`, `vktest.c`; `tools/golden.py` N2O scenarios (`boot`, `menus`, `race`, `race-16x9`, `race-21x9`, `race-4x`): recorded and checked with the internal picture (6 of 6 match; its 1x frames are the same as v0.1.2's; first recorded with the uncommitted vertex-precision build; race-4x re-recorded without it on 2026-12-15 (NOTES); 6 of 6 pictures match on `711734e`) | `tools/sweep.py` still knows only dmrecomp's games (`dmbmx`, `maxremix`); no `--window` (per-renderer) N2O goldens recorded; replays per mode |
| 17 | Config versioning | Done | `config_version` 3, step migration, backup, clamping (dmrecomp code, unchanged) | — |
| 18 | Licences | Partial | `LICENSE`; `third_party/rl_achievements`; `THIRD_PARTY_LICENSES.md` (what the repository holds, what the release zip holds, what setup downloads; the llvm-mingw and Python entries checked against their downloads; Vulkan MIT notice); About page in the menu | The SDL 2 and Zig entries checked against a download; the release zip lacks the expat and libmpdec notices (Python `.pyd` files) |

## P1

| # | Section | Status | Have | Missing |
|---|---------|--------|------|---------|
| 6 | Anti-aliasing | None | Supersampling through `scale` only | FXAA, SMAA, MSAA |
| 7 | ReShade | None | — | Depth buffer without HUD (needs the GPU renderer) |
| 12 | Audio | Partial | Master volume, SPU reverb, CD-DA music (tracks 2 to 11 from the image), XA; Windows output cushion and rate steering (v0.1.2) | Music and SFX buses, device picker |
| 13 | Quality-of-life | Partial | Fast-forward key, clean Exit, `skip_intro` (above), F12 screenshot of the window without the menu | Accessibility options |
| 19 | Packaging and updates | Done | RecompLauncher json, launcher builds from the disc and checks for project updates, Windows zip; v0.1.1 and v0.1.2 released, each with a fresh setup from the zip that downloaded the compiler and the tagged project | RecompLauncher itself not tried with N2O; Linux packages not built for N2O |
| 20 | Linux and Steam Deck | Partial | SDL front end, the launcher's native Linux build path, Steam Deck shortcut and Linux packaging scripts (all inherited) | Any Linux build or run of N2O |
| 21 | Input latency | None | — | Measurement, low-latency mode |
| 22 | Per-game patch database | Partial | `games/n2o.json`: `fullcost`, `hud_slot`, `menu_backdrop`, `split_4x3`, with notes (`fullcost_note`, `widescreen_note`) | Menu toggles |
| 23 | Texture replacement | None | — | Hashing, pack loader, dump mode |
| 24 | Localization | None | — | String files, fonts |

## P2

| # | Section | Status | Notes |
|---|---------|--------|-------|
| 8 | Ray tracing and GI | None | Needs the GPU renderer and world-space geometry from the GTE |
| 25 | Mod loader | None | — |
| 26 | Photo mode | None | — |
| 27 | Frame generation | None | Needs motion vectors and depth |
| 28 | Online play | Blocked | Rollback needs save states |
| 29 | Platform integration | None | Achievements code is present (`achievements.c`) but N2O has no list |

## Resolution scaling: what the renderer has now

- **CPU renderer** (`runtime/gpu.c`): draws console vram at 1x and, when the scale is 2, 4 or 8, a high-resolution copy
  `hv` of 1024S x 512S. Polygons are drawn at full resolution there; sprites and fills are drawn as S x S blocks per console
  pixel (squeezed sprites column by column). The size is a power of two because `HV()` wraps with masks.
- **GPU renderers** (`gpu_gl.c`, `gpu_vk.c`, `gpu_gl = 1`): the same picture on the graphics card at 2x, 4x or 8x, from a vram
  mirror and a decode shader; checked on dmrecomp, never on N2O.
- **Window picture** (`gfx_gl.c`, `gfx_vk.c`, `gfx.c`): sharp or smooth filter, `integer_scale`, FSR 1 with sharpness.
- **Scale fall-back**: `scale_auto` halves the scale (8, 4, 2, 1) when the game cannot keep up; a picture the backend cannot
  hold (memory, texture size) also steps down.
- **dmrecomp** has nothing newer for any of the missing items (8x, sharp-bilinear, separate 2D, PGXP): they are new work.
