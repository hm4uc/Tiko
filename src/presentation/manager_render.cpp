#include "../application.h"
#include "../platform/settings.h"
#include "manager_window.h"
#include <cmath>
#include <cwctype>

namespace tiko {
void ManagerWindow::render() {
    RECT client;
    GetClientRect(hwnd, &client);
    if (client.right < 1 || client.bottom < 1)
        return;
    if (!target_) {
        auto p = D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_SOFTWARE,
                                              D2D1::PixelFormat(DXGI_FORMAT_UNKNOWN, D2D1_ALPHA_MODE_IGNORE),
                                              96 * dpi_, 96 * dpi_);
        if (FAILED(app_.graphics.factory->CreateHwndRenderTarget(
                p, D2D1::HwndRenderTargetProperties(hwnd, D2D1::SizeU(client.right, client.bottom)),
                &target_)))
            return;
    }
    const float width = client.right / dpi_, height = client.bottom / dpi_;
    const StudioLayout layout(width, height);
    const float sidebar = layout.sidebar, left = layout.left, content = layout.content;
    bool dark = app_.settings.dark;
    uint32_t bg = dark ? 0x141916 : 0xF4F6F0, fg = dark ? 0xEEF1E9 : 0x253024,
             muted = dark ? 0x8E9C8E : 0x6D7C6B, panel = dark ? 0x1E2520 : 0xFFFFFF,
             line = dark ? 0x2D362E : 0xDFE6DA;
    auto tr = [&](const wchar_t *vi, const wchar_t *en) { return app_.tr(vi, en); };
    hits_.clear();
    target_->BeginDraw();
    target_->Clear(D2D1::ColorF(bg));
    Canvas c(app_.graphics, target_);
    c.fill({0, 0, sidebar, height}, dark ? 0x101512 : 0xEAEFE4);
    c.line(sidebar, 0, sidebar, height, line);
    c.fill({24, 26, 32, 32}, 0xB6F36A, 10);
    c.line(40, 33, 40, 49, 0x20311D, 2);
    c.line(40, 42, 47, 42, 0x20311D, 2);
    c.circle(40, 42, 2, 0x20311D);
    if (sidebar > 100) {
        c.text(L"tiko", {68, 19, 112, 40}, 30, fg, true);
        c.text(L"A MOMENT OF YOUR OWN", {24, 69, 150, 22}, 8, muted, true);
    }
    const wchar_t *viNav[] = {L"Thư viện", L"Widget của tôi", L"Tập trung", L"Báo thức", L"Cài đặt"};
    const wchar_t *enNav[] = {L"Discover", L"My widgets", L"Focus & timers", L"Alarms", L"Settings"};
    const wchar_t *symbols[] = {L"◫", L"▣", L"◷", L"♧", L"⚙"};
    for (int i = 0; i < 5; ++i) {
        Rect r{12, 112.f + i * 49, sidebar - 24, 41};
        int hitIndex = static_cast<int>(hits_.size());
        if (page == i)
            c.fill(r, dark ? 0x263323 : 0xD8E5C9, 8);
        else if (hover_ == hitIndex)
            c.fill(r, panel, 8);
        c.text(symbols[i], {24, r.y, 28, 41}, 22, page == i ? dark ? 0xB6F36A : 0x466834 : muted, false,
               DWRITE_TEXT_ALIGNMENT_CENTER);
        if (sidebar > 100)
            c.text(tr(viNav[i], enNav[i]), {63, r.y, sidebar - 73, 41}, 12, page == i ? fg : muted,
                   page == i);
        if (keyboard_ == hitIndex && GetFocus() == hwnd)
            c.stroke(r, 0xB6F36A, 8, 2);
        hits_.push_back({r, 1, i, tr(viNav[i], enNav[i])});
    }
    if (sidebar > 100) {
        c.fill({18, height - 128, sidebar - 36, 64}, panel, 10);
        c.circle(34, height - 107, 3, 0xB6F36A);
        c.text(tr(L"Native. Nhẹ. Riêng tư.", L"Native. Light. Yours."), {45, height - 121, 130, 25}, 10, fg,
               true);
        c.text(L"100% offline · v0.1.0", {31, height - 98, 142, 22}, 9, muted);
    }
    button(c, {18, height - 49, sidebar - 36, 30},
           sidebar > 100 ? tr(L"Hướng dẫn  F1", L"Quick guide  F1") : L"?", 16);
    const wchar_t *viTitles[] = {L"Một góc nhỏ, đúng gu bạn.", L"Không gian thời gian của bạn.",
                                 L"Dành thời gian cho điều quan trọng.", L"Đúng lúc, đúng việc.",
                                 L"Tiko, theo cách của bạn."};
    const wchar_t *enTitles[] = {L"A little time. A lot of you.", L"Your time, your space.",
                                 L"Make room for deep work.", L"Right on time.", L"Make yourself at home."};
    const wchar_t *viSubs[] = {L"24 mẫu native. Chọn một mẫu và đặt lên desktop.",
                               L"Chọn widget để chỉnh sửa. Mọi thay đổi lưu ngay trên máy.",
                               L"Pomodoro, đếm ngược và bấm giờ — gọn trong một nơi.",
                               L"Báo thức theo giờ của Windows. Tiko cần đang chạy để báo.",
                               L"Tinh chỉnh trải nghiệm. Không tài khoản, không telemetry."};
    const wchar_t *enSubs[] = {L"24 native faces. Find your favorite and make it yours.",
                               L"Select a widget to customize. Everything stays on your PC.",
                               L"Pomodoro, countdowns and a stopwatch, in one quiet place.",
                               L"Alarms follow Windows local time. Keep Tiko running to ring.",
                               L"Small preferences, a better everyday. No account. No telemetry."};
    if (!layout.shortWindow)
        c.text(tr(L"KHÔNG GIAN CỦA BẠN", L"YOUR DESKTOP, REIMAGINED"), {left, 25, content, 22}, 9, muted,
               true);
    c.text(tr(viTitles[page], enTitles[page]),
           {left, layout.titleTop, content, layout.shortWindow ? 38.f : 52.f}, layout.titleSize, fg, true);
    if (!layout.shortWindow)
        c.text(tr(viSubs[page], enSubs[page]), {left, 108, content, 26}, 12, muted);
    float bottom = layout.viewportBottom(page), total = height;
    if (page == 0) {
        float available = layout.galleryWidth;
        bool inspector = layout.inspector;
        const wchar_t *catsVI[] = {L"Tất cả", L"Digital", L"Analog", L"Cá tính"};
        const wchar_t *catsEN[] = {L"All faces", L"Digital", L"Analog", L"Expressive"};
        float cx = left;
        for (int i = 0; i < 4; ++i) {
            Rect r{cx, layout.filtersTop, 91, 32};
            button(c, r, tr(catsVI[i], catsEN[i]), 2, i, category_ == i);
            cx += 99;
        }
        std::vector<int> visible;
        auto lower = [](std::wstring str) {
            for (auto &ch : str)
                ch = static_cast<wchar_t>(std::towlower(ch));
            return str;
        };
        auto query = lower(query_);
        for (size_t i = 0; i < themes().size(); ++i) {
            auto face = themes()[i].face;
            bool match = category_ == 0 ||
                         (category_ == 1 && (face == Face::Digital || face == Face::Flip ||
                                             face == Face::Stack || face == Face::Progress)) ||
                         (category_ == 2 && (face == Face::Analog || face == Face::Orbit)) ||
                         (category_ == 3 && (face == Face::Word || face == Face::Nixie ||
                                             face == Face::Cyber || face == Face::Terminal));
            if (match &&
                (query.empty() ||
                 lower(std::wstring(themes()[i].name) + L" " + themes()[i].description).find(query) !=
                     std::wstring::npos))
                visible.push_back(static_cast<int>(i));
        }
        const float gap = 16;
        int cols = layout.columns;
        float cw = layout.cardWidth, ch = layout.cardHeight;
        total = layout.gridTop + std::ceil(static_cast<float>(visible.size()) / cols) * (ch + gap) + height -
                bottom;
        c.text(std::to_wstring(visible.size()) +
                   tr(L" mẫu · chọn để xem trước", L" faces · select to preview"),
               {left, layout.countTop, available, 26}, 10, muted);
        target_->PushAxisAlignedClip(
            D2D1::RectF(left - 3, layout.viewportTop(page), left + available + 3, bottom),
            D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
        SYSTEMTIME sample{};
        sample.wYear = 2026;
        sample.wMonth = 12;
        sample.wDay = 13;
        sample.wDayOfWeek = 0;
        sample.wHour = 10;
        sample.wMinute = 39;
        sample.wSecond = 28;
        for (size_t index = 0; index < visible.size(); ++index) {
            int i = visible[index];
            float x = left + (index % cols) * (cw + gap),
                  y = layout.gridTop + (index / cols) * (ch + gap) - scroll_;
            if (y + ch < layout.viewportTop(page) || y > bottom)
                continue;
            c.fill({x, y, cw, ch}, panel, 12);
            Widget preview;
            preview.theme = themes()[i].id;
            preview.seconds = (themes()[i].face == Face::Nixie);
            c.face({x + 5, y + 5, cw - 10, layout.thumbnailHeight - 7}, themes()[i], preview, sample,
                   app_.settings.vietnamese, true);
            c.text(themes()[i].name, {x + 15, y + ch - 46, cw - 64, 27}, 13, fg, true);
            c.text(themes()[i].light ? tr(L"Sáng", L"Light") : tr(L"Tối", L"Dark"),
                   {x + 15, y + ch - 23, cw - 40, 16}, 9, muted);
            c.circle(x + cw - 23, y + ch - 28, 10, i == selectedTheme ? 0xB6F36A : line);
            c.text(i == selectedTheme ? L"✓" : L"+", {x + cw - 34, y + ch - 41, 23, 26}, 13,
                   i == selectedTheme ? 0x213218 : muted, true, DWRITE_TEXT_ALIGNMENT_CENTER);
            if (i == selectedTheme)
                c.stroke({x, y, cw, ch}, dark ? 0xB6F36A : 0x809C61, 12, 1.5f);
            Rect hit{x, std::max(layout.viewportTop(page), y), cw,
                     std::max(0.f, std::min(y + ch, bottom) - std::max(layout.viewportTop(page), y))};
            if (keyboard_ == static_cast<int>(hits_.size()) && GetFocus() == hwnd)
                c.stroke({x - 2, y - 2, cw + 4, ch + 4}, 0xB6F36A, 13, 2);
            hits_.push_back({hit, 3, i, themes()[i].name});
        }
        target_->PopAxisAlignedClip();
        if (visible.empty())
            c.text(tr(L"Không tìm thấy mẫu. Thử từ khóa khác nhé.", L"No faces found. Try another search."),
                   {left, layout.gridTop + 40, available, 60}, 15, muted);
        if (inspector) {
            float x = left + available + 24, iw = 260;
            c.fill({x, 155, iw, 478}, panel, 14);
            c.text(tr(L"ĐANG XEM TRƯỚC", L"A CLOSER LOOK"), {x + 20, 172, iw - 40, 24}, 9, muted, true);
            Widget preview;
            preview.seconds = themes()[selectedTheme].face == Face::Nixie;
            c.face({x + 12, 213, iw - 24, 145}, themes()[selectedTheme], preview, sample,
                   app_.settings.vietnamese, true);
            c.text(themes()[selectedTheme].name, {x + 20, 376, iw - 40, 39}, 24, fg, true);
            c.text(tr(L"Render native · sắc nét ở mọi DPI", L"Native rendering · crisp at every DPI"),
                   {x + 20, 424, iw - 40, 22}, 10, muted);
            c.text(tr(L"Tùy chỉnh màu, font, kích thước", L"Your colors, fonts and sizing"),
                   {x + 20, 453, iw - 40, 22}, 10, muted);
            c.text(tr(L"Mọi thứ đều hoạt động offline", L"Everything works offline"),
                   {x + 20, 482, iw - 40, 22}, 10, muted);
            button(c, {x + 18, 540, iw - 36, 43}, tr(L"+  Đặt lên desktop", L"+  Add to desktop"), 4, 0,
                   true);
            button(c, {x + 18, 592, iw - 36, 30}, tr(L"Xem trên desktop", L"View desktop"), 25);
        }
    } else {
        target_->PushAxisAlignedClip(D2D1::RectF(left - 3, layout.viewportTop(page), width - 15, bottom),
                                     D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
        float y = layout.pageTop - scroll_;
        if (page == 1 || page == 2) {
            auto *w = selected();
            if (!w) {
                c.fill({left, y, content, 260}, panel, 14);
                c.text(tr(L"Chưa có widget nào", L"A fresh start"), {left + 24, y + 42, content - 48, 60}, 26,
                       fg, true);
                button(c, {left + 24, y + 133, 235, 44}, tr(L"Khám phá mẫu đồng hồ", L"Find your first face"),
                       1, 0, true);
            } else {
                const auto editor = layout.editor(page, static_cast<float>(scroll_));
                float previewWidth = editor.previewWidth, right = editor.formX, rw = editor.formWidth;
                c.fill({left, editor.previewY, previewWidth, editor.previewHeight}, panel, 14);
                c.face({left + 12, editor.previewY + 16, previewWidth - 24, editor.faceHeight},
                       themeById(w->theme), *w, widgetTime(*w), app_.settings.vietnamese, true);
                c.text(w->label.empty() ? themeById(w->theme).name : w->label,
                       {left + 20, editor.previewY + editor.faceHeight + 21, previewWidth - 40, 35}, 20, fg,
                       true);
                c.text(w->zone.empty() ? tr(L"Giờ hệ thống Windows", L"Windows local time") : w->zone,
                       {left + 20, editor.previewY + editor.faceHeight + 64, previewWidth - 40, 24}, 10,
                       muted);
                if (page == 1) {
                    button(c, {left, editor.duplicateY, previewWidth, 37},
                           tr(L"Nhân bản widget", L"Duplicate widget"), 8, w->id);
                    button(c, {left, editor.recoverY, previewWidth, 37},
                           tr(L"Khôi phục / Mở khóa tất cả", L"Recover / Unlock all widgets"), 9);
                    button(c, {left, editor.removeY, previewWidth, 37},
                           tr(L"Xóa widget này", L"Remove this widget"), 10, w->id);
                    total = editor.extent + height - bottom;
                } else {
                    button(c, {left, editor.startY, previewWidth * .59f, 43},
                           w->timer.running ? tr(L"Tạm dừng", L"Pause") : tr(L"Bắt đầu", L"Start"), 11, w->id,
                           true);
                    button(c, {left + previewWidth * .62f, editor.startY, previewWidth * .38f, 43},
                           tr(L"Đặt lại", L"Reset"), 12, w->id);
                    if (w->mode == Mode::Stopwatch)
                        button(c, {left, editor.skipY, previewWidth, 36}, tr(L"Ghi vòng", L"Record lap"), 13,
                               w->id);
                    if (w->mode == Mode::Pomodoro)
                        button(c, {left, editor.skipY, previewWidth, 36}, tr(L"Chuyển phiên", L"Skip phase"),
                               14, w->id);
                    c.text(tr(L"Lịch sử vòng bấm giờ", L"Stopwatch laps"),
                           {right, editor.formBase + 449, rw, 30}, 13, fg, true);
                    float ly = editor.formBase + 491;
                    for (int i = static_cast<int>(w->timer.laps.size()) - 1;
                         i >= 0 && i >= static_cast<int>(w->timer.laps.size()) - 8; --i) {
                        c.text(L"#" + std::to_wstring(i + 1) + L"    " + formatDuration(w->timer.laps[i]),
                               {right, ly, rw, 25}, 12, muted, false, DWRITE_TEXT_ALIGNMENT_LEADING,
                               L"Consolas");
                        ly += 27;
                    }
                    if (w->timer.laps.empty())
                        c.text(tr(L"Chưa có vòng nào.", L"No laps yet."), {right, ly, rw, 26}, 11, muted);
                    total = editor.extent + height - bottom;
                }
            }
        } else if (page == 3) {
            c.fill({left, y, content, 159}, panel, 12);
            c.text(editingAlarm_ ? tr(L"Chỉnh sửa báo thức", L"Edit reminder")
                                 : tr(L"Báo thức mới", L"A new reminder"),
                   {left + 20, y + 10, content - 40, 32}, 17, fg, true);
            button(c, {left + content - 155, y + 94, 135, 38},
                   editingAlarm_ ? tr(L"Lưu", L"Save alarm") : tr(L"+ Thêm", L"+ Add alarm"), 15, 0, true);
            float ay = y + 181;
            for (const auto &a : app_.settings.alarms) {
                c.fill({left, ay, content, 100}, panel, 12);
                wchar_t clock[16];
                swprintf(clock, 16, L"%02d:%02d", a.hour, a.minute);
                c.text(clock, {left + 20, ay + 8, 120, 52}, 34, a.enabled ? fg : muted, true);
                c.text(a.label, {left + 151, ay + 9, std::max(80.f, content - 330), 33}, 15, fg, true);
                c.text(a.daily ? tr(L"Hằng ngày", L"Every day") : tr(L"Một lần", L"Once"),
                       {left + 151, ay + 44, content - 250, 24}, 11, muted);
                hits_.push_back({{left + 12, ay + 7, 133, 78}, 24, a.id, tr(L"Sửa báo thức", L"Edit alarm")});
                button(c, {left + content - 148, ay + 14, 75, 30},
                       a.enabled ? tr(L"Bật", L"On") : tr(L"Tắt", L"Off"), 17, a.id, a.enabled);
                button(c, {left + content - 64, ay + 14, 45, 30}, L"×", 18, a.id);
                if (a.lastDay != -1)
                    button(c, {left + content - 148, ay + 56, 129, 29},
                           tr(L"Nhắc lại 5 phút", L"Snooze 5 min"), 19, a.id);
                ay += 114;
            }
            if (app_.settings.alarms.empty())
                c.text(tr(L"Chưa có báo thức. Thêm một lời nhắc nhẹ nhàng nhé.",
                          L"Nothing scheduled. Add a little reminder above."),
                       {left + 20, ay + 20, content - 40, 70}, 15, muted);
            total = ay + scroll_ + 60;
        } else if (page == 4) {
            c.fill({left, y, content, 251}, panel, 14);
            c.text(tr(L"Theo sở thích của bạn", L"The way you like it"),
                   {left + 22, y + 12, content - 44, 35}, 19, fg, true);
            c.fill({left, y + 271, content, 164}, panel, 14);
            c.text(tr(L"Cấu hình luôn ở bên bạn", L"Your setup, wherever you go"),
                   {left + 22, y + 285, content - 44, 35}, 18, fg, true);
            button(c, {left + 22, y + 342, 181, 39}, tr(L"Xuất cấu hình…", L"Export settings…"), 20);
            button(c, {left + 218, y + 342, 181, 39}, tr(L"Nhập cấu hình…", L"Import settings…"), 21);
            c.text(tr(L"Lưu cục bộ, ghi file nguyên tử, hỗ trợ Unicode.",
                      L"Local storage. Atomic writes. Unicode support."),
                   {left + 22, y + 393, content - 44, 25}, 11, muted);
            c.fill({left, y + 457, content, 153}, panel, 14);
            c.text(L"Built for your desktop.", {left + 22, y + 475, content - 44, 37}, 21, fg, true);
            c.text(tr(L"C++ / Win32 / Direct2D · MIT · không telemetry",
                      L"C++ / Win32 / Direct2D · MIT · no telemetry"),
                   {left + 22, y + 518, content - 44, 27}, 12, muted);
            button(c, {left + 22, y + 562, 181, 32}, tr(L"Mở thư mục cấu hình", L"Open settings folder"), 22);
            button(c, {left + 218, y + 562, 181, 32}, tr(L"Giấy phép & tác giả", L"Licenses & credits"), 23);
            total = layout.pageTop + 660;
        }
        target_->PopAxisAlignedClip();
        for (auto &hit : hits_)
            if (hit.action != 1 && hit.action != 16) {
                float top = std::max(layout.viewportTop(page), hit.rect.y),
                      end = std::min(bottom, hit.rect.y + hit.rect.h);
                hit.rect.y = top;
                hit.rect.h = std::max(0.f, end - top);
            }
    }
    if (layout.footerAction(page)) {
        c.fill({left, height - 86, content, 60}, bg);
        c.line(left, height - 86, left + content, height - 86, line);
        if (page == 0) {
            button(c, {left, height - 70, content - 162, 38},
                   L"+  " + std::wstring(themes()[selectedTheme].name) +
                       tr(L" — Thêm vào desktop", L" — Add to desktop"),
                   4, 0, true);
            button(c, {left + content - 150, height - 70, 150, 38}, tr(L"Xem desktop", L"View desktop"), 25);
        } else if (auto *w = selected()) {
            button(c, {left, height - 70, content, 40},
                   page == 1 ? tr(L"Lưu thay đổi", L"Save changes")
                             : tr(L"Áp dụng thời lượng", L"Apply durations"),
                   5, w->id, true);
        }
    }
    c.fill({sidebar + 1, height - 26, width - sidebar - 1, 26}, bg);
    c.line(sidebar, height - 26, width, height - 26, line);
    c.text(status_.empty() ? tr(L"Ctrl+Alt+T: Mở Tiko     ·     Ctrl+Alt+L: Mở khóa widget",
                                L"Ctrl+Alt+T: Open Tiko     ·     Ctrl+Alt+L: Recover widgets")
                           : status_,
           {left, height - 25, content, 25}, 9, muted);
    SCROLLINFO info{sizeof(info), SIF_RANGE | SIF_PAGE | SIF_POS};
    info.nMin = 0;
    info.nMax = static_cast<int>(std::max(height, total)) - 1;
    info.nPage = static_cast<UINT>(height);
    info.nPos = scroll_;
    SetScrollInfo(hwnd, SB_VERT, &info, TRUE);
    const int clamped = GetScrollPos(hwnd, SB_VERT);
    if (clamped != scroll_) {
        scroll_ = clamped;
        PostMessageW(hwnd, WM_APP + 8, 0, 0);
    }
    HRESULT result = target_->EndDraw();
    if (result == D2DERR_RECREATE_TARGET) {
        target_->Release();
        target_ = nullptr;
    }
}
} // namespace tiko
