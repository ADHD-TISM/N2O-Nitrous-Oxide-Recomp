# Third-party licences

What this project contains, ships in its release zip, or downloads during setup that is not its own, with its version
and licence. The project itself is under the MIT licence (`LICENSE`). No game code, game data or BIOS is included: the
player supplies the disc.

## In this repository (and so in every game built from it)

| Component | Version | Where | Licence | Licence text |
|-----------|---------|-------|---------|--------------|
| AMD FidelityFX Super Resolution 1 (EASU, RCAS), ported | FSR 1.0 (`ffx_fsr1.h`) | `runtime/gfx_gl.c`, `runtime/shaders/fsr_easu.frag`, `runtime/shaders/fsr_rcas.frag`; `runtime/gfx_vk_spv.c` is compiled from those shaders (`tools/shaders.py`) | MIT | The notice in `runtime/gfx_gl.c` (line 28) and at the head of each `fsr_*.frag` |
| Vulkan headers (Khronos), unmodified | v1.4.369 | `runtime/vulkan` | Apache-2.0 or MIT, per file (each file's SPDX line); used here under MIT | The MIT notice at the end of this file (`runtime/vulkan/LICENSE.md` only names the two licences and links to them); source in `runtime/vulkan/SOURCE.md` |
| font8x8_basic (Daniel Hepper's collection of the IBM VGA fonts) | — | `runtime/font8x8.h` | Public domain | — |
| Recomp Achievements SDK | commit faf094acdf1e (2026-11-12) | `third_party/rl_achievements` | Recomp Achievements License 1.0 | `third_party/rl_achievements/LICENSE`; source in `SOURCE.txt` |
| rcheevos (in the SDK) | eea6461f172d (2026-11-05, its `VERSION`) | `third_party/rl_achievements/third_party/rcheevos` | MIT | its `LICENSE` |
| MD5 by L. Peter Deutsch (in rcheevos) | — | `third_party/rl_achievements/third_party/rcheevos/src/util/md5.c`, `md5.h` | zlib-style (Aladdin Enterprises) | The notice at the head of `md5.c` |
| cJSON (in the SDK) | 1.7.19 | `third_party/rl_achievements/third_party/cjson` | MIT | its `LICENSE` |

## In the release zip

| Component | Version | Licence | Licence text |
|-----------|---------|---------|--------------|
| Python (embeddable package): runs the launcher and the code translator (`tools/recomp.py`) | 3.12.8 | PSF License 2; it also holds OpenSSL 3 (`libcrypto-3.dll`, `libssl-3.dll`; Apache-2.0), libffi (MIT), bzip2, SQLite (`sqlite3.dll`, public domain), Microsoft's Distributable Code (`vcruntime140.dll`, `vcruntime140_1.dll`), and libraries built into its `.pyd` files: xz (public domain or 0BSD), expat (MIT, in `pyexpat.pyd`) and libmpdec (BSD, in `_decimal.pyd`) | `THIRD_PARTY_NOTICES.txt` in the zip and `LICENSE.txt` in its `python` folder hold the PSF licence and the notices for Microsoft's code, bzip2, libffi, OpenSSL and Tcl/Tk. The expat and libmpdec notices are not in either file: they are on https://docs.python.org/3.12/license.html. The zip should carry them too (open item) |

## Downloaded by the launcher during setup (with the player's consent), never shipped in the zip

| Component | Version | When and what for | Licence |
|-----------|---------|-------------------|---------|
| llvm-mingw | 20261104 | Windows: builds the game on the player's machine; the MinGW-w64 runtime is linked into the game's exe, which stays on that machine | LLVM, lldb: Apache-2.0 with LLVM Exceptions (`LICENSE.TXT`). MinGW-w64 runtime: Zope Public License 2.1 (`x86_64-w64-mingw32/share/mingw32/COPYING`) with BSD, ISC/MIT-style and public-domain notices (`x86_64-w64-mingw32/share/mingw32/COPYING.MinGW-w64-runtime.txt`). winpthreads: MIT and BSD-3-Clause (`x86_64-w64-mingw32/share/mingw32/COPYING.winpthreads.txt`); not linked into the game today (its threads and locks are Win32 ones), listed in case a build adds `-pthread`. Also bundled: busybox (GPL-2.0), make (GPL-3.0), gendef (GPL-3.0), widl (its `share/widl/COPYING.txt`), Python 3.14 with libffi (PSF, MIT) |
| SDL 2 | 2.30.9 | Windows: `SDL2.dll` for gamepads, put beside the game with `README-SDL.txt`. Linux without a system C compiler or without `sdl2-config`: SDL's header files only, to build; the SDL library the game uses there is the system's | zlib (named in `README-SDL.txt`) |
| Zig | 0.17.1 | Linux, only when the system has no C compiler or no SDL2 development files (`sdl2-config`): builds the game | Zig: MIT. It bundles LLVM, Clang and LLD (Apache-2.0 with LLVM Exceptions) and C library sources and headers (musl: MIT; glibc: LGPL-2.1 or later), parts of which `zig cc` builds into the game; see the download |
| Python (embeddable package) | 3.12.8 | Only for a launcher built with PyInstaller on Windows (`launcher/build_exe.sh`); a release zip made by `launcher/mkrelease.py` ships Python itself instead | As in the zip above |

The llvm-mingw entries were checked against the licence files in its 20261104 download, and the Python entries against
the `LICENSE.txt` of the embeddable package the release script pins (which lacks the expat and libmpdec notices, as
said above). The SDL 2 and Zig entries were not checked against
a download. The files that come with each download are the binding text.

## If a game exe is ever shipped

A game exe holds everything in the first table: FSR 1, rcheevos, MD5, cJSON and the Recomp Achievements SDK (whose
licence has conditions for games), plus the MinGW-w64 runtime. Ship their notices with it (the files named above, the
Vulkan MIT notice below and `COPYING.MinGW-w64-runtime.txt`; `COPYING.winpthreads.txt` too if a build links it), and
`README-SDL.txt` with `SDL2.dll`.

## Linux packages (not yet built for N2O)

The Linux launcher is a PyInstaller program (`launcher/build_exe.sh`). It bundles Python (PSF License), Tcl/Tk for its
window (Tcl/Tk licence, BSD style) and shared libraries of the build system; PyInstaller's bootloader is under the GPL
with an exception that allows any program to use it. With `APPIMAGE_RUNTIME`, `launcher/release.sh` puts the AppImage
type2-runtime in front (MIT; it links libfuse3, LGPL-2.1, with squashfuse and zstd). The Linux `.tar.xz` and AppImage
carry no notices file yet: they need one before they ship.

## Not included

- ReShade, DLSS, XeSS and FSR 2/3 are not part of this project.
- CHD discs are read with Python's own `lzma` and `zlib` and the launcher's own FLAC decoder: nothing more is downloaded for them.

## Vulkan headers: MIT notice

Copyright 2014-2026 The Khronos Group Inc. (`vk_platform.h`)
Copyright 2015-2026 The Khronos Group Inc. (the other headers)

Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated
documentation files (the "Software"), to deal in the Software without restriction, including without limitation the
rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit
persons to whom the Software is furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all copies or substantial portions of the
Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE
WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR
OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
