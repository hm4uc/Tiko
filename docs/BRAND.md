# Tiko brand and demo assets

[Back to README](../README.md)

## One mark, all surfaces

The mark is a dark clock inside a lime rounded square. Its source is [resources/brand/tiko.svg](../resources/brand/tiko.svg). Shapes use a 64×64 viewBox with transparent padding, rounded hand ends and two colors:

| Color | Hex | Use |
| --- | --- | --- |
| Lime | `#B6F36A` | Tile / brand accent |
| Forest | `#20311D` | Dial and hands |

`scripts/generate-brand.ps1` reads the SVG geometry and produces:

- `resources/tiko.ico`: 16, 20, 24, 28, 32, 40, 48, 64, 96, 128, 192 and 256 px; alpha transparency at every size. Small images use 32-bit DIB with AND masks; 64 px and larger use PNG compression.
- `src/presentation/brand.h`: the same shapes rendered by Direct2D in Studio, with no SVG runtime.
- `docs/assets/tiko.png`: the 512 px transparent README logo.

Edit the SVG, then regenerate the outputs. Do not draw an independent replacement in Studio or edit the generated header by hand. The script deliberately supports only the rect, circle and polyline shapes used by this mark.

```powershell
powershell -ExecutionPolicy Bypass -File scripts/generate-brand.ps1
```

The app caches owned HICON handles by requested pixel size. Studio sets separate small/large window icons and refreshes them on DPI changes. The tray requests the small system-DPI size and refreshes on display/settings changes and Explorer restart. EXE resources, title bar, Alt+Tab, taskbar and tray all use the same ICO resource.

Microsoft documents [multi-size Windows icons](https://learn.microsoft.com/en-us/windows/win32/uxguide/vis-icons) and [LoadImage size/ownership rules](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-loadimagew). No global icon cache deletion or Explorer restart is required by the generator.

## Documentation media

| Asset | How it is made |
| --- | --- |
| `gallery.png` | Six faces rendered with the production Canvas at a fixed sample time |
| `flip.gif` | Production FlipClock + FlipRenderer, 100 frames at 25 fps, including 12:59:59 → 13:00:00 |
| `studio.png` | Actual Studio client-area capture from an isolated English demo profile |

Regenerate gallery/GIF with the pinned Windows toolchain and FFmpeg installed:

```powershell
powershell -ExecutionPolicy Bypass -File scripts/generate-demo.ps1
```

FFmpeg is a documentation tool only; it is not linked or shipped with Tiko. Raw frames stay in ignored `build/`. The renderer source is [scripts/render-demo.cpp](../scripts/render-demo.cpp). It uses injected sample time and does not open personal settings or capture the desktop.

Capture Studio with `scripts/verify-brand.ps1 -CaptureStudio`. It pauses the active Tiko instance, uses a separate profile, crops to the app client area and restores the previous instance. Review the image before committing. Personal wallpaper and settings screenshots must stay outside Git.

The original Tiko artwork and scripts use the repository's MIT license. Clock artwork retains the source renderer's notices where applicable.

## README references

The README's product-first introduction, visual demo, practical installation path and separate contributor guide were informed by [PowerToys](https://github.com/microsoft/PowerToys), [Lively](https://github.com/lively-community/lively), [TranslucentTB](https://github.com/TranslucentTB/TranslucentTB) and [GPUI](https://github.com/zed-industries/gpui). Text, screenshots and logo artwork are Tiko's own; no assets from those repositories are bundled.
