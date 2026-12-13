# Third-party notices

Tiko's original code is licensed under the MIT license in the root `LICENSE` file. Third-party modules and runtimes retain their original licenses listed below.

## desktop-clock

This product includes code from [bnayahu/desktop-clock](https://github.com/bnayahu/desktop-clock).

- Copyright 2026 Jonathan Bnayahu.
- License: Apache License, Version 2.0. Full text: `third_party/desktop-clock/LICENSE` (source), `licenses/desktop-clock.txt` (binary bundles).
- Pinned revision: `c9770e81278a729df0944dd644028c84fddec671`.
- Included modules: `window_pos.{h,cpp}`, `world_clock.{h,cpp}`, `world_format.{h,cpp}`.
- Modifications, if any, are listed in `third_party/desktop-clock/MODIFICATIONS.md` and marked in the modified source files.

The modules supply monitor position validation, Windows time zone enumeration/conversion and clock text formatting. Tiko's domain model, application orchestration, theme renderers and studio interface are new code. This is not a fork of DeskTick or Rainmeter and does not bundle their code, assets or binaries.

## llvm-mingw runtime

Portable builds produced by `scripts/build.ps1` statically link the C++ and compiler runtime distributed with [llvm-mingw](https://github.com/mstorsjo/llvm-mingw). The toolchain's license files are included in binary packages under `licenses/`. LLVM libc++/libc++abi/compiler-rt are offered under Apache-2.0 with LLVM exceptions; MinGW-w64 includes its own notices. UCRT and Win32/Direct2D/DirectWrite are Windows system facilities.

No third-party fonts, photographs, proprietary clock assets or network services are bundled. Clock artwork is drawn using vector primitives and fonts already installed on Windows.
