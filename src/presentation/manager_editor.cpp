#include "../application.h"
#include "../platform/settings.h"
#include "manager_window.h"
#include "widget_window.h"
#include <commctrl.h>
#include <commdlg.h>
#include <map>
#include <shellapi.h>

namespace tiko {
namespace {
void selectCombo(HWND c, int value) {
    SendMessageW(c, CB_SETCURSEL, value, 0);
}
int comboValue(HWND hwnd, int id) {
    return static_cast<int>(SendDlgItemMessageW(hwnd, id, CB_GETCURSEL, 0, 0));
}
bool checked(HWND hwnd, int id) {
    return SendDlgItemMessageW(hwnd, id, BM_GETCHECK, 0, 0) == BST_CHECKED;
}
} // namespace
void ManagerWindow::layoutControls() {
    if (!hwnd || rebuilding_)
        return;
    rebuilding_ = true;
    HWND focused = GetFocus();
    int focusedId = GetParent(focused) == hwnd ? GetDlgCtrlID(focused) : 0;
    DWORD selectionStart = 0, selectionEnd = 0;
    if (focusedId)
        SendMessageW(focused, EM_GETSEL, reinterpret_cast<WPARAM>(&selectionStart),
                     reinterpret_cast<LPARAM>(&selectionEnd));
    struct Draft {
        std::wstring text;
        int index = 0;
        bool combo = false, check = false, edit = false;
    };
    std::map<int, Draft> draft;
    if (lastEditorPage_ == page && lastEditorWidget_ == selectedWidget) {
        for (HWND c : controls_) {
            int id = GetDlgCtrlID(c);
            if (id < 100)
                continue;
            wchar_t cls[64]{};
            GetClassNameW(c, cls, 64);
            Draft d;
            d.combo = _wcsicmp(cls, L"COMBOBOX") == 0;
            d.check = _wcsicmp(cls, L"BUTTON") == 0 &&
                      (GetWindowLongPtrW(c, GWL_STYLE) & BS_TYPEMASK) == BS_AUTOCHECKBOX;
            d.edit = _wcsicmp(cls, L"EDIT") == 0;
            d.text = textOf(id);
            if (d.combo)
                d.index = static_cast<int>(SendMessageW(c, CB_GETCURSEL, 0, 0));
            if (d.check)
                d.index = static_cast<int>(SendMessageW(c, BM_GETCHECK, 0, 0));
            if (d.combo || d.check || d.edit)
                draft[id] = d;
        }
    }
    for (HWND c : controls_)
        DestroyWindow(c);
    controls_.clear();
    search_ = nullptr;
    if (!uiFont_ || fontDpi_ != dpi_) {
        if (uiFont_)
            DeleteObject(uiFont_);
        uiFont_ = CreateFontW(-static_cast<int>(13 * dpi_), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                              DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                              DEFAULT_PITCH, L"Segoe UI");
        fontDpi_ = dpi_;
    }
    if (editBrush_) {
        DeleteObject(editBrush_);
        editBrush_ = nullptr;
    }
    RECT client;
    GetClientRect(hwnd, &client);
    float width = client.right / dpi_, height = client.bottom / dpi_;
    const StudioLayout layout(width, height);
    float left = layout.left, content = layout.content;
    auto tr = [&](const wchar_t *vi, const wchar_t *en) { return app_.tr(vi, en); };
    float y = layout.pageTop - scroll_;
    auto combo = [&](int id, Rect r) {
        return control(L"COMBOBOX", L"", CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS | WS_VSCROLL,
                       id, r);
    };
    auto item = [&](HWND c, const std::wstring &value) {
        SendMessageW(c, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(value.c_str()));
    };
    auto check = [&](int id, const std::wstring &title, bool state, Rect r) {
        auto c = control(L"BUTTON", title, BS_AUTOCHECKBOX, id, r);
        SendMessageW(c, BM_SETCHECK, state ? BST_CHECKED : BST_UNCHECKED, 0);
    };
    if (page == 0) {
        search_ = control(L"EDIT", query_, ES_AUTOHSCROLL, 90,
                          {layout.searchX, layout.searchY, layout.searchWidth, 32});
        SendMessageW(search_, EM_SETCUEBANNER, TRUE,
                     reinterpret_cast<LPARAM>(tr(L"Tìm mẫu…", L"Search faces…").c_str()));
    } else if (page == 1 || page == 2) {
        auto c = combo(100, {left, y + 10, content - 156, 280});
        int sel = -1, index = 0;
        for (auto &w : app_.settings.widgets) {
            item(c, L"#" + std::to_wstring(w.id) + L"  " +
                        (w.label.empty() ? themeById(w.theme).name : w.label));
            if (w.id == selectedWidget)
                sel = index;
            ++index;
        }
        if (sel < 0 && !app_.settings.widgets.empty()) {
            selectedWidget = app_.settings.widgets.front().id;
            sel = 0;
        }
        selectCombo(c, sel);
        control(L"BUTTON", page == 1 ? tr(L"+ Widget", L"+ Widget") : tr(L"+ Tập trung", L"+ Focus timer"),
                BS_PUSHBUTTON, 150, {left + content - 144, y + 10, 144, 32});
        auto *w = selected();
        if (w) {
            const auto editor = layout.editor(page, static_cast<float>(scroll_));
            float right = editor.formX, rw = editor.formWidth;
            const float y = editor.formBase;
            if (page == 1) {
                label(tr(L"Mẫu đồng hồ", L"Clock face"), {right, y + 75, rw, 22});
                auto face = combo(101, {right, y + 101, rw, 280});
                int ti = 0;
                for (size_t i = 0; i < themes().size(); ++i) {
                    item(face, themes()[i].name);
                    if (w->theme == themes()[i].id)
                        ti = static_cast<int>(i);
                }
                selectCombo(face, ti);
                label(tr(L"Tên riêng (không bắt buộc)", L"Personal label (optional)"),
                      {right, y + 143, rw, 22});
                control(L"EDIT", w->label, ES_AUTOHSCROLL, 103, {right, y + 169, rw, 30});
                label(tr(L"Múi giờ · tự xử lý DST", L"Time zone · daylight saving aware"),
                      {right, y + 211, rw, 22});
                auto zone = combo(102, {right, y + 237, rw, 280});
                item(zone, tr(L"Giờ hệ thống", L"Windows local time"));
                const auto &zones = availableTimeZones();
                int zi = 0;
                for (size_t i = 0; i < zones.size(); ++i) {
                    item(zone, zones[i].displayName);
                    if (w->zone == zones[i].key)
                        zi = static_cast<int>(i + 1);
                }
                selectCombo(zone, zi);
                float half = (rw - 12) / 2;
                check(110, tr(L"Hiện giây", L"Show seconds"), w->seconds, {right, y + 285, half, 26});
                check(111, tr(L"Hiện ngày", L"Show date"), w->date, {right + half + 12, y + 285, half, 26});
                check(112, tr(L"Định dạng 12 giờ", L"12-hour format"), w->hour12, {right, y + 317, half, 26});
                check(113, tr(L"Luôn trên cùng", L"Always on top"), w->topmost,
                      {right + half + 12, y + 317, half, 26});
                check(114, tr(L"Khóa vị trí", L"Lock position"), w->locked, {right, y + 349, half, 26});
                check(115, tr(L"Xuyên chuột", L"Click-through"), w->clickThrough,
                      {right + half + 12, y + 349, half, 26});
                check(116, tr(L"Ẩn nền", L"Transparent background"), w->transparent,
                      {right, y + 381, rw, 26});
                label(tr(L"Định dạng ngày", L"Date format"), {right, y + 415, rw, 22});
                auto df = combo(104, {right, y + 441, rw, 260});
                const auto sample = widgetTime(*w);
                int dfi = 0;
                for (size_t i = 0; i < dateFormats().size(); ++i) {
                    item(df, dateText(sample, app_.settings.vietnamese, dateFormats()[i].id));
                    if (w->dateFormat == dateFormats()[i].id)
                        dfi = static_cast<int>(i);
                }
                selectCombo(df, dfi);
                const float opW = 88.f;
                const float dimW = (rw - opW - 16.f) / 2.f;
                label(tr(L"Độ rõ (50–255)", L"Opacity (50–255)"), {right, y + 485, opW, 22});
                control(L"EDIT", std::to_wstring(w->opacity), ES_NUMBER | ES_AUTOHSCROLL, 120,
                        {right, y + 513, opW, 30});
                label(tr(L"Rộng (px)", L"Width (px)"), {right + opW + 8, y + 485, dimW, 22});
                control(L"EDIT", std::to_wstring(w->width), ES_NUMBER | ES_AUTOHSCROLL, 121,
                        {right + opW + 8, y + 513, dimW, 30});
                label(tr(L"Cao (px)", L"Height (px)"), {right + opW + 16 + dimW, y + 485, dimW, 22});
                control(L"EDIT", std::to_wstring(w->height), ES_NUMBER | ES_AUTOHSCROLL, 122,
                        {right + opW + 16 + dimW, y + 513, dimW, 30});
                control(L"BUTTON", tr(L"Màu nhấn…", L"Accent color…"), BS_PUSHBUTTON, 140,
                        {right, y + 559, half, 33});
                control(L"BUTTON", tr(L"Font chữ…", L"Typeface…"), BS_PUSHBUTTON, 141,
                        {right + half + 12, y + 559, half, 33});
                control(L"BUTTON", tr(L"Đặt lại màu & font", L"Reset color & typeface"), BS_PUSHBUTTON, 142,
                        {right, y + 604, rw, 31});
            } else {
                label(tr(L"Chế độ", L"Timer mode"), {right, y + 75, rw, 23});
                auto mode = combo(105, {right, y + 103, rw, 190});
                item(mode, tr(L"Đếm ngược", L"Countdown"));
                item(mode, tr(L"Bấm giờ", L"Stopwatch"));
                item(mode, L"Pomodoro");
                item(mode, tr(L"Đồng hồ thường", L"Desktop clock"));
                selectCombo(mode, w->mode == Mode::Clock ? 3 : static_cast<int>(w->mode) - 1);
                label(tr(L"Đếm ngược (phút, 1–1440)", L"Countdown minutes (1–1440)"),
                      {right, y + 153, rw, 23});
                control(L"EDIT", std::to_wstring(w->timer.duration / 60000), ES_NUMBER, 106,
                        {right, y + 182, 100, 31});
                label(tr(L"Pomodoro: tập trung / nghỉ / nghỉ dài", L"Pomodoro: focus / break / long break"),
                      {right, y + 233, rw, 23});
                const float third = (rw - 16) / 3;
                control(L"EDIT", std::to_wstring(w->timer.focusMinutes), ES_NUMBER, 107,
                        {right, y + 263, third, 31});
                control(L"EDIT", std::to_wstring(w->timer.breakMinutes), ES_NUMBER, 108,
                        {right + third + 8, y + 263, third, 31});
                control(L"EDIT", std::to_wstring(w->timer.longBreakMinutes), ES_NUMBER, 109,
                        {right + 2 * third + 16, y + 263, third, 31});
                label(tr(L"Nghỉ dài sau 4 phiên. Tự chuyển phiên.",
                         L"A long break every 4 rounds. Auto advance."),
                      {right, y + 311, rw, 42});
            }
        }
    } else if (page == 3) {
        label(tr(L"Giờ (HH:mm)", L"Time (HH:mm)"), {left + 20, y + 52, 100, 23});
        Alarm *editing = nullptr;
        for (auto &alarm : app_.settings.alarms)
            if (alarm.id == editingAlarm_)
                editing = &alarm;
        wchar_t alarmTime[16] = L"09:00";
        if (editing)
            swprintf(alarmTime, 16, L"%02d:%02d", editing->hour, editing->minute);
        control(L"EDIT", alarmTime, ES_AUTOHSCROLL, 200, {left + 20, y + 84, 100, 32});
        label(tr(L"Lời nhắc", L"Reminder"), {left + 138, y + 52, content - 320, 23});
        control(L"EDIT", editing ? editing->label : tr(L"Đến giờ nghỉ rồi", L"Time for a break"),
                ES_AUTOHSCROLL, 201, {left + 138, y + 84, std::max(130.f, content - 450), 32});
        float repeatX = left + std::max(285.f, content - 294);
        auto c = combo(202, {repeatX, y + 48, 128, 130});
        item(c, tr(L"Hằng ngày", L"Every day"));
        item(c, tr(L"Một lần", L"Once"));
        selectCombo(c, editing && !editing->daily ? 1 : 0);
    } else if (page == 4) {
        label(tr(L"Ngôn ngữ", L"Language"), {left + 22, y + 61, 160, 24});
        auto lang = combo(300, {left + content - 211, y + 58, 187, 110});
        item(lang, L"Tiếng Việt");
        item(lang, L"English");
        selectCombo(lang, app_.settings.vietnamese ? 0 : 1);
        check(301, tr(L"Giao diện tối", L"Dark appearance"), app_.settings.dark,
              {left + 22, y + 111, content - 44, 30});
        check(302, tr(L"Khởi động cùng Windows", L"Start with Windows"), startupEnabled(),
              {left + 22, y + 154, content - 44, 30});
        check(303, tr(L"Tắt âm báo (vẫn hiện thông báo)", L"Mute sounds (keep notifications)"),
              app_.settings.quiet, {left + 22, y + 197, content - 44, 30});
    }
    // Keep unfinished edits through window resizing and scrolling. Switching to
    // another widget/page intentionally starts a new editor draft.
    for (auto &entry : draft) {
        if (entry.first == 100 || entry.first >= 300)
            continue;
        auto c = GetDlgItem(hwnd, entry.first);
        if (!c)
            continue;
        if (entry.second.combo)
            selectCombo(c, entry.second.index);
        if (entry.second.check)
            SendMessageW(c, BM_SETCHECK, entry.second.index, 0);
        if (entry.second.edit)
            SetWindowTextW(c, entry.second.text.c_str());
    }
    lastEditorPage_ = page;
    lastEditorWidget_ = selectedWidget;
    for (HWND c : controls_) {
        RECT r;
        GetWindowRect(c, &r);
        POINT top{r.left, r.top};
        ScreenToClient(hwnd, &top);
        // Combo height is the drop-down height, not its visible row height.
        float topDip = top.y / dpi_;
        if (page != 0 && (topDip < layout.viewportTop(page) || topDip + 28 > layout.viewportBottom(page)))
            ShowWindow(c, SW_HIDE);
    }
    rebuilding_ = false;
    if (focusedId && lastEditorPage_ == page && lastEditorWidget_ == selectedWidget) {
        HWND restored = GetDlgItem(hwnd, focusedId);
        if (restored && IsWindowVisible(restored)) {
            SetFocus(restored);
            wchar_t name[32]{};
            GetClassNameW(restored, name, 32);
            if (_wcsicmp(name, L"EDIT") == 0)
                SendMessageW(restored, EM_SETSEL, selectionStart, selectionEnd);
        }
    }
}
bool ManagerWindow::applyEditor() {
    auto *w = selected();
    if (!w)
        return false;
    auto tr = [&](const wchar_t *vi, const wchar_t *en) { return app_.tr(vi, en); };
    if (page == 1) {
        auto opacity = textOf(120);
        wchar_t *end = nullptr;
        long n = wcstol(opacity.c_str(), &end, 10);
        if (opacity.empty() || *end || n < 50 || n > 255) {
            MessageBoxW(hwnd,
                        tr(L"Độ rõ phải từ 50 đến 255.", L"Opacity must be between 50 and 255.").c_str(),
                        L"Tiko", MB_ICONINFORMATION);
            return false;
        }
        auto parseDim = [&](int id, int minVal, int maxVal) -> int {
            auto s = textOf(id);
            wchar_t *dimEnd = nullptr;
            long v = wcstol(s.c_str(), &dimEnd, 10);
            return s.empty() || *dimEnd || v < minVal || v > maxVal ? -1 : static_cast<int>(v);
        };
        int newWidth = parseDim(121, widgetMinWidth, widgetMaxWidth);
        int newHeight = parseDim(122, widgetMinHeight, widgetMaxHeight);
        if (newWidth < 0 || newHeight < 0) {
            MessageBoxW(
                hwnd,
                tr(L"Kích thước hợp lệ: Rộng 160–7680 px, Cao 100–4320 px.",
                   L"Valid size: Width 160–7680 px, Height 100–4320 px.")
                    .c_str(),
                L"Tiko", MB_ICONINFORMATION);
            return false;
        }
        int ti = comboValue(hwnd, 101);
        if (ti >= 0 && ti < static_cast<int>(themes().size()))
            w->theme = themes()[ti].id;
        int zi = comboValue(hwnd, 102);
        const auto &zones = availableTimeZones();
        w->zone = zi > 0 && zi <= static_cast<int>(zones.size()) ? zones[zi - 1].key : L"";
        w->label = textOf(103);
        int dfi = comboValue(hwnd, 104);
        if (dfi >= 0 && dfi < static_cast<int>(dateFormats().size()))
            w->dateFormat = dateFormats()[dfi].id;
        w->opacity = static_cast<int>(n);
        w->width = newWidth;
        w->height = newHeight;
        w->seconds = checked(hwnd, 110);
        w->date = checked(hwnd, 111);
        w->hour12 = checked(hwnd, 112);
        w->topmost = checked(hwnd, 113);
        w->locked = checked(hwnd, 114);
        w->clickThrough = checked(hwnd, 115);
        w->transparent = checked(hwnd, 116);
    } else if (page == 2) {
        auto read = [&](int id, int max) -> int {
            auto s = textOf(id);
            wchar_t *end = nullptr;
            auto n = wcstol(s.c_str(), &end, 10);
            return s.empty() || *end || n < 1 || n > max ? -1 : static_cast<int>(n);
        };
        int minutes = read(106, 1440), focus = read(107, 240), rest = read(108, 120),
            longRest = read(109, 240);
        int mi = comboValue(hwnd, 105);
        if (mi < 0 || mi > 3)
            return false;
        Mode mode = mi == 3 ? Mode::Clock : static_cast<Mode>(mi + 1);
        if ((mode == Mode::Countdown && minutes < 0) ||
            (mode == Mode::Pomodoro && (focus < 0 || rest < 0 || longRest < 0))) {
            MessageBoxW(
                hwnd,
                tr(L"Nhập thời lượng hợp lệ: tập trung/nghỉ dài 1–240, nghỉ ngắn 1–120, đếm ngược 1–1440 "
                   L"phút.",
                   L"Enter valid minutes: focus/long break 1–240, short break 1–120, countdown 1–1440.")
                    .c_str(),
                L"Tiko", MB_ICONINFORMATION);
            return false;
        }
        auto &t = w->timer;
        bool changed = w->mode != mode;
        if (focus > 0 && rest > 0 && longRest > 0) {
            changed |= mode == Mode::Pomodoro &&
                       (t.focusMinutes != focus || t.breakMinutes != rest || t.longBreakMinutes != longRest);
            t.focusMinutes = focus;
            t.breakMinutes = rest;
            t.longBreakMinutes = longRest;
        }
        if (mode == Mode::Countdown && t.duration != minutes * 60000LL) {
            changed = true;
            t.duration = minutes * 60000LL;
        }
        if (changed) {
            w->mode = mode;
            t.setMode(mode, GetTickCount64());
        }
    }
    app_.updateWidget(w->id);
    app_.save(true);
    status_ = tr(L"Đã lưu. Widget đã được cập nhật.", L"Saved. Your widget is up to date.");
    refresh(false);
    return true;
}
void ManagerWindow::onCommand(int id, int code) {
    if (rebuilding_)
        return;
    if (id == 90 && code == EN_CHANGE) {
        query_ = textOf(90);
        scroll_ = 0;
        refresh(false);
        return;
    }
    if (id == 100 && code == CBN_SELCHANGE) {
        int index = comboValue(hwnd, 100);
        if (index >= 0 && index < static_cast<int>(app_.settings.widgets.size())) {
            selectedWidget = app_.settings.widgets[index].id;
            lastEditorWidget_ = -1;
            refresh();
        }
        return;
    }
    if (id == 150 && code == BN_CLICKED) {
        app_.addWidget(themes()[selectedTheme].id, page == 2 ? Mode::Pomodoro : Mode::Clock);
        lastEditorWidget_ = -1;
        refresh();
        return;
    }
    if (id == 140 && code == BN_CLICKED)
        chooseAccent();
    if (id == 141 && code == BN_CLICKED)
        chooseFont();
    if (id == 142 && code == BN_CLICKED) {
        if (auto *w = selected()) {
            w->customAccent = false;
            w->font = L"Segoe UI";
            app_.updateWidget(w->id);
        }
    }
    if (id == 300 && code == CBN_SELCHANGE) {
        app_.settings.vietnamese = comboValue(hwnd, 300) == 0;
        lastEditorPage_ = -1;
        app_.save();
        for (auto &w : app_.windows)
            app_.updateWidget(w->id);
        refresh();
    }
    if (id == 301 && code == BN_CLICKED) {
        app_.settings.dark = checked(hwnd, 301);
        app_.save();
        refresh();
    }
    if (id == 302 && code == BN_CLICKED) {
        if (!setStartup(checked(hwnd, 302), app_.path))
            MessageBoxW(hwnd, L"Could not update Windows startup settings.", L"Tiko", MB_ICONERROR);
        refresh();
    }
    if (id == 303 && code == BN_CLICKED) {
        app_.settings.quiet = checked(hwnd, 303);
        app_.save();
    }
}
void ManagerWindow::action(int a, int value) {
    switch (a) {
    case 1:
        selectPage(value);
        break;
    case 2:
        category_ = value;
        scroll_ = 0;
        refresh(false);
        break;
    case 3:
        selectedTheme = value;
        refresh(false);
        break;
    case 4:
        app_.addWidget(themes()[selectedTheme].id);
        status_ = app_.tr(L"Đã thêm đồng hồ. Bấm ‘Xem desktop’ để hiển thị trên wallpaper hiện tại.",
                          L"Clock added. Choose View desktop to see it on your current wallpaper.");
        refresh(false);
        break;
    case 5:
        applyEditor();
        break;
    case 8:
        PostMessageW(app_.controller, WM_APP + 10, value, 0);
        break;
    case 9:
        app_.recover();
        break;
    case 10:
        app_.removeWidget(value);
        break;
    case 11: {
        if (!applyEditor())
            break;
        auto *w = app_.widget(value);
        if (!w || w->mode == Mode::Clock)
            break;
        w->timer.toggle(GetTickCount64());
        app_.updateWidget(value);
        refresh(false);
        break;
    }
    case 12:
        if (auto *w = app_.widget(value)) {
            w->timer.reset(GetTickCount64());
            app_.updateWidget(value);
        }
        break;
    case 13:
        if (auto *w = app_.widget(value)) {
            w->timer.lap(GetTickCount64());
            app_.save();
            refresh(false);
        }
        break;
    case 14:
        if (auto *w = app_.widget(value)) {
            w->timer.skip(GetTickCount64());
            app_.updateWidget(value);
            refresh(false);
        }
        break;
    case 15:
        alarmEditor();
        break;
    case 16:
        help();
        break;
    case 17:
        for (auto &alarm : app_.settings.alarms)
            if (alarm.id == value) {
                alarm.enabled = !alarm.enabled;
                if (!alarm.enabled)
                    alarm.snoozeUntil = 0;
            }
        app_.save();
        refresh(false);
        break;
    case 18:
        app_.settings.alarms.erase(std::remove_if(app_.settings.alarms.begin(), app_.settings.alarms.end(),
                                                  [&](const Alarm &alarm) { return alarm.id == value; }),
                                   app_.settings.alarms.end());
        if (editingAlarm_ == value) {
            editingAlarm_ = 0;
            lastEditorPage_ = -1;
            refresh();
        }
        app_.save();
        refresh(false);
        break;
    case 19:
        for (auto &alarm : app_.settings.alarms)
            if (alarm.id == value)
                alarm.snoozeUntil = unixSeconds() + 300;
        app_.save();
        status_ = app_.tr(L"Sẽ nhắc lại sau 5 phút.", L"Snoozed for 5 minutes.");
        refresh(false);
        break;
    case 20:
        configFile(false);
        break;
    case 21:
        configFile(true);
        break;
    case 22: {
        auto folder = app_.path.substr(0, app_.path.find_last_of(L"\\/"));
        ShellExecuteW(hwnd, L"open", folder.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        break;
    }
    case 23:
        MessageBoxW(hwnd,
                    L"Tiko 0.1.0 · MIT License\n\nNative desktop clocks for Windows.\n\nIncludes "
                    L"window_pos, world_format and world_clock from\nbnayahu/desktop-clock · Copyright 2026 "
                    L"Jonathan Bnayahu.\nApache-2.0. See THIRD_PARTY_NOTICES.md and licenses/.\n\nDirect2D / "
                    L"DirectWrite / Win32 are provided by Windows.",
                    L"Tiko · Credits", MB_OK | MB_ICONINFORMATION);
        break;
    case 24:
        editingAlarm_ = value;
        scroll_ = 0;
        lastEditorPage_ = -1;
        refresh();
        break;
    case 25:
        app_.viewDesktop();
        break;
    }
}
void ManagerWindow::alarmEditor() {
    if (app_.settings.alarms.size() >= 32 && !editingAlarm_) {
        MessageBoxW(hwnd, L"Maximum 32 alarms.", L"Tiko", MB_ICONINFORMATION);
        return;
    }
    auto time = textOf(200);
    int h = -1, m = -1;
    wchar_t extra;
    if (swscanf(time.c_str(), L"%d:%d%c", &h, &m, &extra) != 2 || h < 0 || h > 23 || m < 0 || m > 59) {
        MessageBoxW(
            hwnd,
            app_.tr(L"Nhập giờ hợp lệ, ví dụ 09:30.", L"Enter a valid time, for example 09:30.").c_str(),
            L"Tiko", MB_ICONINFORMATION);
        return;
    }
    Alarm a;
    a.id = editingAlarm_ ? editingAlarm_ : app_.settings.nextId++;
    a.hour = h;
    a.minute = m;
    a.label = textOf(201);
    if (a.label.empty())
        a.label = L"Tiko";
    a.daily = comboValue(hwnd, 202) == 0;
    bool replaced = false;
    for (auto &old : app_.settings.alarms)
        if (old.id == editingAlarm_) {
            old = a;
            replaced = true;
            break;
        }
    if (!replaced)
        app_.settings.alarms.push_back(a);
    editingAlarm_ = 0;
    lastEditorPage_ = -1;
    app_.save(true);
    refresh();
}
void ManagerWindow::chooseAccent() {
    auto *w = selected();
    if (!w)
        return;
    static COLORREF colors[16]{};
    uint32_t color = w->customAccent ? w->accent : themeById(w->theme).accent;
    CHOOSECOLORW choose{sizeof(choose)};
    choose.hwndOwner = hwnd;
    choose.lpCustColors = colors;
    choose.rgbResult = RGB(color >> 16, (color >> 8) & 255, color & 255);
    choose.Flags = CC_FULLOPEN | CC_RGBINIT;
    if (ChooseColorW(&choose)) {
        w->customAccent = true;
        w->accent = (GetRValue(choose.rgbResult) << 16) | (GetGValue(choose.rgbResult) << 8) |
                    GetBValue(choose.rgbResult);
        app_.updateWidget(w->id);
    }
}
void ManagerWindow::chooseFont() {
    auto *w = selected();
    if (!w)
        return;
    LOGFONTW font{};
    wcsncpy_s(font.lfFaceName, w->font.c_str(), _TRUNCATE);
    font.lfHeight = -16;
    CHOOSEFONTW choose{sizeof(choose)};
    choose.hwndOwner = hwnd;
    choose.lpLogFont = &font;
    choose.Flags = CF_SCREENFONTS | CF_INITTOLOGFONTSTRUCT | CF_NOVERTFONTS;
    if (ChooseFontW(&choose)) {
        w->font = font.lfFaceName;
        app_.updateWidget(w->id);
    }
}
void ManagerWindow::configFile(bool importing) {
    wchar_t file[MAX_PATH] = L"tiko-settings.ini";
    OPENFILENAMEW dialog{sizeof(dialog)};
    dialog.hwndOwner = hwnd;
    dialog.lpstrFile = file;
    dialog.nMaxFile = MAX_PATH;
    dialog.lpstrFilter = L"Tiko settings (*.ini)\0*.ini\0\0";
    dialog.lpstrDefExt = L"ini";
    dialog.Flags =
        OFN_NOCHANGEDIR | OFN_PATHMUSTEXIST | (importing ? OFN_FILEMUSTEXIST : OFN_OVERWRITEPROMPT);
    if (!(importing ? GetOpenFileNameW(&dialog) : GetSaveFileNameW(&dialog)))
        return;
    std::wstring error;
    if (importing) {
        Settings candidate;
        if (!loadSettings(file, candidate, error)) {
            MessageBoxW(hwnd, error.c_str(), L"Tiko", MB_ICONERROR);
            return;
        }
        if (MessageBoxW(hwnd,
                        app_.tr(L"Thay thế widget và báo thức hiện tại bằng cấu hình này?",
                                L"Replace current widgets and alarms with this configuration?")
                            .c_str(),
                        L"Tiko", MB_YESNO | MB_ICONQUESTION) != IDYES)
            return;
        // Preserve a recoverable copy before replacing the current configuration.
        if (GetFileAttributesW(app_.path.c_str()) != INVALID_FILE_ATTRIBUTES &&
            !CopyFileW(app_.path.c_str(), (app_.path + L".bak").c_str(), FALSE)) {
            MessageBoxW(hwnd, L"Could not back up the current configuration. Import cancelled.", L"Tiko",
                        MB_ICONERROR);
            return;
        }
        selectedWidget = 0;
        lastEditorPage_ = -1;
        app_.applyImportedSettings(std::move(candidate));
        refresh();
    } else if (!saveSettings(file, app_.settings, error)) {
        MessageBoxW(hwnd, error.c_str(), L"Tiko", MB_ICONERROR);
        return;
    }
    status_ = app_.tr(L"Hoàn tất. Cấu hình đã được lưu an toàn.", L"Done. Your setup is safely saved.");
    refresh(false);
}
void ManagerWindow::help() {
    MessageBoxW(
        hwnd,
        app_.tr(L"THÊM ĐỒNG HỒ\nChọn mẫu trong Thư viện → Đặt lên desktop.\n\nDI CHUYỂN & KÍCH THƯỚC\nKéo "
                L"phần thân để di chuyển; kéo mép/góc để đổi kích thước.\nNhấp phải widget để đổi mẫu, khóa, "
                L"hiện giây hoặc tùy chỉnh.\n\nHẸN GIỜ\nVào Tập trung, chọn widget và chế độ. Áp dụng thời "
                L"lượng rồi Bắt đầu.\nNhấp đúp widget hẹn giờ để bắt đầu / tạm dừng.\n\nKHÔI "
                L"PHỤC\nCtrl+Alt+T: mở Tiko. Ctrl+Alt+L: mở khóa và tắt xuyên chuột.\nBiểu tượng khay hệ "
                L"thống cũng có menu khôi phục.\n\nĐóng cửa sổ này sẽ giữ Tiko chạy trong khay. Chọn Thoát "
                L"trong khay để dừng.\nMáy ngủ/tắt sẽ không phát báo thức. Báo thức không đánh thức máy.",
                L"ADD A CLOCK\nSelect a face in Discover → Add to desktop.\n\nMOVE & RESIZE\nDrag the body "
                L"to move. Drag an edge or corner to resize.\nRight-click a widget for its face, seconds, "
                L"lock and settings.\n\nTIMERS\nOpen Focus & timers, select a widget and a mode. Apply "
                L"durations, then Start.\nDouble-click a timer widget to start / "
                L"pause.\n\nRECOVERY\nCtrl+Alt+T: open Tiko. Ctrl+Alt+L: unlock and disable "
                L"click-through.\nThe system tray also has a recovery command.\n\nClosing this window keeps "
                L"Tiko in the tray. Choose Quit in the tray to exit.\nAlarms do not wake a sleeping or "
                L"powered-off PC.")
            .c_str(),
        app_.tr(L"Tiko · Hướng dẫn", L"Tiko · Quick guide").c_str(), MB_OK | MB_ICONINFORMATION);
}
} // namespace tiko
