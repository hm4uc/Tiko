# Contributing to Tiko

Thanks for helping improve Tiko. Reports from Windows versions, architectures and DPI combinations we have not tested are particularly useful.

## Report a bug or suggest a feature

Use the [issue forms](https://github.com/hm4uc/Tiko/issues/new/choose). For a bug, include the app revision, Windows build, architecture, scaling/monitor layout and a small set of reproduction steps. Describe expected and actual behavior. Review screenshots and settings before attaching them; use a minimal demo profile where possible.

For a feature, describe the problem and a concrete example. Consider idle CPU, memory, native Windows compatibility and ease of use alongside appearance.

## Build

```powershell
powershell -ExecutionPolicy Bypass -File scripts/bootstrap.ps1
powershell -ExecutionPolicy Bypass -File scripts/build.ps1 -Architecture all -Test
```

Use `-Architecture x64` for a quicker local iteration; run all targets before submitting code changes. ARM64 runtime tests require an ARM64 Windows device. `-Package` creates portable ZIPs and checksums.

MSVC/CMake is an alternate configuration, not yet validated on the development machine:

```powershell
cmake -S . -B build/msvc-x64 -A x64
cmake --build build/msvc-x64 --config Release
ctest --test-dir build/msvc-x64 -C Release --output-on-failure
```

## Keep the boundaries clear

- `src/domain`: OS-free models and rules. Pass time into state machines.
- `src/platform`: Windows time, monitors, icons and persistence.
- `src/application.*`: composition and window lifecycle.
- `src/presentation`: rendering, layout and input.

Performance is the first constraint. Avoid a browser runtime, network polling, permanently running animation timers or new dependencies without a concrete need. Reuse text formats and sized resources. Keep stable theme IDs and preserve upstream notices. [Architecture](docs/ARCHITECTURE.md) explains the existing seams.

## Validate the behavior you change

Core and render checks run with `-Test`. Add meaningful regression coverage for logic or lifecycle bugs. A documentation-only change usually needs link/media review rather than a new automated test.

For UI work, use isolated configurations:

```powershell
# Close Tiko first for these two scripts.
powershell -ExecutionPolicy Bypass -File scripts/verify-ui.ps1
powershell -ExecutionPolicy Bypass -File scripts/verify-recovery.ps1

# These scripts pause and restore the running instance.
powershell -ExecutionPolicy Bypass -File scripts/verify-responsive.ps1
powershell -ExecutionPolicy Bypass -File scripts/verify-brand.ps1
powershell -ExecutionPolicy Bypass -File scripts/verify-flip.ps1 -Seconds 20
```

Check actual desktop pixels for desktop integration changes; a successful Win32 call alone is insufficient. [Validation](docs/VALIDATION.md) records what has been tested and what still needs hardware. Run `scripts/benchmark.ps1` when behavior may affect CPU/memory; report the binary hash and distinguish one-core CPU from whole-machine CPU.

## Submit a pull request

Describe the concrete problem, resulting behavior and relevant validation. Include a screenshot/GIF for visible changes and identify untested platforms. Keep each PR focused, and preserve the MIT license and third-party notices.

Do not commit builds, toolchains, settings, credentials or personal desktop screenshots. Documentation assets belong in `docs/assets`; see [Brand and demo generation](docs/BRAND.md) to regenerate them.
