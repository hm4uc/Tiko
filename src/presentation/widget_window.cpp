#include "widget_window.h"
#include "../application.h"
#include "../platform/desktop.h"
#include "../platform/settings.h"
#include "manager_window.h"
#include <windowsx.h>

namespace tiko {
WidgetWindow::WidgetWindow(Application &app, int widgetId)
    : id(widgetId), app_(app), flipRenderer_(app.graphics) {}
WidgetWindow::~WidgetWindow() {
    if (IsWindow(hwnd))
        DestroyWindow(hwnd);
    disposeSurface();
}
void WidgetWindow::disposeSurface() {
    if (hwnd)
        KillTimer(hwnd, 3);
    flipRenderer_.clear();
    if (target_) {
        target_->Release();
        target_ = nullptr;
    }
    if (dc_) {
        if (previous_)
            SelectObject(dc_, previous_);
        if (bitmap_)
            DeleteObject(bitmap_);
        DeleteDC(dc_);
    }
    dc_ = nullptr;
    bitmap_ = nullptr;
    previous_ = nullptr;
    bitmapWidth_ = bitmapHeight_ = 0;
}
void WidgetWindow::create() {
    auto *w = app_.widget(id);
    if (!w)
        return;
    WNDCLASSEXW cls{sizeof(cls)};
    cls.hInstance = app_.instance;
    cls.lpfnWndProc = procedure;
    cls.lpszClassName = L"Tiko.Widget";
    cls.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    cls.style = CS_DBLCLKS;
    RegisterClassExW(&cls);
    const RECT bounds = visibleWidgetRect(*w);
    applying_ = true;
    hwnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"Tiko.Widget", L"Tiko clock",
                           WS_POPUP, bounds.left, bounds.top, bounds.right - bounds.left,
                           bounds.bottom - bounds.top, w->topmost ? nullptr : desktopHost(), nullptr,
                           app_.instance, this);
    apply();
    applying_ = true;
    ShowWindow(hwnd, SW_SHOWNOACTIVATE);
    applying_ = false;
    schedule();
    render();
}
bool WidgetWindow::attachedToDesktop() const {
    const auto *w = app_.widget(id);
    if (!w || !hwnd)
        return false;
    if (w->topmost)
        return true;
    HWND host = desktopHost();
    return host != nullptr && GetWindow(hwnd, GW_OWNER) == host;
}
void WidgetWindow::apply() {
    auto *w = app_.widget(id);
    if (!w || !IsWindow(hwnd))
        return;
    KillTimer(hwnd, 3);
    flipClock_.reset();
    flipRenderer_.clear();
    motionPreference();
    applying_ = true;
    HWND host = w->topmost ? nullptr : desktopHost();
    // Keep a top-level layered surface. Reparenting it into Explorer as a child
    // can succeed while DWM never composites its bitmap on recent Windows 11.
    // A popup owned by the desktop stays in desktop order without a cross-
    // process SetParent call (which can also reset DPI awareness).
    if (GetWindow(hwnd, GW_OWNER) != host)
        SetWindowLongPtrW(hwnd, GWLP_HWNDPARENT, reinterpret_cast<LONG_PTR>(host));
    auto ex = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
    if (w->clickThrough)
        ex |= WS_EX_TRANSPARENT;
    else
        ex &= ~static_cast<LONG_PTR>(WS_EX_TRANSPARENT);
    SetWindowLongPtrW(hwnd, GWL_EXSTYLE, ex);
    RECT current{};
    GetWindowRect(hwnd, &current);
    const bool resized = (current.right - current.left) != w->width || (current.bottom - current.top) != w->height;
    SetWindowPos(hwnd, w->topmost ? HWND_TOPMOST : HWND_BOTTOM, 0, 0, w->width, w->height,
                 SWP_NOMOVE | SWP_NOACTIVATE | (resized ? 0 : SWP_NOSIZE));
    applying_ = false;
    schedule();
    render();
}
void WidgetWindow::render() {
    auto *w = app_.widget(id);
    if (!w || !IsWindow(hwnd) || !app_.graphics.factory)
        return;
    RECT client;
    GetClientRect(hwnd, &client);
    int width = client.right, height = client.bottom;
    if (width < 1 || height < 1)
        return;
    if (!dc_ || width != bitmapWidth_ || height != bitmapHeight_) {
        disposeSurface();
        dc_ = CreateCompatibleDC(nullptr);
        BITMAPINFO info{};
        info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth = width;
        info.bmiHeader.biHeight = -height;
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = 32;
        info.bmiHeader.biCompression = BI_RGB;
        void *pixels = nullptr;
        bitmap_ = CreateDIBSection(dc_, &info, DIB_RGB_COLORS, &pixels, nullptr, 0);
        if (!bitmap_ || !dc_) {
            disposeSurface();
            return;
        }
        previous_ = SelectObject(dc_, bitmap_);
        bitmapWidth_ = width;
        bitmapHeight_ = height;
        auto properties = D2D1::RenderTargetProperties(
            D2D1_RENDER_TARGET_TYPE_SOFTWARE,
            D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), 96, 96);
        if (FAILED(app_.graphics.factory->CreateDCRenderTarget(&properties, &target_))) {
            disposeSurface();
            return;
        }
    }
    if (FAILED(target_->BindDC(dc_, &client))) {
        disposeSurface();
        return;
    }
    const bool flip = themeById(w->theme).face == Face::Flip && w->mode == Mode::Clock;
    int64_t wallSecond = 0;
    const auto time = widgetTime(*w, flip ? &wallSecond : nullptr);
    SetPropW(hwnd, L"Tiko.ClockSecond", reinterpret_cast<HANDLE>(static_cast<ULONG_PTR>(time.wSecond) + 1));
    FlipFrame frame;
    if (flip) {
        const FlipSample sample{time.wHour, time.wMinute, time.wSecond, time.wMilliseconds,
                                wallSecond, w->seconds,   w->hour12};
        flipClock_.observe(sample, GetTickCount64(), motion_);
        frame = flipClock_.frame(GetTickCount64());
        SetPropW(hwnd, L"Tiko.FlipProgress",
                 reinterpret_cast<HANDLE>(
                     static_cast<ULONG_PTR>(frame.active ? frame.progress * 1000 + 1 : 1001)));
    } else
        flipClock_.reset();
    target_->BeginDraw();
    target_->Clear(D2D1::ColorF(0, 0.f));
    target_->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
    {
        Canvas c(app_.graphics, target_);
        c.face({0, 0, static_cast<float>(width), static_cast<float>(height)}, themeById(w->theme), *w, time,
               app_.settings.vietnamese, false, flip ? &frame : nullptr, flip ? &flipRenderer_ : nullptr);
    }
    const HRESULT drawResult = target_->EndDraw();
    SetPropW(hwnd, L"Tiko.DrawStatus", reinterpret_cast<HANDLE>(static_cast<ULONG_PTR>(drawResult) + 1));
    if (FAILED(drawResult)) {
        disposeSurface();
        return;
    }
    POINT src{0, 0};
    SIZE size{width, height};
    BLENDFUNCTION blend{AC_SRC_OVER, 0, static_cast<BYTE>(w->opacity), AC_SRC_ALPHA};
    const BOOL presented =
        UpdateLayeredWindow(hwnd, nullptr, nullptr, &size, dc_, &src, 0, &blend, ULW_ALPHA);
    const DWORD presentationError = presented ? ERROR_SUCCESS : GetLastError();
    SetPropW(hwnd, L"Tiko.PresentationStatus",
             reinterpret_cast<HANDLE>(static_cast<ULONG_PTR>(presentationError) + 1));
    if (frame.active) {
        SetTimer(hwnd, 3, frameInterval_, nullptr);
    } else
        KillTimer(hwnd, 3);
}
void WidgetWindow::motionPreference() {
    BOOL enabled = TRUE;
    if (SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &enabled, 0))
        motion_ = enabled != FALSE;
    frameInterval_ = GetSystemMetrics(SM_REMOTESESSION) ? 33 : 16;
}
void WidgetWindow::schedule() {
    KillTimer(hwnd, 1);
    auto *w = app_.widget(id);
    if (!w)
        return;
    if (w->mode != Mode::Clock && !w->timer.running)
        return;
    SYSTEMTIME t;
    GetSystemTime(&t);
    UINT next = (w->seconds || w->mode != Mode::Clock) ? 1000 - t.wMilliseconds
                                                       : (60 - t.wSecond) * 1000 - t.wMilliseconds;
    SetTimer(hwnd, 1, std::max<UINT>(20, next), nullptr);
}
void WidgetWindow::persistBounds() {
    if (applying_)
        return;
    auto *w = app_.widget(id);
    if (!w)
        return;
    RECT r;
    GetWindowRect(hwnd, &r);
    w->x = r.left;
    w->y = r.top;
    w->width = r.right - r.left;
    w->height = r.bottom - r.top;
    SetTimer(app_.controller, 2, 350, nullptr);
}
void WidgetWindow::toggleTimer() {
    auto *w = app_.widget(id);
    if (!w)
        return;
    if (w->mode == Mode::Clock) {
        app_.manager->selectedWidget = id;
        app_.manager->page = 1;
        app_.showManager();
    } else {
        w->timer.toggle(GetTickCount64());
        app_.save();
        render();
        app_.manager->refresh(false);
    }
}
void WidgetWindow::menu() {
    auto *w = app_.widget(id);
    if (!w)
        return;
    HMENU menu = CreatePopupMenu(), faces = CreatePopupMenu(), dateMenu = CreatePopupMenu();
    AppendMenuW(menu, MF_STRING, 1, app_.tr(L"Mở Tiko / Tùy chỉnh", L"Open Tiko / Customize").c_str());
    if (w->mode != Mode::Clock) {
        AppendMenuW(menu, MF_STRING, 2,
                    w->timer.running ? app_.tr(L"Tạm dừng", L"Pause").c_str()
                                     : app_.tr(L"Bắt đầu", L"Start").c_str());
        AppendMenuW(menu, MF_STRING, 3, app_.tr(L"Đặt lại", L"Reset").c_str());
        if (w->mode == Mode::Stopwatch)
            AppendMenuW(menu, MF_STRING, 9, app_.tr(L"Ghi vòng", L"Lap").c_str());
        if (w->mode == Mode::Pomodoro)
            AppendMenuW(menu, MF_STRING, 10, app_.tr(L"Chuyển phiên", L"Skip phase").c_str());
    }
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    for (size_t i = 0; i < themes().size(); ++i)
        AppendMenuW(faces, MF_STRING | (w->theme == themes()[i].id ? MF_CHECKED : 0), 100 + i,
                    themes()[i].name);
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(faces),
                app_.tr(L"Mẫu đồng hồ", L"Clock face").c_str());
    const auto sample = widgetTime(*w);
    for (size_t i = 0; i < dateFormats().size(); ++i)
        AppendMenuW(dateMenu, MF_STRING | (w->dateFormat == dateFormats()[i].id ? MF_CHECKED : 0),
                    300 + i, dateText(sample, app_.settings.vietnamese, dateFormats()[i].id).c_str());
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(dateMenu),
                app_.tr(L"Định dạng ngày", L"Date format").c_str());
    AppendMenuW(menu, MF_STRING | (w->topmost ? MF_CHECKED : 0), 4,
                app_.tr(L"Luôn ở trên cùng", L"Always on top").c_str());
    AppendMenuW(menu, MF_STRING | (w->locked ? MF_CHECKED : 0), 5,
                app_.tr(L"Khóa vị trí", L"Lock position").c_str());
    AppendMenuW(menu, MF_STRING | (w->seconds ? MF_CHECKED : 0), 6,
                app_.tr(L"Hiện giây", L"Show seconds").c_str());
    AppendMenuW(menu, MF_STRING, 7, app_.tr(L"Nhân bản widget", L"Duplicate widget").c_str());
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, 8, app_.tr(L"Xóa widget", L"Remove widget").c_str());
    POINT p;
    GetCursorPos(&p);
    SetForegroundWindow(app_.controller);
    int result = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON, p.x, p.y, 0, app_.controller, nullptr);
    DestroyMenu(menu);
    if (result == 0)
        return;
    if (result == 1) {
        app_.manager->selectedWidget = id;
        app_.manager->page = 1;
        app_.showManager();
        return;
    }
    if (result == 2) {
        toggleTimer();
        return;
    }
    if (result == 3)
        w->timer.reset(GetTickCount64());
    if (result == 4)
        w->topmost = !w->topmost;
    if (result == 5)
        w->locked = !w->locked;
    if (result == 6)
        w->seconds = !w->seconds;
    if (result == 7) {
        // Post to the controller: creating/removing a window must not delete this
        // WidgetWindow while its own message procedure is on the stack.
        PostMessageW(app_.controller, WM_APP + 10, id, 0);
        return;
    }
    if (result == 8) {
        PostMessageW(app_.controller, WM_APP + 11, id, 0);
        return;
    }
    if (result == 9)
        w->timer.lap(GetTickCount64());
    if (result == 10)
        w->timer.skip(GetTickCount64());
    if (result >= 100 && result < 100 + static_cast<int>(themes().size()))
        w->theme = themes()[result - 100].id;
    if (result >= 300 && result < 300 + static_cast<int>(dateFormats().size())) {
        w->dateFormat = dateFormats()[result - 300].id;
        w->date = true;
    }
    app_.updateWidget(id);
}
LRESULT CALLBACK WidgetWindow::procedure(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    auto *self = reinterpret_cast<WidgetWindow *>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (msg == WM_NCCREATE) {
        self = static_cast<WidgetWindow *>(reinterpret_cast<CREATESTRUCTW *>(lp)->lpCreateParams);
        self->hwnd = hwnd;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
    }
    if (!self)
        return DefWindowProcW(hwnd, msg, wp, lp);
    auto *w = self->app_.widget(self->id);
    switch (msg) {
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        BeginPaint(hwnd, &ps);
        EndPaint(hwnd, &ps);
        self->render();
        return 0;
    }
    case WM_TIMER:
        if (wp == 1) {
            // Arm the next boundary before drawing. A draw that crosses the
            // boundary must not postpone an early tick for a whole second.
            self->schedule();
            self->render();
        }
        if (wp == 3)
            self->render();
        return 0;
    case WM_SETTINGCHANGE:
        self->motionPreference();
        self->flipClock_.reset();
        self->render();
        return 0;
    case WM_TIMECHANGE:
    case WM_POWERBROADCAST:
        self->flipClock_.reset();
        self->render();
        self->schedule();
        break;
    case WM_DISPLAYCHANGE:
        if (w) {
            const RECT bounds = visibleWidgetRect(*w);
            self->applying_ = true;
            SetWindowPos(hwnd, nullptr, bounds.left, bounds.top, bounds.right - bounds.left,
                         bounds.bottom - bounds.top, SWP_NOZORDER | SWP_NOACTIVATE);
            self->applying_ = false;
        }
        break;
    case WM_NCHITTEST: {
        if (!w || w->locked || w->clickThrough)
            return HTCLIENT;
        RECT r;
        GetWindowRect(hwnd, &r);
        int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
        const int edge = 10;
        bool left = x < r.left + edge, right = x >= r.right - edge, top = y < r.top + edge,
             bottom = y >= r.bottom - edge;
        if (top && left)
            return HTTOPLEFT;
        if (top && right)
            return HTTOPRIGHT;
        if (bottom && left)
            return HTBOTTOMLEFT;
        if (bottom && right)
            return HTBOTTOMRIGHT;
        if (left)
            return HTLEFT;
        if (right)
            return HTRIGHT;
        if (top)
            return HTTOP;
        if (bottom)
            return HTBOTTOM;
        return HTCLIENT;
    }
    case WM_LBUTTONDOWN:
        if (w && !w->locked) {
            ReleaseCapture();
            SendMessageW(hwnd, WM_NCLBUTTONDOWN, HTCAPTION, 0);
        }
        return 0;
    case WM_LBUTTONDBLCLK:
        self->toggleTimer();
        return 0;
    case WM_CONTEXTMENU:
        self->menu();
        return 0;
    case WM_MOVE:
        self->persistBounds();
        return 0;
    case WM_SIZE:
        self->persistBounds();
        self->render();
        return 0;
    case WM_EXITSIZEMOVE:
        self->app_.save();
        return 0;
    case WM_GETMINMAXINFO: {
        auto *info = reinterpret_cast<MINMAXINFO *>(lp);
        info->ptMinTrackSize = {widgetMinWidth, widgetMinHeight};
        info->ptMaxTrackSize = {widgetMaxWidth, widgetMaxHeight};
        return 0;
    }
    case WM_DPICHANGED: {
        if (!w || w->locked)
            break;
        auto *r = reinterpret_cast<RECT *>(lp);
        POINT p{r->left, r->top};
        SetWindowPos(hwnd, nullptr, p.x, p.y, r->right - r->left, r->bottom - r->top,
                     SWP_NOZORDER | SWP_NOACTIVATE);
        return 0;
    }
    case WM_DESTROY:
        KillTimer(hwnd, 1);
        KillTimer(hwnd, 3);
        return 0;
    case WM_NCDESTROY:
        self->hwnd = nullptr;
        break;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}
} // namespace tiko
