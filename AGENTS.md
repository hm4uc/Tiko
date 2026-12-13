# Tiko

Native C++17 desktop application for Windows 10/11, x64/x86/ARM64.

- Performance takes priority. No embedded browser, networking, backend, permanent animation loop or additional UI runtime.
- Keep domain behavior in `src/domain` free from Windows headers and OS calls. Pass elapsed time into timers.
- Windows integration and persistence belong in `src/platform`; window lifecycle and composition belong in `src/application.*`; rendering and input belong in `src/presentation`.
- Persist stable theme IDs; never persist catalog indexes or HWND values.
- Do not introduce dependencies without checking license, binary size and idle CPU/memory cost.
- Preserve upstream notices; document modifications in `third_party/desktop-clock/MODIFICATIONS.md` and each modified file.
- Verify with `powershell -ExecutionPolicy Bypass -File scripts/build.ps1 -Architecture all -Test` (ARM64 runtime tests need an ARM64 host).
- Do not claim runtime compatibility or performance for an untested OS/architecture. Keep actual measurements and outstanding checks in `docs/VALIDATION.md`.
- Do not commit generated build output, local settings, screenshots containing personal desktop content, or toolchains.
