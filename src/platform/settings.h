#pragma once
#include "../domain/model.h"
#include <windows.h>

namespace tiko {
struct TimeZoneOption {
    std::wstring key;
    std::wstring displayName;
};
const std::vector<TimeZoneOption> &availableTimeZones();
std::wstring settingsPath(bool portable);
bool loadSettings(const std::wstring &path, Settings &settings, std::wstring &error);
bool saveSettings(const std::wstring &path, const Settings &settings, std::wstring &error);
bool startupEnabled();
std::wstring startupCommand(const std::wstring &executable, const std::wstring &configuration);
bool setStartup(bool enabled, const std::wstring &configuration);
bool syncStartupIfEnabled(const std::wstring &configuration);
SYSTEMTIME widgetTime(const Widget &widget, int64_t *wallSecond = nullptr);
std::wstring dateText(const SYSTEMTIME &time, bool vietnamese, const std::wstring &formatId = L"weekday-month");
std::wstring clockText(const SYSTEMTIME &time, bool seconds, bool hour12);
int64_t unixSeconds();
void restoreVisiblePosition(Widget &widget);
void placeNewWidget(Widget &widget, const RECT &workArea, const std::vector<Widget> &existing);
} // namespace tiko
