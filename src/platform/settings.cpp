#include "settings.h"
#include "../../third_party/desktop-clock/window_pos.h"
#include "../../third_party/desktop-clock/world_clock.h"
#include "desktop.h"
#include <cwchar>
#include <limits>
#include <shlobj.h>

namespace tiko {
const std::vector<TimeZoneOption> &availableTimeZones() {
    static const std::vector<TimeZoneOption> entries = [] {
        TimeZoneEntry all[256]{};
        int n = EnumerateTimeZones(all, 256);
        std::vector<TimeZoneOption> result;
        result.reserve(static_cast<size_t>(n));
        for (int i = 0; i < n; ++i)
            result.push_back({all[i].keyName, all[i].displayName});
        return result;
    }();
    return entries;
}
namespace {
BOOL CALLBACK findDesktopHost(HWND hwnd, LPARAM data) {
    if (FindWindowExW(hwnd, nullptr, L"SHELLDLL_DefView", nullptr)) {
        *reinterpret_cast<HWND *>(data) = hwnd;
        return FALSE;
    }
    return TRUE;
}
} // namespace
HWND desktopHost() {
    HWND host = nullptr;
    EnumWindows(findDesktopHost, reinterpret_cast<LPARAM>(&host));
    return host;
}
int64_t unixSeconds() {
    FILETIME ft;
    GetSystemTimeAsFileTime(&ft);
    ULARGE_INTEGER t;
    t.LowPart = ft.dwLowDateTime;
    t.HighPart = ft.dwHighDateTime;
    return static_cast<int64_t>(t.QuadPart / 10000000ULL) - 11644473600LL;
}
std::wstring settingsPath(bool portable) {
    wchar_t path[MAX_PATH]{};
    if (portable) {
        GetModuleFileNameW(nullptr, path, MAX_PATH);
        auto p = wcsrchr(path, L'\\');
        if (p)
            *p = 0;
    } else {
        SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, SHGFP_TYPE_CURRENT, path);
        wcscat_s(path, L"\\Tiko");
        CreateDirectoryW(path, nullptr);
    }
    return std::wstring(path) + L"\\settings.ini";
}
namespace {
struct PositionContext {
    Widget *widget;
    bool visible = false;
};
BOOL CALLBACK checkMonitor(HMONITOR monitor, HDC, LPRECT, LPARAM data) {
    auto *ctx = reinterpret_cast<PositionContext *>(data);
    MONITORINFO info{sizeof(info)};
    GetMonitorInfoW(monitor, &info);
    ScreenBounds bounds{info.rcWork.left, info.rcWork.top, info.rcWork.right - info.rcWork.left,
                        info.rcWork.bottom - info.rcWork.top};
    auto &w = *ctx->widget;
    if (IsPositionRestorable(w.x, w.y, w.width, w.height, bounds))
        ctx->visible = true;
    return TRUE;
}
std::wstring get(const std::wstring &path, const std::wstring &section, const wchar_t *key,
                 const wchar_t *fallback = L"") {
    wchar_t out[1024]{};
    GetPrivateProfileStringW(section.c_str(), key, fallback, out, 1024, path.c_str());
    return out;
}
int64_t number(const std::wstring &path, const std::wstring &sec, const wchar_t *key, int64_t fallback,
               int64_t lo, int64_t hi) {
    auto s = get(path, sec, key);
    if (s.empty())
        return fallback;
    wchar_t *end = nullptr;
    auto value = _wcstoi64(s.c_str(), &end, 10);
    if (end == s.c_str() || *end != 0)
        return fallback;
    return std::clamp(value, lo, hi);
}
bool flag(const std::wstring &p, const std::wstring &s, const wchar_t *k, bool d) {
    return number(p, s, k, d, 0, 1) != 0;
}
} // namespace
bool loadSettings(const std::wstring &path, Settings &out, std::wstring &error) {
    error.clear();
    Settings s;
    s.vietnamese = PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_VIETNAMESE;
    if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES) {
        out = s;
        return true;
    }
    WritePrivateProfileStringW(nullptr, nullptr, nullptr, path.c_str());
    if (number(path, L"Tiko", L"Version", 0, 0, 999) != 1) {
        error = L"Unsupported or invalid Tiko configuration version.";
        return false;
    }
    s.vietnamese = flag(path, L"Tiko", L"Vietnamese", s.vietnamese);
    s.dark = flag(path, L"Tiko", L"Dark", true);
    s.quiet = flag(path, L"Tiko", L"Quiet", false);
    const int count = static_cast<int>(number(path, L"Tiko", L"Widgets", 0, 0, 32));
    auto now = static_cast<int64_t>(GetTickCount64());
    for (int i = 0; i < count; ++i) {
        std::wstring section = L"Widget" + std::to_wstring(i);
        Widget w;
        w.id = s.nextId++;
        w.theme = themeById(get(path, section, L"Theme", L"flip-noir")).id;
        w.zone = get(path, section, L"Zone");
        if (!w.zone.empty()) {
            SYSTEMTIME test{};
            if (!GetZoneTime(w.zone.c_str(), &test))
                w.zone.clear();
        }
        w.label = get(path, section, L"Label");
        w.font = get(path, section, L"Font", L"Segoe UI");
        w.dateFormat = dateFormatById(get(path, section, L"DateFormat", L"weekday-month")).id;
        w.x = static_cast<int>(number(path, section, L"X", 100, -100000, 100000));
        w.y = static_cast<int>(number(path, section, L"Y", 100, -100000, 100000));
        w.width = static_cast<int>(number(path, section, L"Width", 360, widgetMinWidth, widgetMaxWidth));
        w.height = static_cast<int>(number(path, section, L"Height", 220, widgetMinHeight, widgetMaxHeight));
        w.opacity = static_cast<int>(number(path, section, L"Opacity", 255, 50, 255));
        w.seconds = flag(path, section, L"Seconds", false);
        w.date = flag(path, section, L"Date", true);
        w.hour12 = flag(path, section, L"Hour12", false);
        w.locked = flag(path, section, L"Locked", false);
        w.topmost = flag(path, section, L"Topmost", false);
        w.clickThrough = flag(path, section, L"ClickThrough", false);
        w.transparent = flag(path, section, L"Transparent", false);
        w.customAccent = flag(path, section, L"CustomAccent", false);
        w.accent = static_cast<uint32_t>(number(path, section, L"Accent", 0xB6F36A, 0, 0xFFFFFF));
        w.mode = static_cast<Mode>(number(path, section, L"Mode", 0, 0, 3));
        auto &t = w.timer;
        t.mode = w.mode;
        t.focusMinutes = static_cast<int>(number(path, section, L"Focus", 25, 1, 240));
        t.breakMinutes = static_cast<int>(number(path, section, L"Break", 5, 1, 120));
        t.longBreakMinutes = static_cast<int>(number(path, section, L"LongBreak", 15, 1, 240));
        t.duration = number(path, section, L"Duration", 1500000, 1000, 86400000);
        t.value = number(path, section, L"Value", t.duration, 0, 31536000000LL);
        t.phase = static_cast<int>(number(path, section, L"Phase", 0, 0, 2));
        t.rounds = static_cast<int>(number(path, section, L"Rounds", 0, 0, 1000000));
        t.running = flag(path, section, L"Running", false);
        const auto saved =
            number(path, section, L"SavedAt", unixSeconds(), 0, std::numeric_limits<int64_t>::max());
        const auto elapsed = std::clamp<int64_t>(unixSeconds() - saved, 0, 31536000) * 1000;
        if (t.running)
            t.value = t.mode == Mode::Stopwatch ? t.value + elapsed : std::max<int64_t>(0, t.value - elapsed);
        t.anchor = now;
        s.widgets.push_back(w);
    }
    const int alarms = static_cast<int>(number(path, L"Tiko", L"Alarms", 0, 0, 32));
    for (int i = 0; i < alarms; ++i) {
        auto section = L"Alarm" + std::to_wstring(i);
        Alarm a;
        a.id = s.nextId++;
        a.hour = static_cast<int>(number(path, section, L"Hour", 9, 0, 23));
        a.minute = static_cast<int>(number(path, section, L"Minute", 0, 0, 59));
        a.enabled = flag(path, section, L"Enabled", true);
        a.daily = flag(path, section, L"Daily", true);
        a.label = get(path, section, L"Label", L"Alarm");
        a.lastDay = number(path, section, L"LastDay", -1, -1, 99999999);
        a.snoozeUntil = number(path, section, L"Snooze", 0, 0, std::numeric_limits<int64_t>::max());
        s.alarms.push_back(a);
    }
    out = std::move(s);
    return true;
}
bool saveSettings(const std::wstring &path, const Settings &s, std::wstring &error) {
    error.clear();
    const auto slash = path.find_last_of(L"\\/");
    if (slash != std::wstring::npos) {
        auto folder = path.substr(0, slash);
        if (!folder.empty())
            SHCreateDirectoryExW(nullptr, folder.c_str(), nullptr);
    }
    const auto temp = path + L".tmp";
    HANDLE file =
        CreateFileW(temp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        error = L"Cannot create configuration file. Check folder permissions.";
        return false;
    }
    // Windows profile APIs preserve Unicode only when the file has a UTF-16 BOM.
    const WORD bom = 0xFEFF;
    DWORD written = 0;
    WriteFile(file, &bom, 2, &written, nullptr);
    CloseHandle(file);
    bool ok = true;
    auto put = [&](const std::wstring &section, const wchar_t *key, const std::wstring &value) {
        if (!WritePrivateProfileStringW(section.c_str(), key, value.c_str(), temp.c_str()))
            ok = false;
    };
    auto num = [&](const std::wstring &section, const wchar_t *key, int64_t v) {
        put(section, key, std::to_wstring(v));
    };
    num(L"Tiko", L"Version", 1);
    num(L"Tiko", L"Vietnamese", s.vietnamese);
    num(L"Tiko", L"Dark", s.dark);
    num(L"Tiko", L"Quiet", s.quiet);
    num(L"Tiko", L"Widgets", s.widgets.size());
    num(L"Tiko", L"Alarms", s.alarms.size());
    for (size_t i = 0; i < s.widgets.size(); ++i) {
        const auto &w = s.widgets[i];
        auto sec = L"Widget" + std::to_wstring(i);
        put(sec, L"Theme", w.theme);
        put(sec, L"Zone", w.zone);
        put(sec, L"Label", w.label);
        put(sec, L"Font", w.font);
        put(sec, L"DateFormat", w.dateFormat);
        num(sec, L"X", w.x);
        num(sec, L"Y", w.y);
        num(sec, L"Width", w.width);
        num(sec, L"Height", w.height);
        num(sec, L"Opacity", w.opacity);
        num(sec, L"Seconds", w.seconds);
        num(sec, L"Date", w.date);
        num(sec, L"Hour12", w.hour12);
        num(sec, L"Locked", w.locked);
        num(sec, L"Topmost", w.topmost);
        num(sec, L"ClickThrough", w.clickThrough);
        num(sec, L"Transparent", w.transparent);
        num(sec, L"CustomAccent", w.customAccent);
        num(sec, L"Accent", w.accent);
        num(sec, L"Mode", static_cast<int>(w.mode));
        const auto &t = w.timer;
        num(sec, L"Focus", t.focusMinutes);
        num(sec, L"Break", t.breakMinutes);
        num(sec, L"LongBreak", t.longBreakMinutes);
        num(sec, L"Duration", t.duration);
        num(sec, L"Value", t.read(GetTickCount64()));
        num(sec, L"Phase", t.phase);
        num(sec, L"Rounds", t.rounds);
        num(sec, L"Running", t.running);
        num(sec, L"SavedAt", unixSeconds());
    }
    for (size_t i = 0; i < s.alarms.size(); ++i) {
        const auto &a = s.alarms[i];
        auto sec = L"Alarm" + std::to_wstring(i);
        num(sec, L"Hour", a.hour);
        num(sec, L"Minute", a.minute);
        num(sec, L"Enabled", a.enabled);
        num(sec, L"Daily", a.daily);
        put(sec, L"Label", a.label);
        num(sec, L"LastDay", a.lastDay);
        num(sec, L"Snooze", a.snoozeUntil);
    }
    WritePrivateProfileStringW(nullptr, nullptr, nullptr, temp.c_str());
    if (!ok || !MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileW(temp.c_str());
        error = L"Could not save the configuration. Your previous file was preserved.";
        return false;
    }
    WritePrivateProfileStringW(nullptr, nullptr, nullptr, path.c_str());
    return true;
}
std::wstring startupCommand(const std::wstring &executable, const std::wstring &configuration) {
    return L"\"" + executable + L"\" --background --config \"" + configuration + L"\"";
}
bool startupEnabled() {
    wchar_t value[2048]{};
    DWORD len = sizeof(value);
    return RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", L"Tiko",
                        RRF_RT_REG_SZ, nullptr, value, &len) == ERROR_SUCCESS;
}
bool setStartup(bool enabled, const std::wstring &configuration) {
    HKEY key;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, nullptr,
                        0, KEY_SET_VALUE, nullptr, &key, nullptr) != ERROR_SUCCESS)
        return false;
    LSTATUS result;
    if (enabled) {
        wchar_t exe[MAX_PATH]{};
        GetModuleFileNameW(nullptr, exe, MAX_PATH);
        auto command = startupCommand(exe, configuration);
        result = RegSetValueExW(key, L"Tiko", 0, REG_SZ, reinterpret_cast<const BYTE *>(command.c_str()),
                                static_cast<DWORD>((command.size() + 1) * sizeof(wchar_t)));
    } else {
        result = RegDeleteValueW(key, L"Tiko");
        if (result == ERROR_FILE_NOT_FOUND)
            result = ERROR_SUCCESS;
    }
    RegCloseKey(key);
    return result == ERROR_SUCCESS;
}
bool syncStartupIfEnabled(const std::wstring &configuration) {
    wchar_t value[2048]{};
    DWORD len = sizeof(value);
    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", L"Tiko",
                     RRF_RT_REG_SZ, nullptr, value, &len) != ERROR_SUCCESS)
        return false;
    wchar_t exe[MAX_PATH]{};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    if (std::wstring(value) == startupCommand(exe, configuration))
        return true;
    return setStartup(true, configuration);
}
SYSTEMTIME widgetTime(const Widget &w, int64_t *wallSecond) {
    SYSTEMTIME t{};
    if (w.zone.empty() || !GetZoneTime(w.zone.c_str(), &t))
        GetLocalTime(&t);
    if (wallSecond) {
        // Derive the timeline and digits from the same snapshot. A separate
        // UTC read can cross a second boundary and falsely look like a jump.
        FILETIME fileTime{};
        SystemTimeToFileTime(&t, &fileTime);
        ULARGE_INTEGER stamp;
        stamp.LowPart = fileTime.dwLowDateTime;
        stamp.HighPart = fileTime.dwHighDateTime;
        *wallSecond = static_cast<int64_t>(stamp.QuadPart / 10000000ULL);
    }
    return t;
}
std::wstring clockText(const SYSTEMTIME &t, bool seconds, bool hour12) {
    wchar_t out[64];
    int h = hour12 ? (t.wHour % 12 == 0 ? 12 : t.wHour % 12) : t.wHour;
    if (seconds)
        swprintf(out, 64, L"%02d:%02d:%02d", h, t.wMinute, t.wSecond);
    else
        swprintf(out, 64, L"%02d:%02d", h, t.wMinute);
    return out;
}
std::wstring dateText(const SYSTEMTIME &t, bool vi, const std::wstring &formatId) {
    wchar_t out[128]{};
    const auto &fmt = dateFormatById(formatId);
    if (!GetDateFormatEx(vi ? L"vi-VN" : L"en-US", 0, &t, fmt.pattern, out, 128, nullptr))
        return L"";
    return out;
}
void placeNewWidget(Widget &widget, const RECT &area, const std::vector<Widget> &existing) {
    constexpr int margin = 24, gap = 20;
    const int availableWidth = std::max(1, static_cast<int>(area.right - area.left) - 2 * margin);
    const int availableHeight = std::max(1, static_cast<int>(area.bottom - area.top) - 2 * margin);
    widget.width = std::min(widget.width, availableWidth);
    widget.height = std::min(widget.height, availableHeight);
    const int columns = std::max(1, (availableWidth + gap) / (widget.width + gap));
    const int rows = std::max(1, (availableHeight + gap) / (widget.height + gap));
    for (int cell = 0; cell < columns * rows; ++cell) {
        const int x = area.right - margin - widget.width - (cell % columns) * (widget.width + gap);
        const int y = area.bottom - margin - widget.height - (cell / columns) * (widget.height + gap);
        bool occupied = false;
        for (const auto &other : existing) {
            if (x < other.x + other.width && x + widget.width > other.x && y < other.y + other.height &&
                y + widget.height > other.y) {
                occupied = true;
                break;
            }
        }
        if (!occupied) {
            widget.x = x;
            widget.y = y;
            return;
        }
    }
    // A full display still gets a bounded, offset position; existing widgets
    // are never moved or resized to make room for the new one.
    const int offset = static_cast<int>(existing.size()) * 28;
    widget.x = area.left + margin + offset % std::max(1, availableWidth - widget.width + 1);
    widget.y = area.top + margin + offset % std::max(1, availableHeight - widget.height + 1);
}
RECT visibleWidgetRect(const Widget &w) {
    Widget copy = w;
    PositionContext ctx{&copy};
    EnumDisplayMonitors(nullptr, nullptr, checkMonitor, reinterpret_cast<LPARAM>(&ctx));
    if (ctx.visible)
        return RECT{w.x, w.y, w.x + w.width, w.y + w.height};
    POINT p{0, 0};
    MONITORINFO m{sizeof(m)};
    GetMonitorInfoW(MonitorFromPoint(p, MONITOR_DEFAULTTOPRIMARY), &m);
    const int x = m.rcWork.left + 40, y = m.rcWork.top + 60;
    return RECT{x, y, x + w.width, y + w.height};
}
void restoreVisiblePosition(Widget &w) {
    const RECT bounds = visibleWidgetRect(w);
    w.x = bounds.left;
    w.y = bounds.top;
}
} // namespace tiko
