#include "model.h"
#include <cwchar>

namespace tiko {
const std::vector<Theme> &themes() {
    static const std::vector<Theme> catalog = {
        {L"flip-noir", L"Flip Noir", L"A quiet classic. Every minute, in focus.", Face::Flip, 0x111315,
         0xF3F1ED, 0xB6F36A, false},
        {L"alpine", L"Alpine", L"Warm light. A slower way to tell time.", Face::Analog, 0xE5DED1, 0x343B3A,
         0xA0604D, true},
        {L"minimal", L"Still", L"Just the essentials, beautifully balanced.", Face::Digital, 0x182C36,
         0xF0F5F4, 0xC4DBC8, false},
        {L"word", L"Wordplay", L"Read the moment. Five minutes at a time.", Face::Word, 0x191A1C, 0xF7F4E8,
         0xD9D0B0, false},
        {L"nixie", L"Nixie Lab", L"An amber glow, inspired by vintage tubes.", Face::Nixie, 0x17191C,
         0xFFB04F, 0xFF812F, false},
        {L"cyber", L"After Hours", L"A little neon for the late-night desk.", Face::Cyber, 0x081B18, 0xC1FFDD,
         0x35EEA5, false},
        {L"porcelain", L"Porcelain", L"A crisp dial with a fine vermilion hand.", Face::Analog, 0xF1EFE9,
         0x313634, 0xDB624D, true},
        {L"orbit", L"Orbit", L"Hours and minutes, moving in circles.", Face::Orbit, 0x171A2A, 0xEEEFFF,
         0xA7A0FF, false},
        {L"terminal", L"Terminal", L"Hello, world. Your local time is ready.", Face::Terminal, 0x101914,
         0xB8E7BE, 0x83D69A, false},
        {L"stack", L"Monolith", L"Bold typography. A different perspective.", Face::Stack, 0xE8E458, 0x25271B,
         0x555C36, true},
        {L"flip-paper", L"Paper Flip", L"The familiar flip, with a lighter touch.", Face::Flip, 0xEDEAE2,
         0x33352F, 0x768456, true},
        {L"midnight", L"Midnight", L"A midnight dial, detailed in soft gold.", Face::Analog, 0x192331,
         0xE9DDC7, 0xD7B875, false},
        {L"peach", L"Peach", L"A warm welcome to the next minute.", Face::Digital, 0xF2C8AC, 0x5E3E36,
         0x96644F, true},
        {L"word-ivory", L"Letterpress", L"Words, set gently on warm ivory.", Face::Word, 0xE9E3D6, 0x41483E,
         0x68765A, true},
        {L"nixie-blue", L"Blue Cathode", L"Retro tubes meet an electric blue glow.", Face::Nixie, 0x101C29,
         0x8EDBFF, 0x479EDB, false},
        {L"cyber-violet", L"Ultraviolet", L"A violet signal from the near future.", Face::Cyber, 0x1D142A,
         0xF0DCFF, 0xCC8CFF, false},
        {L"daylight", L"Daylight", L"A clean face for a clear head.", Face::Analog, 0xDEE9DE, 0x355044,
         0x748E53, true},
        {L"orbit-sun", L"Solstice", L"A golden hour, any time of day.", Face::Orbit, 0x29251B, 0xFFF1CB,
         0xEDC669, false},
        {L"terminal-amber", L"Amber Terminal", L"A small tribute to the early terminals.", Face::Terminal,
         0x221C13, 0xEFCD88, 0xE2AA4F, false},
        {L"stack-blue", L"Blueprint", L"Strong shapes. A very blue point of view.", Face::Stack, 0xC5DDF3,
         0x233E68, 0x5D7DAA, true},
        {L"progress", L"Dayline", L"See how far this day has taken you.", Face::Progress, 0x202927, 0xF0F2DF,
         0xB6F36A, false},
        {L"rose", L"Rosé", L"Quiet numbers, in a dusty rose palette.", Face::Digital, 0xD9BBC1, 0x523D4C,
         0x885D7C, true},
        {L"flip-ocean", L"Deep Flip", L"Deep ocean blues. Familiar rhythm.", Face::Flip, 0x132835, 0xD9EEF3,
         0x6FBECC, false},
        {L"progress-sand", L"Dune", L"A little perspective, in sand and ink.", Face::Progress, 0xE1D6C0,
         0x423E32, 0x8B815C, true}};
    return catalog;
}
const Theme &themeById(const std::wstring &id) {
    for (const auto &theme : themes())
        if (id == theme.id)
            return theme;
    return themes().front();
}
const std::vector<DateFormat> &dateFormats() {
    static const std::vector<DateFormat> catalog = {
        {L"weekday-month", L"dddd, dd MMMM"}, {L"weekday-dmy", L"dddd, dd/MM/yyyy"},
        {L"weekday-full", L"dddd, dd MMMM yyyy"}, {L"short-dm", L"ddd, dd/MM"},
        {L"short-month", L"ddd, dd MMM"}, {L"dmy", L"dd/MM/yyyy"},
        {L"mdy", L"MM/dd/yyyy"}, {L"iso", L"yyyy-MM-dd"},
        {L"dm", L"dd/MM"}};
    return catalog;
}
const DateFormat &dateFormatById(const std::wstring &id) {
    for (const auto &format : dateFormats())
        if (id == format.id)
            return format;
    return dateFormats().front();
}
int64_t Timer::read(int64_t now) const {
    const auto elapsed = running ? std::max<int64_t>(0, now - anchor) : 0;
    return mode == Mode::Stopwatch ? value + elapsed : std::max<int64_t>(0, value - elapsed);
}
void Timer::toggle(int64_t now) {
    if (running) {
        value = read(now);
        running = false;
    } else {
        if (mode != Mode::Stopwatch && value == 0)
            value = duration;
        anchor = now;
        running = true;
    }
}
void Timer::reset(int64_t now) {
    running = false;
    phase = rounds = 0;
    anchor = now;
    laps.clear();
    duration = mode == Mode::Pomodoro ? focusMinutes * 60000LL : duration;
    value = mode == Mode::Stopwatch ? 0 : duration;
}
bool Timer::tick(int64_t now) {
    if (!running || mode == Mode::Stopwatch || read(now) > 0)
        return false;
    if (mode == Mode::Pomodoro) {
        // Do not replay an arbitrary number of phases after sleep: start one
        // fresh phase and notify once, so a resumed PC never emits an alarm storm.
        skip(now);
    } else {
        value = 0;
        running = false;
    }
    return true;
}
void Timer::setMode(Mode next, int64_t now) {
    mode = next;
    reset(now);
}
void Timer::lap(int64_t now) {
    if (mode == Mode::Stopwatch && laps.size() < 100)
        laps.push_back(read(now));
}
void Timer::skip(int64_t now) {
    if (mode != Mode::Pomodoro)
        return;
    if (phase == 0) {
        ++rounds;
        phase = rounds % 4 == 0 ? 2 : 1;
    } else
        phase = 0;
    duration = (phase == 0 ? focusMinutes : phase == 1 ? breakMinutes : longBreakMinutes) * 60000LL;
    value = duration;
    anchor = now;
}
std::wstring formatDuration(int64_t ms, bool ceilSeconds) {
    auto seconds = std::max<int64_t>(0, ms + (ceilSeconds ? 999 : 0)) / 1000;
    wchar_t out[64];
    swprintf(out, 64, L"%02lld:%02lld:%02lld", seconds / 3600, (seconds / 60) % 60, seconds % 60);
    return out;
}
std::vector<int> wordCells(int h, int m) {
    // 11 x 10 letter grid. Quantize down to the current five-minute interval.
    std::vector<int> cells = {0, 1, 3, 4};
    auto add = [&](int row, int col, int n) {
        for (int i = 0; i < n; ++i)
            cells.push_back(row * 11 + col + i);
    };
    int q = m / 5;
    if (q == 1 || q == 11)
        add(2, 6, 4);
    if (q == 2 || q == 10)
        add(3, 5, 3);
    if (q == 3 || q == 9)
        add(1, 2, 7);
    if (q == 4 || q == 8 || q == 5 || q == 7)
        add(2, 0, 6);
    if (q == 5 || q == 7)
        add(2, 6, 4);
    if (q == 6)
        add(3, 0, 4);
    if (q > 0) {
        if (q <= 6)
            add(4, 0, 4);
        else
            add(3, 9, 2);
    }
    int hour = (h + (q > 6 ? 1 : 0)) % 12;
    const int row[] = {8, 5, 6, 5, 6, 6, 5, 8, 7, 4, 9, 7};
    const int col[] = {5, 0, 8, 6, 0, 4, 3, 0, 0, 7, 0, 5};
    const int len[] = {6, 3, 3, 5, 4, 4, 3, 5, 5, 4, 3, 6};
    add(row[hour], col[hour], len[hour]);
    if (q == 0)
        add(9, 5, 6);
    return cells;
}
bool alarmDue(Alarm &a, int64_t day, int minute, int64_t unixSeconds) {
    if (a.snoozeUntil > 0 && unixSeconds >= a.snoozeUntil) {
        a.snoozeUntil = 0;
        return true;
    }
    if (!a.enabled || a.lastDay == day || minute != a.hour * 60 + a.minute)
        return false;
    a.lastDay = day;
    if (!a.daily)
        a.enabled = false;
    return true;
}
} // namespace tiko
