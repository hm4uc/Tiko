#include "../src/domain/flip_clock.h"
#include "../src/domain/model.h"
#include "../src/platform/settings.h"
#include "../src/presentation/layout.h"
#include "../third_party/desktop-clock/window_pos.h"
#include "../third_party/desktop-clock/world_clock.h"
#include "../third_party/desktop-clock/world_format.h"
#include <iostream>
#include <set>

using namespace tiko;
static int assertions = 0;
void require(bool condition, const char *message) {
    ++assertions;
    if (!condition) {
        std::cerr << "FAIL: " << message << "\n";
        ExitProcess(1);
    }
}
void timerTests() {
    Timer t;
    t.duration = t.value = 10000;
    t.toggle(1000);
    require(t.read(4500) == 6500, "countdown uses elapsed time");
    t.toggle(4500);
    require(t.read(90000) == 6500, "pause freezes remaining time");
    t.toggle(100000);
    require(t.read(104000) == 2500, "resume subtracts only active time");
    require(!t.tick(106499), "countdown does not fire early");
    require(t.tick(106500), "countdown fires at deadline");
    require(!t.tick(107000) && !t.running && t.value == 0, "completion is emitted once");
    t.toggle(108000);
    require(t.read(108000) == 10000, "restart completed countdown");
    t.reset(110000);
    require(!t.running && t.value == 10000, "reset countdown");
    t.setMode(Mode::Stopwatch, 1000);
    require(t.read(1000) == 0, "stopwatch starts at zero");
    t.toggle(2000);
    t.lap(3500);
    require(t.laps.size() == 1 && t.laps[0] == 1500, "lap records elapsed time");
    t.toggle(5000);
    require(t.read(9000) == 3000, "stopwatch pauses");
    t.toggle(10000);
    require(t.read(12000) == 5000, "stopwatch resumes");
    require(!t.tick(999999999), "stopwatch never completes");
    t.reset(13000);
    require(t.laps.empty() && t.value == 0 && !t.running, "stopwatch reset clears laps");
    t.focusMinutes = 1;
    t.breakMinutes = 1;
    t.longBreakMinutes = 2;
    t.setMode(Mode::Pomodoro, 0);
    t.toggle(0);
    require(!t.tick(59999), "Pomodoro waits a full interval");
    require(t.tick(60000) && t.phase == 1 && t.rounds == 1, "focus transitions to short break");
    require(t.running && t.duration == 60000, "Pomodoro automatically continues");
    int64_t now = 60000;
    for (int i = 0; i < 3; ++i) {
        now += 60000;
        require(t.tick(now) && t.phase == 0, "break returns to focus");
        now += 60000;
        require(t.tick(now), "focus completion");
    }
    require(t.phase == 2 && t.rounds == 4 && t.duration == 120000, "fourth round takes long break");
    require(t.tick(now + 99999999) && t.phase == 0, "sleep overshoot advances once, without alarm storm");
    require(!t.tick(now + 99999999), "no duplicate after overshoot");
    t.toggle(now + 99999999);
    auto phase = t.phase;
    t.skip(now + 100000000);
    require(!t.running && t.phase != phase, "skip respects paused state");
    require(formatDuration(59999, true) == L"00:01:00", "countdown display rounds up");
    require(formatDuration(-1) == L"00:00:00", "negative duration clamps");
    require(formatDuration(360000000) == L"100:00:00", "long stopwatch formatting");
}
void catalogTests() {
    require(themes().size() >= 24, "at least 24 faces");
    std::set<std::wstring> ids;
    std::set<int> faces;
    for (const auto &t : themes()) {
        require(ids.insert(t.id).second, "stable IDs are unique");
        faces.insert(static_cast<int>(t.face));
        require(themeById(t.id).id == t.id, "lookup finds theme");
    }
    require(faces.size() >= 10, "ten distinct render families");
    require(std::wstring(themeById(L"missing").id) == L"flip-noir", "unknown theme safely falls back");
    for (int h = 0; h < 24; ++h)
        for (int m = 0; m < 60; ++m) {
            auto cells = wordCells(h, m);
            require(cells.size() >= 5, "word face always has a phrase");
            for (int c : cells)
                require(c >= 0 && c < 110, "word indexes remain in grid");
        }
    auto noon = wordCells(12, 0);
    require(std::find(noon.begin(), noon.end(), 93) != noon.end(), "noon spells twelve");
    auto next = wordCells(23, 55);
    require(std::find(next.begin(), next.end(), 93) != next.end(), "to phrase advances to twelve");
    require(dateFormats().size() >= 9, "at least 9 date formats");
    std::set<std::wstring> formatIds;
    for (const auto &df : dateFormats()) {
        require(formatIds.insert(df.id).second, "date format IDs are unique");
        require(std::wstring(dateFormatById(df.id).id) == df.id, "date format lookup finds preset");
    }
    require(std::wstring(dateFormatById(L"missing").id) == L"weekday-month",
            "unknown date format safely falls back");
    SYSTEMTIME sampleDate{};
    sampleDate.wYear = 2026;
    sampleDate.wMonth = 12;
    sampleDate.wDay = 13;
    sampleDate.wDayOfWeek = 0;
    require(dateText(sampleDate, true, L"dmy") == L"13/12/2026", "dmy date format");
    require(dateText(sampleDate, false, L"mdy") == L"12/13/2026", "mdy date format");
    require(dateText(sampleDate, true, L"iso") == L"2026-12-13", "iso date format");
    require(dateText(sampleDate, false, L"dm") == L"13/12", "dm date format");
    require(!dateText(sampleDate, true, L"weekday-month").empty() &&
                !dateText(sampleDate, false, L"weekday-month").empty(),
            "localized weekday-month date format renders");
}
void alarmTests() {
    Alarm a;
    a.hour = 9;
    a.minute = 15;
    require(!alarmDue(a, 20261213, 554, 1000), "alarm does not fire early");
    require(alarmDue(a, 20261213, 555, 1001), "alarm fires at configured minute");
    require(!alarmDue(a, 20261213, 555, 1002), "alarm fires once per local day");
    require(alarmDue(a, 20261214, 555, 87401), "daily alarm repeats next day");
    a.snoozeUntil = 90000;
    require(!alarmDue(a, 20261214, 600, 89999), "snooze waits");
    require(alarmDue(a, 20261214, 600, 90001), "snooze fires even after a missed second");
    require(a.snoozeUntil == 0, "snooze clears after firing");
    a.daily = false;
    require(alarmDue(a, 20261215, 555, 172800) && !a.enabled, "one-shot disables itself");
    require(!alarmDue(a, 20261216, 555, 259200), "one-shot remains disabled");
}
void upstreamTests() {
    ScreenBounds left{-1920, 0, 1920, 1080};
    require(IsPositionRestorable(-1600, 30, 360, 220, left), "negative monitor origin restores");
    require(!IsPositionRestorable(200, 30, 360, 220, left), "disconnected display rejects position");
    require(IsPositionRestorable(-50, -10, 360, 220, {0, 0, 1920, 1080}),
            "partly offscreen widget can be recovered");
    wchar_t text[128];
    FormatWorldEntry(text, 128, L"Tokyo", 0, 30, true, 1);
    require(std::wstring(text) == L"12:30 AM Tokyo +1", "world formatting and next day");
    SYSTEMTIME time{};
    require(GetZoneTime(L"Tokyo Standard Time", &time), "real Windows timezone conversion");
    require(!GetZoneTime(L"invalid timezone", &time), "unknown zone rejected");
    require(!availableTimeZones().empty(), "platform timezone adapter returns zones");
    require(startupCommand(L"C:\\Apps\\Tiko.exe", L"C:\\Data\\settings.ini") ==
                L"\"C:\\Apps\\Tiko.exe\" --background --config \"C:\\Data\\settings.ini\"",
            "startup command quotes executable and configuration path");
}
void persistenceTests() {
    wchar_t temp[MAX_PATH];
    GetTempPathW(MAX_PATH, temp);
    auto path = std::wstring(temp) + L"tiko-unit-" + std::to_wstring(GetCurrentProcessId()) + L".ini";
    Settings source;
    source.vietnamese = true;
    source.dark = false;
    source.quiet = true;
    Widget w;
    w.label = L"Đồng hồ Việt Nam 日本語";
    w.font = L"Segoe UI";
    w.dateFormat = L"iso";
    w.theme = L"nixie";
    w.zone = L"Tokyo Standard Time";
    w.customAccent = true;
    w.accent = 0xEFA733;
    w.x = -1450;
    w.y = 172;
    w.width = 3200;
    w.height = 1800;
    w.opacity = 123;
    w.seconds = true;
    w.date = false;
    w.hour12 = true;
    w.locked = true;
    w.topmost = true;
    w.clickThrough = true;
    w.transparent = true;
    w.mode = Mode::Stopwatch;
    w.timer.setMode(Mode::Stopwatch, GetTickCount64());
    w.timer.value = 12345;
    source.widgets.push_back(w);
    Alarm a;
    a.label = L"Nghỉ mắt 你好";
    a.hour = 14;
    a.minute = 34;
    a.daily = false;
    source.alarms.push_back(a);
    std::wstring error;
    require(saveSettings(path, source, error), "atomic settings save");
    Settings restored;
    require(loadSettings(path, restored, error), "settings reload");
    require(restored.vietnamese && !restored.dark && restored.quiet && restored.widgets.size() == 1,
            "preferences round trip");
    const auto &copy = restored.widgets.front();
    require(copy.label == w.label && copy.zone == w.zone && copy.accent == w.accent &&
                copy.customAccent && copy.dateFormat == L"iso",
            "Unicode, timezone and date format round trip");
    require(copy.x == -1450 && copy.y == 172 && copy.width == 3200 && copy.height == 1800,
            "negative multi-monitor and large bounds preserved verbatim");
    require(copy.seconds && !copy.date && copy.hour12 && copy.locked && copy.topmost &&
                copy.clickThrough && copy.transparent && copy.opacity == 123,
            "all widget appearance and behavior flags round trip");
    require(copy.mode == Mode::Stopwatch && copy.timer.value == 12345 && !copy.timer.running,
            "timer round trip");
    require(restored.alarms.front().label == a.label && !restored.alarms.front().daily,
            "alarm Unicode round trip");
    source.widgets[0].label = L"Updated lần thứ hai";
    source.widgets[0].opacity = 220;
    require(saveSettings(path, source, error) && loadSettings(path, restored, error),
            "repeated atomic replacement succeeds");
    require(restored.widgets[0].label == source.widgets[0].label && restored.widgets[0].opacity == 220,
            "second save replaces the first values");
    WritePrivateProfileStringW(L"Widget0", L"Width", L"99999999", path.c_str());
    WritePrivateProfileStringW(L"Widget0", L"Height", L"99999999", path.c_str());
    WritePrivateProfileStringW(L"Widget0", L"Opacity", L"-123", path.c_str());
    WritePrivateProfileStringW(L"Widget0", L"Theme", L"invalid", path.c_str());
    WritePrivateProfileStringW(L"Widget0", L"Zone", L"invalid", path.c_str());
    WritePrivateProfileStringW(L"Widget0", L"DateFormat", L"unknown", path.c_str());
    require(loadSettings(path, restored, error), "malformed field handling");
    require(restored.widgets[0].width == widgetMaxWidth &&
                restored.widgets[0].height == widgetMaxHeight && restored.widgets[0].opacity == 50,
            "bounded imported settings");
    require(restored.widgets[0].theme == L"flip-noir" && restored.widgets[0].zone.empty() &&
                restored.widgets[0].dateFormat == L"weekday-month",
            "invalid theme, timezone and date format fallback");
    WritePrivateProfileStringW(L"Tiko", L"Version", L"99", path.c_str());
    require(!loadSettings(path, restored, error) && !error.empty(), "unsupported schema rejected");
    DeleteFileW(path.c_str());
    DeleteFileW((path + L".tmp").c_str());
    require(loadSettings(path, restored, error) && restored.widgets.empty(), "missing file yields defaults");
    require(!saveSettings(L"Z:\\tiko-missing-path\\settings.ini", source, error) && !error.empty(),
            "save failure is reported");
}
void placementTests() {
    const RECT leftMonitor{-1920, 0, 0, 1080};
    std::vector<Widget> widgets;
    Widget otherMonitor;
    otherMonitor.x = 100;
    otherMonitor.y = 100;
    widgets.push_back(otherMonitor);
    for (int i = 0; i < 10; ++i) {
        Widget next;
        next.width = 450;
        next.height = 275;
        placeNewWidget(next, leftMonitor, widgets);
        require(next.x >= leftMonitor.left && next.x + next.width <= leftMonitor.right &&
                    next.y >= leftMonitor.top && next.y + next.height <= leftMonitor.bottom,
                "new widget fits the target monitor with a negative origin");
        for (const auto &other : widgets)
            require(next.x + next.width <= other.x || other.x + other.width <= next.x ||
                        next.y + next.height <= other.y || other.y + other.height <= next.y,
                    "new widgets occupy free positions before overlapping");
        widgets.push_back(next);
    }
    Widget oversized;
    oversized.width = 2000;
    oversized.height = 2000;
    const RECT small{100, 100, 900, 700};
    placeNewWidget(oversized, small, {});
    require(oversized.x >= small.left && oversized.y >= small.top &&
                oversized.x + oversized.width <= small.right &&
                oversized.y + oversized.height <= small.bottom,
            "initial widget size fits smaller work areas");
}
void layoutTests() {
    for (float width : {600.f, 720.f, 900.f, 1024.f, 1280.f, 1600.f})
        for (float height : {440.f, 540.f, 640.f, 820.f, 1000.f}) {
            StudioLayout layout(width, height);
            require(layout.content > 0 && layout.left > layout.sidebar, "content leaves a navigation gutter");
            require(layout.searchX >= layout.left &&
                        layout.searchX + layout.searchWidth <= width - layout.margin + .01f,
                    "search stays inside viewport");
            require(layout.columns >= 1 && layout.cardWidth > 0, "gallery always has usable columns");
            require(layout.gridTop < layout.viewportBottom(0),
                    "gallery keeps a visible viewport above footer");
            for (int page : {1, 2}) {
                auto editor = layout.editor(page, 0);
                require(editor.formWidth >= 280, "editor preserves usable form width");
                require(editor.formX + editor.formWidth <= width - layout.margin + .01f,
                        "editor does not overflow right edge");
                require(!editor.stacked || editor.formBase + 75 >= editor.previewY + editor.previewHeight,
                        "stacked form follows preview");
                require(editor.stacked || editor.previewX + editor.previewWidth < editor.formX,
                        "wide panels do not overlap");
                auto scrolled = layout.editor(page, 100);
                require(scrolled.formBase == editor.formBase - 100,
                        "form and preview use the same scroll translation");
            }
        }
}
void flipTests() {
    Widget widget;
    for (const wchar_t *zone : {L"", L"UTC", L"SE Asia Standard Time"}) {
        widget.zone = zone;
        int64_t wallSecond = 0;
        const auto time = widgetTime(widget, &wallSecond);
        FILETIME fileTime{};
        require(SystemTimeToFileTime(&time, &fileTime) != FALSE, "clock snapshot is a valid date");
        ULARGE_INTEGER stamp;
        stamp.LowPart = fileTime.dwLowDateTime;
        stamp.HighPart = fileTime.dwHighDateTime;
        require(wallSecond * 1000 + time.wMilliseconds == static_cast<int64_t>(stamp.QuadPart / 10000ULL),
                "digits and flip timeline come from the same timezone snapshot");
    }
    FlipClock clock;
    FlipSample sample{23, 59, 59, 980, 100, true, false};
    clock.observe(sample, 10000);
    require(!clock.frame(10000).active, "startup does not animate stale digits");
    sample = {0, 0, 0, 12, 101, true, false};
    clock.observe(sample, 10032);
    auto frame = clock.frame(10032);
    require(frame.changed == 7 && frame.previous == std::array<int, 3>{23, 59, 59} &&
                frame.current == std::array<int, 3>{0, 0, 0},
            "midnight rolls hours minutes seconds together");
    require(frame.progress > .028f && frame.progress < .029f,
            "animation starts at the wall boundary despite callback delay");
    sample.millisecond = 210;
    clock.observe(sample, 10230);
    require(clock.frame(10230).changed == 7 && clock.frame(10230).progress == .5f,
            "all changing fields share one timeline and redraw does not restart it");
    sample.millisecond = 420;
    clock.observe(sample, 10440);
    require(!clock.frame(10440).active && clock.frame(10440).changed == 0,
            "finite animation ends after 420ms");
    sample = {0, 0, 1, 0, 102, true, false};
    clock.observe(sample, 11020);
    require(clock.frame(11020).changed == 4, "second tick leaves hour and minute static");
    sample = {0, 0, 2, 510, 103, true, false};
    clock.observe(sample, 12530);
    require(!clock.frame(12530).active, "late callbacks snap to current time");
    sample = {1, 0, 0, 0, 3701, true, false};
    clock.observe(sample, 13020);
    require(!clock.frame(13020).active, "forward clock jump never replays missed flips");
    sample = {0, 0, 0, 0, 101, true, false};
    clock.observe(sample, 14020);
    require(!clock.frame(14020).active, "backward clock jump snaps");
    sample = {0, 0, 1, 0, 102, true, false};
    clock.observe(sample, 15020, false);
    require(!clock.frame(15020).active && clock.frame(15020).current[2] == 1,
            "Windows disabled motion still updates the clock");
    clock.reset();
    sample = {11, 59, 0, 0, 1000, false, true};
    clock.observe(sample, 20000);
    sample = {12, 0, 0, 15, 1060, false, true};
    clock.observe(sample, 80015);
    require(clock.frame(80015).changed == 3 && clock.frame(80015).current[0] == 12,
            "hidden seconds still synchronize the minute and 12-hour rollover");
    sample = {12, 0, 59, 0, 1119, false, true};
    clock.observe(sample, 139000);
    require(!clock.frame(139000).active, "hidden seconds do not trigger flips");
    sample.seconds = true;
    clock.observe(sample, 139000);
    require(!clock.frame(139000).active && clock.frame(139000).current[2] == 59,
            "enabling seconds initializes all three fields without stale animation");
    sample = {12, 1, 0, 0, 1120, true, true};
    clock.observe(sample, 140000);
    require(clock.frame(140000).changed == 6, "minute and second share rollover without changing hour");
    sample = {12, 1, 1, 0, 1121, true, true};
    clock.observe(sample, 200000);
    require(!clock.frame(200000).active, "resume after elapsed discontinuity snaps");
    clock.reset();
    require(!clock.frame(200001).active, "reset cancels an outstanding animation");
}
int wmain() {
    flipTests();
    timerTests();
    catalogTests();
    alarmTests();
    upstreamTests();
    persistenceTests();
    layoutTests();
    placementTests();
    std::cout
        << "PASS: " << assertions
        << " assertions (timers, catalog, word phrases, alarms, upstream adapters, Unicode persistence)\n";
    return 0;
}
