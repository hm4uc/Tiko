<p align="center">
  <img src="docs/assets/tiko.png" width="88" height="88" alt="Tiko icon">
</p>
<h1 align="center">Tiko</h1>
<p align="center"><strong>A little time. A lot of you.</strong><br>Native desktop clocks, focus timers, and alarms for Windows.</p>
<p align="center">
  <a href="https://github.com/hm4uc/Tiko/actions/workflows/build.yml"><img src="https://github.com/hm4uc/Tiko/actions/workflows/build.yml/badge.svg" alt="Windows builds"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-MIT-B6F36A?labelColor=20311D" alt="License: MIT"></a>
  <a href="#compatibility"><img src="https://img.shields.io/badge/Windows-10%20%2F%2011-0078D4" alt="Windows 10 and 11"></a>
  <img src="https://img.shields.io/badge/C%2B%2B-17-20311D" alt="C++17">
</p>
<p align="center"><strong>English</strong> · <a href="README.vi.md">Tiếng Việt</a></p>
<p align="center"><a href="#quick-start">Quick start</a> · <a href="#features">Features</a> · <a href="#build-from-source">Build</a> · <a href="docs/USAGE.md">Docs</a></p>

![Six Tiko clock faces rendered by Tiko: Flip Noir, Alpine, Still, Wordplay, Nixie Lab and After Hours](docs/assets/gallery.png)

Tiko places lightweight clock widgets directly on your **existing wallpaper**. Built with **C++17, Win32, Direct2D, and DirectWrite**—it runs 100% offline with no account, telemetry, embedded browser, or background service.

## Features

| Design & Customization | Productivity & Desktop Control |
| --- | --- |
| **24 faces, 10 styles** — Flip, Analog, Digital, Word, Nixie, Cyberpunk, Orbit, Terminal, Stack, and Day Progress | **World clocks** — up to 32 independent widgets with DST-aware Windows time zones |
| **Per-widget styling** — custom font, accent color, opacity, seconds, 12/24-hour clock, custom label, and **9 localized date formats** | **Focus timers & alarms** — Pomodoro, countdown, stopwatch with session laps, plus up to 32 daily/one-off alarms with 5-min snooze & mute |
| **True transparent mode** — hides outer cards cleanly, cutting out Flip card hinges and floating dials | **Desktop integration** — drag to move/resize, right-click face & date menus, position lock, click-through, and optional always-on-top |
| **Synchronized Flip** — 420 ms shared timeline with perspective and shadow on changing cards; respects Windows animation settings | **Responsive Studio** — searchable gallery, dark/light theme, English/Vietnamese UI, atomic Unicode INI, `.bak` import/export, and `Ctrl+Alt+T` / `Ctrl+Alt+L` recovery |

<p align="center"><img src="docs/assets/flip.gif" width="600" height="450" alt="Tiko flip clock: 12:59:59 rolls to 13:00:00 with all three cards flipping together"></p>

*Gallery and GIF are rendered directly by Tiko's production renderer using fixed sample times.*

<details>
<summary><strong>Studio preview</strong></summary>

![Tiko Studio: gallery, face preview and desktop controls](docs/assets/studio.png)

*Captured from Tiko Studio using an isolated demo profile.*

</details>

## Quick start

Portable builds are available in [Windows build artifacts](https://github.com/hm4uc/Tiko/actions/workflows/build.yml) (preview stage; GitHub sign-in is required to download artifacts).

1. Download and extract the artifact for your Windows architecture, then extract the inner `tiko-0.1.0-windows-*.zip`.
2. Run **Tiko.exe** → pick a face → **Add to desktop** → **View desktop**.
3. Right-click any widget for quick actions, or close Studio to keep clocks running in the system tray (**Quit** in the tray menu exits completely).

| Device | Artifact | Portable ZIP |
| --- | --- | --- |
| Intel / AMD 64-bit | `tiko-windows-x64` | `tiko-0.1.0-windows-x64.zip` |
| 32-bit Windows / WOW64 | `tiko-windows-x86` | `tiko-0.1.0-windows-x86.zip` |
| ARM64 | `tiko-windows-arm64` | `tiko-0.1.0-windows-arm64.zip` |

No installer, .NET, or Visual C++ Redistributable is required. Builds are unsigned and ship with a SHA-256 checksum and license notices.

## Compatibility

| Platform | Status |
| --- | --- |
| Windows 11 x64 | Runtime, desktop pixels, responsive UI, and animation tested |
| x86 on Windows 11 x64 | Runtime tested through WOW64 |
| Windows 10 x64 / x86 / ARM64 | Targeted; runtime verification still needed |
| Windows 11 ARM64 | Cross-compiled; requires an ARM64 device for runtime tests |

Windows 7/8 are not supported. Clocks redraw only on minute/second boundaries and pause flip timers between ticks. See [Usage guide](docs/USAGE.md), [Validation](docs/VALIDATION.md), and [Benchmark data](docs/benchmarks.json) for tested measurements and documented gaps.

## Build from source

Requires Windows with Git and PowerShell 5.1+:

```powershell
git clone https://github.com/hm4uc/Tiko.git
cd Tiko
powershell -ExecutionPolicy Bypass -File scripts/bootstrap.ps1
powershell -ExecutionPolicy Bypass -File scripts/build.ps1 -Architecture all -Test -Package
```

`bootstrap.ps1` fetches a pinned, SHA-256-verified **llvm-mingw UCRT** toolchain. Outputs go to `build/<arch>/` and portable ZIPs to `dist/`. See [CONTRIBUTING.md](CONTRIBUTING.md), [Architecture](docs/ARCHITECTURE.md), and [Brand & demo assets](docs/BRAND.md).

## License & credits

Licensed under [MIT](LICENSE). Reused modules from **desktop-clock** retain their Apache-2.0 notices; see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for upstream revisions and modifications.
