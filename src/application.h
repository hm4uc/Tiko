#pragma once
#include "domain/model.h"
#include "platform/icons.h"
#include "presentation/drawing.h"
#include <memory>

namespace tiko {
class WidgetWindow;
class ManagerWindow;
class Application {
  public:
    Application();
    Settings settings;
    Graphics graphics;
    Icons icons;
    HINSTANCE instance = nullptr;
    HWND controller = nullptr;
    std::wstring path;
    std::unique_ptr<ManagerWindow> manager;
    std::vector<std::unique_ptr<WidgetWindow>> windows;
    bool initialize(HINSTANCE instance, bool background, bool portable, const std::wstring &config = L"");
    ~Application();
    int run();
    Widget *widget(int id);
    void addWidget(const std::wstring &theme, Mode mode = Mode::Clock);
    void removeWidget(int id);
    void updateWidget(int id);
    void showManager();
    void viewDesktop();
    void recover();
    void save(bool report = false);
    void rebuild(bool persist = false);
    void applyImportedSettings(Settings candidate);
    void notify(const std::wstring &title, const std::wstring &body, int alarmId = 0);
    void snooze();
    void tick();
    bool tray(bool add);
    void trayMenu();
    void shutdown();
    std::wstring tr(const wchar_t *vi, const wchar_t *en) const {
        return settings.vietnamese ? vi : en;
    }

  private:
    HANDLE mutex_ = nullptr;
    UINT taskbarCreated_ = 0;
    int recentAlarm_ = 0, startupRetries_ = 0;
    bool exiting_ = false, writable_ = true, trayReady_ = false;
    void syncTickTimer();
    void reconcileShell();
    static LRESULT CALLBACK procedure(HWND, UINT, WPARAM, LPARAM);
};
} // namespace tiko
