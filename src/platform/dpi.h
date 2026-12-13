#pragma once
#include <windows.h>

namespace tiko {
// The manifest selects PerMonitorV2 on newer Windows and true/pm on older
// Windows 10. Resolve newer DPI helpers at runtime so 1507/1511 can still load.
inline UINT systemDpi() {
    using ReadDpi = UINT(WINAPI *)();
    static auto read =
        reinterpret_cast<ReadDpi>(GetProcAddress(GetModuleHandleW(L"user32.dll"), "GetDpiForSystem"));
    if (read)
        return read();
    HDC dc = GetDC(nullptr);
    UINT value = dc ? static_cast<UINT>(GetDeviceCaps(dc, LOGPIXELSX)) : 96;
    if (dc)
        ReleaseDC(nullptr, dc);
    return value ? value : 96;
}
inline UINT windowDpi(HWND hwnd) {
    using ReadDpi = UINT(WINAPI *)(HWND);
    static auto read =
        reinterpret_cast<ReadDpi>(GetProcAddress(GetModuleHandleW(L"user32.dll"), "GetDpiForWindow"));
    if (read) {
        UINT value = read(hwnd);
        return value ? value : systemDpi();
    }
    // GetDpiForMonitor predates Windows 10 and supplies effective per-monitor
    // DPI on the older systems that do not expose GetDpiForWindow.
    HMODULE module = LoadLibraryExW(L"shcore.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    UINT x = 0, y = 0;
    if (module) {
        using ReadMonitor = HRESULT(WINAPI *)(HMONITOR, int, UINT *, UINT *);
        auto monitor = reinterpret_cast<ReadMonitor>(GetProcAddress(module, "GetDpiForMonitor"));
        if (monitor)
            monitor(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), 0, &x, &y);
        FreeLibrary(module);
    }
    return x ? x : systemDpi();
}
} // namespace tiko
