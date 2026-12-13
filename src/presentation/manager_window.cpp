#include "manager_window.h"
#include "../application.h"
#include "../platform/dpi.h"
#include "../platform/settings.h"
#include <commctrl.h>
#include <dwmapi.h>
#include <uxtheme.h>
#include <windowsx.h>

namespace tiko {
ManagerWindow::ManagerWindow(Application &app) : app_(app) {}
ManagerWindow::~ManagerWindow() {
    if (IsWindow(hwnd))
        DestroyWindow(hwnd);
    if (target_)
        target_->Release();
    if (uiFont_)
        DeleteObject(uiFont_);
    if (editBrush_)
        DeleteObject(editBrush_);
}
void ManagerWindow::create() {
    WNDCLASSEXW cls{sizeof(cls)};
    cls.hInstance = app_.instance;
    cls.lpfnWndProc = procedure;
    cls.lpszClassName = L"Tiko.Studio";
    cls.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    UINT dpi = systemDpi();
    cls.hIcon = app_.icons.get(app_.instance, MulDiv(32, dpi, 96));
    cls.hIconSm = app_.icons.get(app_.instance, MulDiv(16, dpi, 96));
    RegisterClassExW(&cls);
    float scale = dpi / 96.f;
    RECT work{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    int width = std::min(static_cast<int>(1280 * scale), static_cast<int>(work.right - work.left - 32)),
        height = std::min(static_cast<int>(850 * scale), static_cast<int>(work.bottom - work.top - 32));
    hwnd = CreateWindowExW(WS_EX_CONTROLPARENT, L"Tiko.Studio", L"Tiko — A little time, beautifully yours.",
                           WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | WS_VSCROLL,
                           work.left + (work.right - work.left - width) / 2,
                           work.top + (work.bottom - work.top - height) / 2, width, height, nullptr, nullptr,
                           app_.instance, this);
    MONITORINFO monitor{sizeof(monitor)};
    GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &monitor);
    RECT actual;
    GetWindowRect(hwnd, &actual);
    width = std::min(static_cast<int>(actual.right - actual.left),
                     static_cast<int>(monitor.rcWork.right - monitor.rcWork.left - 24));
    height = std::min(static_cast<int>(actual.bottom - actual.top),
                      static_cast<int>(monitor.rcWork.bottom - monitor.rcWork.top - 24));
    SetWindowPos(hwnd, nullptr,
                 monitor.rcWork.left + (monitor.rcWork.right - monitor.rcWork.left - width) / 2,
                 monitor.rcWork.top + (monitor.rcWork.bottom - monitor.rcWork.top - height) / 2, width,
                 height, SWP_NOZORDER | SWP_NOACTIVATE);
    refresh();
}
void ManagerWindow::show() {
    refresh();
    ShowWindow(hwnd, SW_RESTORE);
    SetForegroundWindow(hwnd);
}
void ManagerWindow::updateIcons(UINT dpi) {
    SendMessageW(hwnd, WM_SETICON, ICON_BIG,
                 reinterpret_cast<LPARAM>(app_.icons.get(app_.instance, MulDiv(32, dpi, 96))));
    SendMessageW(hwnd, WM_SETICON, ICON_SMALL,
                 reinterpret_cast<LPARAM>(app_.icons.get(app_.instance, MulDiv(16, dpi, 96))));
}
void ManagerWindow::refresh(bool controls) {
    if (!hwnd)
        return;
    BOOL dark = app_.settings.dark;
    DwmSetWindowAttribute(hwnd, 20, &dark, sizeof(dark));
    if (controls)
        KillTimer(hwnd, 3);
    if (controls)
        layoutControls();
    InvalidateRect(hwnd, nullptr, FALSE);
}
void ManagerWindow::destroyControls() {
    rebuilding_ = true;
    for (HWND control : controls_)
        DestroyWindow(control);
    controls_.clear();
    search_ = nullptr;
    rebuilding_ = false;
}
HWND ManagerWindow::control(const wchar_t *cls, const std::wstring &title, DWORD style, int id, Rect r) {
    DWORD ex = wcscmp(cls, L"EDIT") == 0 ? WS_EX_CLIENTEDGE : 0;
    auto child = CreateWindowExW(ex, cls, title.c_str(), WS_CHILD | WS_VISIBLE | WS_TABSTOP | style,
                                 static_cast<int>(r.x * dpi_), static_cast<int>(r.y * dpi_),
                                 static_cast<int>(r.w * dpi_), static_cast<int>(r.h * dpi_), hwnd,
                                 reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), app_.instance, nullptr);
    SendMessageW(child, WM_SETFONT, reinterpret_cast<WPARAM>(uiFont_), TRUE);
    if (app_.settings.dark)
        SetWindowTheme(child, L"DarkMode_Explorer", nullptr);
    else
        SetWindowTheme(child, L"Explorer", nullptr);
    if (wcscmp(cls, L"EDIT") == 0) {
        SendMessageW(child, EM_SETLIMITTEXT, 256, 0);
        SendMessageW(child, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(9, 9));
    }
    controls_.push_back(child);
    return child;
}
void ManagerWindow::label(const std::wstring &title, Rect r) {
    auto child = CreateWindowExW(0, L"STATIC", title.c_str(), WS_CHILD | WS_VISIBLE | SS_LEFT,
                                 static_cast<int>(r.x * dpi_), static_cast<int>(r.y * dpi_),
                                 static_cast<int>(r.w * dpi_), static_cast<int>(r.h * dpi_), hwnd, nullptr,
                                 app_.instance, nullptr);
    SendMessageW(child, WM_SETFONT, reinterpret_cast<WPARAM>(uiFont_), TRUE);
    controls_.push_back(child);
}
Widget *ManagerWindow::selected() {
    auto w = app_.widget(selectedWidget);
    if (w)
        return w;
    if (!app_.settings.widgets.empty()) {
        selectedWidget = app_.settings.widgets.front().id;
        return &app_.settings.widgets.front();
    }
    return nullptr;
}
std::wstring ManagerWindow::textOf(int id) {
    wchar_t out[1024]{};
    GetDlgItemTextW(hwnd, id, out, 1024);
    return out;
}
void ManagerWindow::setText(int id, const std::wstring &s) {
    SetDlgItemTextW(hwnd, id, s.c_str());
}
void ManagerWindow::selectPage(int next) {
    page = next;
    scroll_ = 0;
    keyboard_ = hover_ = -1;
    status_.clear();
    refresh();
}
void ManagerWindow::button(Canvas &c, Rect r, const std::wstring &title, int action, int value,
                           bool primary) {
    const bool dark = app_.settings.dark;
    int index = static_cast<int>(hits_.size());
    auto bg = primary ? 0xB6F36Au : dark ? 0x252A29u : 0xE4E8E2u;
    if (hover_ == index)
        bg = primary ? 0xC5FF83u : dark ? 0x333B35u : 0xD7DED4u;
    c.fill(r, bg, 8);
    c.text(title, {r.x + 9, r.y, r.w - 18, r.h}, 12,
           primary ? 0x192115u
           : dark  ? 0xDDE5DCu
                   : 0x253326u,
           true, DWRITE_TEXT_ALIGNMENT_CENTER);
    if (keyboard_ == index && GetFocus() == hwnd)
        c.stroke({r.x - 2, r.y - 2, r.w + 4, r.h + 4}, 0xB6F36A, 10, 2);
    hits_.push_back({r, action, value, title});
}
LRESULT CALLBACK ManagerWindow::procedure(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    auto *s = reinterpret_cast<ManagerWindow *>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (msg == WM_NCCREATE) {
        s = static_cast<ManagerWindow *>(reinterpret_cast<CREATESTRUCTW *>(lp)->lpCreateParams);
        s->hwnd = hwnd;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(s));
    }
    if (!s)
        return DefWindowProcW(hwnd, msg, wp, lp);
    switch (msg) {
    case WM_CREATE:
        s->dpi_ = windowDpi(hwnd) / 96.f;
        s->updateIcons(windowDpi(hwnd));
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_SHOWWINDOW:
        if (!wp && s->target_) {
            s->target_->Release();
            s->target_ = nullptr;
        }
        break;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        BeginPaint(hwnd, &ps);
        s->render();
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_SIZE:
        if (wp != SIZE_MINIMIZED) {
            if (s->target_)
                s->target_->Resize(D2D1::SizeU(LOWORD(lp), HIWORD(lp)));
            SetTimer(hwnd, 3, 60, nullptr);
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;
    case WM_TIMER:
        if (wp == 3) {
            KillTimer(hwnd, 3);
            s->refresh();
        }
        return 0;
    case WM_EXITSIZEMOVE:
        s->refresh();
        return 0;
    case WM_APP + 8:
        s->refresh(s->page != 0);
        return 0;
    case WM_GETMINMAXINFO: {
        auto *m = reinterpret_cast<MINMAXINFO *>(lp);
        MONITORINFO monitor{sizeof(monitor)};
        GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &monitor);
        m->ptMinTrackSize = {
            std::min(static_cast<LONG>(600 * s->dpi_), monitor.rcWork.right - monitor.rcWork.left),
            std::min(static_cast<LONG>(480 * s->dpi_), monitor.rcWork.bottom - monitor.rcWork.top)};
        return 0;
    }
    case WM_DPICHANGED: {
        s->dpi_ = HIWORD(wp) / 96.f;
        s->updateIcons(HIWORD(wp));
        if (s->target_)
            s->target_->SetDpi(static_cast<float>(HIWORD(wp)), static_cast<float>(HIWORD(wp)));
        auto *r = reinterpret_cast<RECT *>(lp);
        SetWindowPos(hwnd, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top,
                     SWP_NOZORDER | SWP_NOACTIVATE);
        s->refresh();
        return 0;
    }
    case WM_COMMAND:
        s->onCommand(LOWORD(wp), HIWORD(wp));
        return 0;
    case WM_MEASUREITEM: {
        auto *item = reinterpret_cast<MEASUREITEMSTRUCT *>(lp);
        if (item->CtlType == ODT_COMBOBOX) {
            item->itemHeight = static_cast<UINT>(25 * s->dpi_);
            return TRUE;
        }
        break;
    }
    case WM_DRAWITEM: {
        auto *item = reinterpret_cast<DRAWITEMSTRUCT *>(lp);
        if (item->CtlType != ODT_COMBOBOX)
            break;
        bool dark = s->app_.settings.dark, selected = (item->itemState & ODS_SELECTED) != 0;
        COLORREF color = dark ? (selected ? RGB(45, 61, 39) : RGB(30, 37, 32))
                              : (selected ? RGB(217, 235, 198) : RGB(255, 255, 255));
        HBRUSH bg = CreateSolidBrush(color);
        FillRect(item->hDC, &item->rcItem, bg);
        DeleteObject(bg);
        if (item->itemID != static_cast<UINT>(-1)) {
            wchar_t text[1024]{};
            SendMessageW(item->hwndItem, CB_GETLBTEXT, item->itemID, reinterpret_cast<LPARAM>(text));
            auto font = SelectObject(item->hDC, s->uiFont_);
            SetTextColor(item->hDC, dark ? RGB(232, 239, 225) : RGB(35, 48, 35));
            SetBkMode(item->hDC, TRANSPARENT);
            RECT r = item->rcItem;
            r.left += static_cast<LONG>(9 * s->dpi_);
            DrawTextW(item->hDC, text, -1, &r, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
            SelectObject(item->hDC, font);
        }
        if (item->itemState & ODS_FOCUS)
            DrawFocusRect(item->hDC, &item->rcItem);
        return TRUE;
    }
    case WM_APP + 5:
        return s->applyEditor() ? 1 : -1;
    case WM_APP + 6:
        if (s->page == 2)
            if (auto *w = s->selected())
                s->action(11, w->id);
        return 0;
    case WM_APP + 7:
        if (s->page == 3)
            s->alarmEditor();
        return 0;
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLORBTN: {
        HDC dc = reinterpret_cast<HDC>(wp);
        bool dark = s->app_.settings.dark;
        COLORREF background = dark ? (s->page == 3 || s->page == 4 ? RGB(30, 37, 32) : RGB(20, 25, 22))
                                   : (s->page == 3 || s->page == 4 ? RGB(255, 255, 255) : RGB(244, 246, 240));
        SetTextColor(dc, dark ? RGB(224, 232, 221) : RGB(35, 48, 35));
        SetBkColor(dc, background);
        if (!s->editBrush_)
            s->editBrush_ = CreateSolidBrush(background);
        return reinterpret_cast<LRESULT>(s->editBrush_);
    }
    case WM_MOUSEMOVE: {
        float x = GET_X_LPARAM(lp) / s->dpi_, y = GET_Y_LPARAM(lp) / s->dpi_;
        int hover = -1;
        for (int i = static_cast<int>(s->hits_.size()) - 1; i >= 0; --i)
            if (s->hits_[i].rect.contains(x, y)) {
                hover = i;
                break;
            }
        if (hover != s->hover_) {
            s->hover_ = hover;
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        if (hover >= 0)
            SetCursor(LoadCursorW(nullptr, IDC_HAND));
        TRACKMOUSEEVENT track{sizeof(track), TME_LEAVE, hwnd, 0};
        TrackMouseEvent(&track);
        return 0;
    }
    case WM_MOUSELEAVE:
        s->hover_ = -1;
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    case WM_LBUTTONUP: {
        float x = GET_X_LPARAM(lp) / s->dpi_, y = GET_Y_LPARAM(lp) / s->dpi_;
        SetFocus(hwnd);
        for (auto hit = s->hits_.rbegin(); hit != s->hits_.rend(); ++hit)
            if (hit->rect.contains(x, y)) {
                int a = hit->action, v = hit->value;
                s->action(a, v);
                break;
            }
        return 0;
    }
    case WM_GETDLGCODE:
        return DLGC_WANTALLKEYS;
    case WM_KEYDOWN:
        if (wp == VK_TAB && !s->hits_.empty()) {
            int d = GetKeyState(VK_SHIFT) < 0 ? -1 : 1;
            s->keyboard_ =
                (s->keyboard_ + d + static_cast<int>(s->hits_.size())) % static_cast<int>(s->hits_.size());
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
        if ((wp == VK_RETURN || wp == VK_SPACE) && s->keyboard_ >= 0 &&
            s->keyboard_ < static_cast<int>(s->hits_.size())) {
            auto hit = s->hits_[s->keyboard_];
            s->action(hit.action, hit.value);
            return 0;
        }
        if (wp == VK_ESCAPE) {
            ShowWindow(hwnd, SW_HIDE);
            return 0;
        }
        if (wp == VK_F1) {
            s->help();
            return 0;
        }
        if (wp == 'S' && GetKeyState(VK_CONTROL) < 0) {
            s->applyEditor();
            return 0;
        }
        if (wp == VK_SPACE && GetKeyState(VK_CONTROL) < 0) {
            if (auto *w = s->selected())
                s->action(11, w->id);
            return 0;
        }
        if (wp == VK_RETURN && GetKeyState(VK_CONTROL) < 0 && s->page == 3) {
            s->alarmEditor();
            return 0;
        }
        if (wp == 'F' && GetKeyState(VK_CONTROL) < 0 && s->search_) {
            SetFocus(s->search_);
            return 0;
        }
        if (wp == 'N' && GetKeyState(VK_CONTROL) < 0) {
            s->action(4, 0);
            return 0;
        }
        if (wp == VK_OEM_COMMA && GetKeyState(VK_CONTROL) < 0) {
            s->selectPage(4);
            return 0;
        }
        break;
    case WM_MOUSEWHEEL: {
        SCROLLINFO info{sizeof(info), SIF_RANGE | SIF_PAGE};
        GetScrollInfo(hwnd, SB_VERT, &info);
        int next = std::clamp(s->scroll_ - GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA * 90, 0,
                              std::max(0, info.nMax - static_cast<int>(info.nPage) + 1));
        if (next != s->scroll_) {
            s->scroll_ = next;
            SetScrollPos(hwnd, SB_VERT, next, TRUE);
            s->refresh(s->page != 0);
        }
        return 0;
    }
    case WM_VSCROLL: {
        SCROLLINFO info{sizeof(info), SIF_ALL};
        GetScrollInfo(hwnd, SB_VERT, &info);
        int next = s->scroll_;
        switch (LOWORD(wp)) {
        case SB_TOP:
            next = 0;
            break;
        case SB_BOTTOM:
            next = info.nMax;
            break;
        case SB_LINEUP:
            next -= 40;
            break;
        case SB_LINEDOWN:
            next += 40;
            break;
        case SB_PAGEUP:
            next -= info.nPage;
            break;
        case SB_PAGEDOWN:
            next += info.nPage;
            break;
        case SB_THUMBTRACK:
            next = info.nTrackPos;
            break;
        }
        next = std::clamp(next, 0, std::max(0, info.nMax - static_cast<int>(info.nPage) + 1));
        if (next != s->scroll_) {
            s->scroll_ = next;
            SetScrollPos(hwnd, SB_VERT, next, TRUE);
            s->refresh(s->page != 0);
        }
        return 0;
    }
    case WM_CLOSE:
        ShowWindow(hwnd, SW_HIDE);
        return 0;
    case WM_DESTROY:
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}
} // namespace tiko
