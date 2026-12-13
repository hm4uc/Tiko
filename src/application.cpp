#include "application.h"
#include "platform/desktop.h"
#include "platform/dpi.h"
#include "platform/settings.h"
#include "presentation/manager_window.h"
#include "presentation/widget_window.h"
#include <mmsystem.h>
#include <shellapi.h>
#include <shldisp.h>

namespace tiko {
Application::Application() = default;
Application::~Application() {
    windows.clear();
    manager.reset();
    if (controller) {
        tray(false);
        DestroyWindow(controller);
    }
    if (mutex_)
        CloseHandle(mutex_);
}
bool Application::initialize(HINSTANCE inst, bool background, bool portable, const std::wstring &config) {
    instance = inst;
    mutex_ = CreateMutexW(nullptr, FALSE, L"Local\\Tiko.Desktop.Singleton");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        auto other = FindWindowW(L"Tiko.Controller", nullptr);
        if (other)
            PostMessageW(other, WM_APP + 2, 0, 0);
        return false;
    }
    if (!graphics.initialize()) {
        MessageBoxW(nullptr, L"Direct2D initialization failed. Check your Windows installation.", L"Tiko",
                    MB_ICONERROR);
        return false;
    }
    path = config.empty() ? settingsPath(portable) : config;
    if (config.empty())
        syncStartupIfEnabled(path);
    std::wstring error;
    writable_ = loadSettings(path, settings, error);
    if (!writable_)
        MessageBoxW(nullptr,
                    (error + L"\nYour configuration will not be overwritten. Import a valid backup in "
                             L"Settings to continue saving.")
                        .c_str(),
                    L"Tiko", MB_ICONWARNING);
    WNDCLASSEXW cls{sizeof(cls)};
    cls.hInstance = inst;
    cls.lpfnWndProc = procedure;
    cls.lpszClassName = L"Tiko.Controller";
    cls.hIcon = icons.get(inst, MulDiv(32, systemDpi(), 96));
    cls.hIconSm = icons.get(inst, MulDiv(16, systemDpi(), 96));
    RegisterClassExW(&cls);
    controller = CreateWindowExW(WS_EX_TOOLWINDOW, L"Tiko.Controller", L"Tiko", WS_POPUP, 0, 0, 0, 0, nullptr,
                                 nullptr, inst, this);
    if (!controller)
        return false;
    taskbarCreated_ = RegisterWindowMessageW(L"TaskbarCreated");
    tray(true);
    RegisterHotKey(controller, 1, MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, 'T');
    RegisterHotKey(controller, 2, MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, 'L');
    manager = std::make_unique<ManagerWindow>(*this);
    if (!background)
        manager->create();
    if (settings.widgets.empty()) {
        addWidget(L"flip-noir");
    } else {
        for (const auto &w : settings.widgets) {
            auto window = std::make_unique<WidgetWindow>(*this, w.id);
            window->create();
            windows.push_back(std::move(window));
        }
        syncTickTimer();
    }
    bool allAttached = true;
    for (const auto &w : windows)
        allAttached &= w->attachedToDesktop();
    if (!trayReady_ || !allAttached || background) {
        startupRetries_ = 20;
        SetTimer(controller, 3, 1500, nullptr);
    }
    if (!background)
        showManager();
    return true;
}
int Application::run() {
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (manager && IsWindowVisible(manager->hwnd) && IsDialogMessageW(manager->hwnd, &msg))
            continue;
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}
Widget *Application::widget(int id) {
    for (auto &w : settings.widgets)
        if (w.id == id)
            return &w;
    return nullptr;
}
void Application::addWidget(const std::wstring &theme, Mode mode) {
    if (settings.widgets.size() >= 32) {
        notify(L"Tiko", tr(L"Tối đa 32 widget. Xóa một widget để thêm mới.",
                           L"Up to 32 widgets. Remove one to add another."));
        return;
    }
    Widget w;
    w.id = settings.nextId++;
    w.theme = theme;
    w.mode = mode;
    w.timer.setMode(mode, GetTickCount64());
    POINT cursor;
    GetCursorPos(&cursor);
    MONITORINFO monitor{sizeof(monitor)};
    GetMonitorInfoW(MonitorFromPoint(cursor, MONITOR_DEFAULTTOPRIMARY), &monitor);
    float dpi = (manager->hwnd ? windowDpi(manager->hwnd) : systemDpi()) / 96.f;
    w.width = static_cast<int>(360 * dpi);
    w.height = static_cast<int>(220 * dpi);
    placeNewWidget(w, monitor.rcWork, settings.widgets);
    settings.widgets.push_back(w);
    auto window = std::make_unique<WidgetWindow>(*this, w.id);
    window->create();
    windows.push_back(std::move(window));
    manager->selectedWidget = w.id;
    save();
    manager->refresh();
}
void Application::removeWidget(int id) {
    windows.erase(std::remove_if(windows.begin(), windows.end(), [&](const auto &w) { return w->id == id; }),
                  windows.end());
    settings.widgets.erase(std::remove_if(settings.widgets.begin(), settings.widgets.end(),
                                          [&](const Widget &w) { return w.id == id; }),
                           settings.widgets.end());
    if (manager->selectedWidget == id)
        manager->selectedWidget = settings.widgets.empty() ? 0 : settings.widgets.front().id;
    save();
    manager->refresh();
}
void Application::updateWidget(int id) {
    for (auto &window : windows)
        if (window->id == id)
            window->apply();
    save();
    if (manager)
        manager->refresh(false);
}
void Application::showManager() {
    if (!manager->hwnd)
        manager->create();
    manager->show();
}
void Application::viewDesktop() {
    IShellDispatch *shell = nullptr;
    HRESULT result = CoCreateInstance(CLSID_Shell, nullptr, CLSCTX_INPROC_SERVER | CLSCTX_LOCAL_SERVER,
                                      IID_IShellDispatch, reinterpret_cast<void **>(&shell));
    if (SUCCEEDED(result)) {
        result = shell->MinimizeAll();
        shell->Release();
    }
    if (SUCCEEDED(result)) {
        if (manager && manager->hwnd)
            ShowWindow(manager->hwnd, SW_HIDE);
    } else {
        notify(L"Tiko",
               tr(L"Nhấn Win+D để xem đồng hồ trên desktop.", L"Press Win+D to see your desktop clocks."));
    }
}
void Application::recover() {
    for (auto &w : settings.widgets) {
        w.clickThrough = false;
        w.locked = false;
        restoreVisiblePosition(w);
    }
    rebuild(true);
    showManager();
}
void Application::syncTickTimer() {
    bool active = false;
    for (const auto &w : settings.widgets)
        active |= w.mode != Mode::Clock && w.timer.running;
    for (const auto &a : settings.alarms)
        active |= a.enabled || a.snoozeUntil > 0;
    if (active)
        SetTimer(controller, 1, 1000, nullptr);
    else
        KillTimer(controller, 1);
}
void Application::save(bool report) {
    KillTimer(controller, 2);
    syncTickTimer();
    if (!writable_)
        return;
    std::wstring error;
    if (!saveSettings(path, settings, error) && report)
        MessageBoxW(manager ? manager->hwnd : nullptr, error.c_str(), L"Tiko", MB_ICONERROR);
}
void Application::rebuild(bool persist) {
    windows.clear();
    for (const auto &w : settings.widgets) {
        auto window = std::make_unique<WidgetWindow>(*this, w.id);
        window->create();
        windows.push_back(std::move(window));
    }
    if (persist)
        save();
    else
        syncTickTimer();
    if (manager)
        manager->refresh();
}
void Application::applyImportedSettings(Settings candidate) {
    settings = std::move(candidate);
    writable_ = true;
    rebuild(true);
}
void Application::notify(const std::wstring &title, const std::wstring &body, int alarmId) {
    if (alarmId)
        recentAlarm_ = alarmId;
    NOTIFYICONDATAW data{sizeof(data)};
    data.hWnd = controller;
    data.uID = 1;
    data.uFlags = NIF_INFO;
    wcsncpy_s(data.szInfoTitle, title.c_str(), _TRUNCATE);
    wcsncpy_s(data.szInfo, body.c_str(), _TRUNCATE);
    data.dwInfoFlags = NIIF_INFO | NIIF_NOSOUND;
    Shell_NotifyIconW(NIM_MODIFY, &data);
    if (!settings.quiet)
        PlaySoundW(L"SystemExclamation", nullptr, SND_ALIAS | SND_ASYNC | SND_NODEFAULT);
}
void Application::snooze() {
    for (auto &a : settings.alarms)
        if (a.id == recentAlarm_) {
            a.snoozeUntil = unixSeconds() + 300;
            save();
            notify(L"Tiko", tr(L"Nhắc lại sau 5 phút.", L"Snoozed for 5 minutes."));
            return;
        }
}
void Application::tick() {
    SYSTEMTIME now;
    GetLocalTime(&now);
    bool changed = false;
    int64_t day = now.wYear * 10000LL + now.wMonth * 100 + now.wDay;
    for (auto &a : settings.alarms)
        if (alarmDue(a, day, now.wHour * 60 + now.wMinute, unixSeconds())) {
            notify(tr(L"Đến giờ rồi", L"It's time"), a.label, a.id);
            changed = true;
        }
    for (auto &w : settings.widgets)
        if (w.mode != Mode::Clock && w.timer.tick(GetTickCount64())) {
            notify(
                L"Tiko · " + std::wstring(themeById(w.theme).name),
                w.mode == Mode::Pomodoro
                    ? (w.timer.phase == 0
                           ? tr(L"Bắt đầu phiên tập trung tiếp theo.", L"Time for your next focus session.")
                           : tr(L"Đã đến giờ nghỉ. Bạn làm tốt lắm!", L"Time for a break. Nice work!"))
                    : tr(L"Đếm ngược đã kết thúc.", L"Your countdown has finished."));
            changed = true;
        }
    if (changed) {
        save();
        for (auto &w : windows)
            w->render();
    }
    if (manager && IsWindowVisible(manager->hwnd) && (manager->page == 2 || changed))
        manager->refresh(false);
}
bool Application::tray(bool add) {
    NOTIFYICONDATAW data{sizeof(data)};
    data.hWnd = controller;
    data.uID = 1;
    data.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    data.hIcon = icons.get(instance, MulDiv(16, systemDpi(), 96));
    data.uCallbackMessage = WM_APP + 1;
    wcscpy_s(data.szTip, L"Tiko · Ctrl+Alt+T");
    if (!add) {
        trayReady_ = false;
        return Shell_NotifyIconW(NIM_DELETE, &data) != FALSE;
    }
    trayReady_ = Shell_NotifyIconW(NIM_MODIFY, &data) != FALSE || Shell_NotifyIconW(NIM_ADD, &data) != FALSE;
    return trayReady_;
}
void Application::reconcileShell() {
    if (!trayReady_)
        tray(true);
    HWND host = desktopHost();
    bool allAttached = true;
    for (auto &w : windows) {
        if (!w->attachedToDesktop()) {
            if (host)
                w->apply();
            allAttached &= w->attachedToDesktop();
        }
    }
    if ((trayReady_ && allAttached) || --startupRetries_ <= 0)
        KillTimer(controller, 3);
}
void Application::trayMenu() {
    HMENU m = CreatePopupMenu();
    AppendMenuW(m, MF_STRING, 1, tr(L"Mở Tiko", L"Open Tiko").c_str());
    AppendMenuW(m, MF_STRING, 2, tr(L"Thêm đồng hồ", L"Add clock").c_str());
    AppendMenuW(m, MF_STRING, 3, tr(L"Mở khóa / Khôi phục tất cả", L"Unlock / Recover all widgets").c_str());
    if (recentAlarm_)
        AppendMenuW(m, MF_STRING, 4,
                    tr(L"Nhắc lại báo thức sau 5 phút", L"Snooze last alarm for 5 minutes").c_str());
    AppendMenuW(m, MF_STRING | (settings.quiet ? MF_CHECKED : 0), 5,
                tr(L"Tắt âm báo", L"Mute sounds").c_str());
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(m, MF_STRING, 9, tr(L"Thoát Tiko", L"Quit Tiko").c_str());
    POINT p;
    GetCursorPos(&p);
    SetForegroundWindow(controller);
    int cmd = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON, p.x, p.y, 0, controller, nullptr);
    DestroyMenu(m);
    PostMessageW(controller, WM_NULL, 0, 0);
    if (cmd == 1)
        showManager();
    if (cmd == 2)
        addWidget(L"flip-noir");
    if (cmd == 3)
        recover();
    if (cmd == 4)
        snooze();
    if (cmd == 5) {
        settings.quiet = !settings.quiet;
        save();
        manager->refresh();
    }
    if (cmd == 9)
        shutdown();
}
void Application::shutdown() {
    if (exiting_)
        return;
    exiting_ = true;
    KillTimer(controller, 3);
    save(true);
    UnregisterHotKey(controller, 1);
    UnregisterHotKey(controller, 2);
    tray(false);
    PostQuitMessage(0);
}
LRESULT CALLBACK Application::procedure(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    auto *self = reinterpret_cast<Application *>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (msg == WM_NCCREATE) {
        self = static_cast<Application *>(reinterpret_cast<CREATESTRUCTW *>(lp)->lpCreateParams);
        self->controller = hwnd;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
    }
    if (!self)
        return DefWindowProcW(hwnd, msg, wp, lp);
    if (msg == self->taskbarCreated_ && self->taskbarCreated_ != 0) {
        self->tray(true);
        self->rebuild(false);
        return 0;
    }
    switch (msg) {
    case WM_APP + 1:
        if (lp == WM_LBUTTONUP || lp == NIN_BALLOONUSERCLICK)
            self->showManager();
        if (lp == WM_RBUTTONUP || lp == WM_CONTEXTMENU)
            self->trayMenu();
        return 0;
    case WM_APP + 2:
        self->showManager();
        return 0;
    case WM_APP + 10: {
        auto *original = self->widget(static_cast<int>(wp));
        if (!original)
            return 0;
        Widget copy = *original;
        if (self->settings.widgets.size() >= 32)
            return 0;
        copy.id = self->settings.nextId++;
        copy.x += 30;
        copy.y += 30;
        copy.locked = copy.clickThrough = false;
        copy.timer.reset(GetTickCount64());
        self->settings.widgets.push_back(copy);
        auto window = std::make_unique<WidgetWindow>(*self, copy.id);
        window->create();
        self->windows.push_back(std::move(window));
        self->save();
        self->manager->refresh();
        return 0;
    }
    case WM_APP + 11:
        self->removeWidget(static_cast<int>(wp));
        return 0;
    case WM_TIMER:
        if (wp == 1)
            self->tick();
        if (wp == 2)
            self->save();
        if (wp == 3)
            self->reconcileShell();
        if (wp == 99)
            self->shutdown();
        return 0;
    case WM_HOTKEY:
        if (wp == 1)
            self->showManager();
        if (wp == 2)
            self->recover();
        return 0;
    case WM_QUERYENDSESSION:
        self->save();
        return TRUE;
    case WM_ENDSESSION:
        if (wp)
            self->shutdown();
        return 0;
    case WM_TIMECHANGE:
    case WM_POWERBROADCAST: {
        self->tick();
        bool allAttached = true;
        for (auto &w : self->windows) {
            w->render();
            w->schedule();
            allAttached &= w->attachedToDesktop();
        }
        if (!self->trayReady_ || !allAttached) {
            self->startupRetries_ = std::max(self->startupRetries_, 2);
            SetTimer(hwnd, 3, 1500, nullptr);
        }
        break;
    }
    case WM_DISPLAYCHANGE:
        self->tray(true);
        self->rebuild(false);
        return 0;
    case WM_SETTINGCHANGE:
        self->tray(true);
        return 0;
    case WM_CLOSE:
        self->shutdown();
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}
} // namespace tiko
