# Using Tiko

[Back to README](../README.md) · [Tiếng Việt](../README.vi.md)

## Your first clock

1. Open **Discover**, select a face and choose **Add to desktop**.
2. Choose **View desktop** to see the clock over your current wallpaper.
3. Open **My widgets**, edit a widget and choose **Save changes**.

Other apps can cover desktop clocks. Enable **Always on top** on a widget if you want it visible over apps.

Drag a widget's body to move it, or drag its edges/corners to resize it. Right-click for its menu. Double-click a clock to open its editor; double-click a timer to start/pause it. Position lock and click-through are independent settings.

Closing Studio hides it to the notification area. The clocks keep running. Use **Quit Tiko** in the tray menu to exit completely.

## Keyboard shortcuts

| Shortcut | Action |
| --- | --- |
| Ctrl+Alt+T | Open Studio globally, if the hotkey is available |
| Ctrl+Alt+L | Unlock all widgets, disable click-through and open Studio |
| Tab, Enter / Space | Navigate and activate visible Studio items |
| F1 | Quick guide |
| Ctrl+N | Add a clock using the selected face |
| Ctrl+, | Settings |
| Ctrl+S | Save the editor when the main window has focus |
| Ctrl+Space | Start/pause the timer on Focus & timers when the main window has focus |
| Ctrl+Enter | Add an alarm on Alarms when the main window has focus |
| Ctrl+F | Focus Discover search |
| Escape | Hide Studio when the main window has focus |

If another app owns a global hotkey, use the tray menu instead. **Unlock / Recover all widgets** restores access to locked or click-through widgets.

## Clock styles and appearance

The catalog contains 24 variants of ten face families. Each widget has its own font, accent, opacity, time zone, display options, and **9 localized date formats** (available in **My widgets** and the widget right-click menu).

Flip uses equal hours/minutes/seconds cards when seconds are enabled. Only fields that change animate, sharing a 420 ms timeline. Windows' client-area animation preference is respected; library previews remain static.

The transparent option removes the outer panel, cuts out Flip card hinges cleanly, and hides Alpine's rectangular mountain backdrop so dials float over your wallpaper. Word Clock uses English in five-minute steps, with four dots for remaining minutes. Nixie uses a vector illustration.

## Focus timers and alarms

In **Focus & timers**, create a timer, choose Pomodoro, countdown or stopwatch, apply the duration and start it. Pomodoro has configurable work/short/long breaks; every fourth work round uses a long break. Stopwatch lap history lasts for the current app session.

Running timers restore from their saved time snapshot after relaunch. Stopwatch includes time while Tiko was closed; countdown subtracts elapsed time. After a long interruption, Pomodoro advances at most one phase, avoiding a backlog of alerts.

Alarms follow the Windows system time, independently of widget time zones. Tiko must be running and the PC must be awake. It does not wake the PC or replay missed alarms. Windows Do Not Disturb can suppress notifications. Snooze postpones an alarm by five minutes.

## Settings and startup

Settings stay in `%LOCALAPPDATA%\Tiko\settings.ini`. There is no database or online account. Export/import is available in Settings; importing creates a `.bak` copy before replacing an existing valid configuration.

Startup is opt-in and uses `HKCU\Software\Microsoft\Windows\CurrentVersion\Run\Tiko`. It is never enabled automatically on first launch.

```powershell
.\Tiko.exe --background               # Widgets and tray only
.\Tiko.exe --portable                 # settings.ini next to the EXE; needs write access
.\Tiko.exe --config "D:\my-setup.ini" # A separate settings file
.\Tiko.exe --quit                     # Exit the running Tiko instance
```

One instance runs per Windows session. Opening Tiko again brings the existing Studio forward. To reset, quit Tiko and remove its settings file; export a backup first if you want to keep your setup.

## Compatibility and troubleshooting

- Clock missing behind an app: use **View desktop**, or enable **Always on top**.
- Widget inaccessible after changing monitors: use the tray recovery action or Ctrl+Alt+L.
- Flip updates without motion: check Windows' animation setting.
- A future or unsupported settings version is rejected and preserved rather than overwritten. Import a valid backup to resume saving.

See [Validation](VALIDATION.md) for tested systems and outstanding checks. To report a problem, include the Windows build, app architecture, monitor scaling and steps to reproduce it in a [bug report](https://github.com/hm4uc/Tiko/issues/new/choose).
