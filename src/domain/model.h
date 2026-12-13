#pragma once
#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

namespace tiko {
constexpr int widgetMinWidth = 160;
constexpr int widgetMinHeight = 100;
constexpr int widgetMaxWidth = 7680;
constexpr int widgetMaxHeight = 4320;
enum class Face { Flip, Analog, Digital, Word, Nixie, Cyber, Orbit, Terminal, Stack, Progress };
struct Theme {
    const wchar_t *id;
    const wchar_t *name;
    const wchar_t *description;
    Face face;
    uint32_t background, foreground, accent;
    bool light;
};
const std::vector<Theme> &themes();
const Theme &themeById(const std::wstring &id);
struct DateFormat {
    const wchar_t *id;
    const wchar_t *pattern;
};
const std::vector<DateFormat> &dateFormats();
const DateFormat &dateFormatById(const std::wstring &id);
enum class Mode { Clock, Countdown, Stopwatch, Pomodoro };

// A timer receives elapsed time from its caller. No OS handles or wall-clock
// dependencies leak into this module. Pausing, overshoot and transitions live here.
struct Timer {
    Mode mode = Mode::Countdown;
    bool running = false;
    int64_t duration = 25 * 60000;
    int64_t value = 25 * 60000;
    int64_t anchor = 0;
    int phase = 0, rounds = 0;
    int focusMinutes = 25, breakMinutes = 5, longBreakMinutes = 15;
    std::vector<int64_t> laps;
    int64_t read(int64_t now) const;
    void toggle(int64_t now);
    void reset(int64_t now);
    bool tick(int64_t now);
    void setMode(Mode next, int64_t now);
    void lap(int64_t now);
    void skip(int64_t now);
};
struct Widget {
    int id = 1;
    std::wstring theme = L"flip-noir", zone, label, font = L"Segoe UI", dateFormat = L"weekday-month";
    int x = 100, y = 100, width = 360, height = 220, opacity = 255;
    bool seconds = false, date = true, hour12 = false;
    bool topmost = false, locked = false, clickThrough = false, transparent = false;
    bool customAccent = false;
    uint32_t accent = 0xB6F36A;
    Mode mode = Mode::Clock;
    Timer timer;
};
struct Alarm {
    int id = 1, hour = 9, minute = 0;
    bool enabled = true, daily = true;
    std::wstring label = L"Alarm";
    int64_t lastDay = -1, snoozeUntil = 0;
};
struct Settings {
    bool vietnamese = true, dark = true, reducedMotion = true;
    bool quiet = false;
    int nextId = 1;
    std::vector<Widget> widgets;
    std::vector<Alarm> alarms;
};
std::wstring formatDuration(int64_t milliseconds, bool ceilSeconds = false);
std::vector<int> wordCells(int hour, int minute);
bool alarmDue(Alarm &alarm, int64_t day, int minuteOfDay, int64_t unixSeconds);
} // namespace tiko
