# Third-party licences

What this project contains, ships in its release zip, or downloads during setup that is not its own, with its version
and licence. The project itself is under the MIT licence (`LICENSE`). No game code, game data or BIOS is included: the
player supplies the disc.

## In this repository (and so in every game built from it)

| Component | Version | Where | Licence | Licence text |
|-----------|---------|-------|---------|--------------|
| AMD FidelityFX Super Resolution 1 (EASU, RCAS), ported | FSR 1.0 (`ffx_fsr1.h`) | `runtime/gfx_gl.c`, `runtime/shaders/fsr_easu.frag`, `runtime/shaders/fsr_rcas.frag`; `runtime/gfx_vk_spv.c` is compiled from those shaders (`tools/shaders.py`) | MIT | The notice in `runtime/gfx_gl.c` (line 28) and at the head of each `fsr_*.frag` |
| Vulkan headers (Khronos), unmodified | v1.4.369 | `runtime/vulkan` | Apache-2.0 or MIT | `runtime/vulkan/LICENSE.md`; source in `runtime/vulkan/SOURCE.md` |
| font8x8_basic (Daniel Hepper's collection of the IBM VGA fonts) | — | `runtime/font8x8.h` | Public domain | — |
| Recomp Achievements SDK | commit faf094acdf1e (2026-11-12) | `third_party/rl_achievements` | Recomp Achievements License 1.0 | `third_party/rl_achievements/LICENSE`; source in `SOURCE.txt` |
| rcheevos (in the SDK) | eea6461f172d (2026-11-05, its `VERSION`) | `third_party/rl_achievements/third_party/rcheevos` | MIT | its `LICENSE` |
| MD5 by L. Peter Deutsch (in rcheevos) | — | `third_party/rl_achievements/third_party/rcheevos/src/util/md5.c`, `md5.h` | zlib-style (Aladdin Enterprises) | The notice at the head of `md5.c` |
| cJSON (in the SDK) | 1.7.19 | `third_party/rl_achievements/third_party/cjson` | MIT | its `LICENSE` |

## In the release zip

| Component | Version | Licence | Licence text |
|-----------|---------|---------|--------------|
| Python (embeddable package): runs the launcher and the code translator (`tools/recomp.py`) | 3.12.8 | PSF License 2; it also holds OpenSSL 3 (`libcrypto-3.dll`, `libssl-3.dll`; Apache-2.0), libffi (MIT), SQLite (public domain), bzip2, xz and expat (built into its `.pyd` files), and Microsoft's Distributable Code (`vcruntime140.dll`, `vcruntime140_1.dll`) | `THIRD_PARTY_NOTICES.txt` in the zip, and `LICENSE.txt` in its `python` folder (all of the above) |

## Downloaded by the launcher during setup (with the player's consent), never shipped in the zip

| Component | Version | When and what for | Licence |
|-----------|---------|-------------------|---------|
| llvm-mingw | 20261104 | Windows: builds the game on the player's machine; the MinGW-w64 runtime is linked into the game's exe, which stays on that machine | LLVM, lldb: Apache-2.0 with LLVM Exceptions (`LICENSE.TXT`). MinGW-w64 runtime: Zope Public License 2.1 (`x86_64-w64-mingw32/share/mingw32/COPYING`) with BSD, ISC/MIT-style and public-domain notices (`COPYING.MinGW-w64-runtime.txt`). Also bundled: busybox (GPL-2.0), make (GPL-3.0), gendef (GPL-3.0), widl (its `share/widl/COPYING.txt`), Python 3.14 with libffi (PSF, MIT) |
| SDL 2 | 2.30.9 | Windows: `SDL2.dll` for gamepads, put beside the game with `README-SDL.txt`. Linux without a system C compiler: SDL's header files only, to build; the SDL library the game uses there is the system's | zlib (named in `README-SDL.txt`) |
| Zig | 0.17.1 | Linux, only when the system has no C compiler: builds the game | Zig: MIT. It bundles LLVM, Clang and LLD (Apache-2.0 with LLVM Exceptions) and C library sources and headers (musl: MIT; glibc: LGPL-2.1 or later), parts of which `zig cc` builds into the game; see the download |
| Python (embeddable package) | 3.12.8 | Only for a launcher built with PyInstaller on Windows (`launcher/build_exe.sh`); a release zip made by `launcher/mkrelease.py` ships Python itself instead | As in the zip above |

The llvm-mingw entries were checked against the licence files in its 20261104 download, and the Python entries against
the `LICENSE.txt` of the embeddable package the release script pins. The SDL 2 and Zig entries were not checked against
a download. The files that come with each download are the binding text.

## If a game exe is ever shipped

A game exe holds everything in the first table: FSR 1, rcheevos, MD5, cJSON and the Recomp Achievements SDK (whose
licence has conditions for games), plus the MinGW-w64 runtime. Ship their notices with it (the files named above, and
`COPYING.MinGW-w64-runtime.txt`), and `README-SDL.txt` with `SDL2.dll`.

## Linux packages (not yet built for N2O)

The Linux launcher is a PyInstaller program (`launcher/build_exe.sh`). It bundles Python (PSF License), Tcl/Tk for its
window (Tcl/Tk licence, BSD style) and shared libraries of the build system; PyInstaller's bootloader is under the GPL
with an exception that allows any program to use it. With `APPIMAGE_RUNTIME`, `launcher/release.sh` puts the AppImage
type2-runtime in front (MIT; it links libfuse3, LGPL-2.1, with squashfuse and zstd). The Linux `.tar.xz` and AppImage
carry no notices file yet: they need one before they ship.

## Not included

- ReShade, DLSS, XeSS and FSR 2/3 are not part of this project.
