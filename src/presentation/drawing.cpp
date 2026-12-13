#include "drawing.h"
#include "../platform/settings.h"
#include "flip_renderer.h"
#include <cmath>
#include <cwchar>

namespace tiko {
constexpr float pi = 3.14159265358979323846f;
bool Graphics::initialize() {
    if (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &factory)) ||
        FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
                                     reinterpret_cast<IUnknown **>(&write))))
        return false;
    factory->CreateStrokeStyle(D2D1::StrokeStyleProperties(D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND,
                                                           D2D1_CAP_STYLE_ROUND, D2D1_LINE_JOIN_ROUND),
                               nullptr, 0, &roundStroke);
    return true;
}
Graphics::~Graphics() {
    for (auto &pair : formats_)
        pair.second->Release();
    if (roundStroke)
        roundStroke->Release();
    if (write)
        write->Release();
    if (factory)
        factory->Release();
}
IDWriteTextFormat *Graphics::format(const std::wstring &family, float size, bool bold) {
    // Fixed design coordinates keep the cache small across all widget sizes/DPI.
    auto key = family + L"|" + std::to_wstring(static_cast<int>(size * 10)) + (bold ? L"b" : L"r");
    auto found = formats_.find(key);
    if (found != formats_.end())
        return found->second;
    IDWriteTextFormat *f = nullptr;
    if (FAILED(write->CreateTextFormat(
            family.c_str(), nullptr, bold ? DWRITE_FONT_WEIGHT_SEMI_BOLD : DWRITE_FONT_WEIGHT_NORMAL,
            DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, size, L"en-US", &f)))
        return nullptr;
    f->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    f->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
    formats_.emplace(key, f);
    return f;
}
Canvas::Canvas(Graphics &g, ID2D1RenderTarget *t) : target(t), g_(g) {
    t->CreateSolidColorBrush(D2D1::ColorF(0), &brush_);
}
Canvas::~Canvas() {
    if (brush_)
        brush_->Release();
}
ID2D1SolidColorBrush *Canvas::brush(uint32_t c, float a) {
    if (brush_)
        brush_->SetColor(D2D1::ColorF(c, a));
    return brush_;
}
void Canvas::fill(Rect r, uint32_t c, float radius, float a) {
    if (radius > 0)
        target->FillRoundedRectangle(D2D1::RoundedRect(r.d2d(), radius, radius), brush(c, a));
    else
        target->FillRectangle(r.d2d(), brush(c, a));
}
void Canvas::stroke(Rect r, uint32_t c, float radius, float width, float a) {
    target->DrawRoundedRectangle(D2D1::RoundedRect(r.d2d(), radius, radius), brush(c, a), width);
}
void Canvas::text(const std::wstring &s, Rect r, float size, uint32_t c, bool bold,
                  DWRITE_TEXT_ALIGNMENT align, const std::wstring &family, float a) {
    auto f = g_.format(family, size, bold);
    if (!f)
        return;
    f->SetTextAlignment(align);
    target->DrawText(s.c_str(), static_cast<UINT32>(s.size()), f, r.d2d(), brush(c, a),
                     D2D1_DRAW_TEXT_OPTIONS_CLIP);
}
void Canvas::line(float x, float y, float x2, float y2, uint32_t c, float width, float a) {
    target->DrawLine(D2D1::Point2F(x, y), D2D1::Point2F(x2, y2), brush(c, a), width);
}
void Canvas::circle(float x, float y, float r, uint32_t c, bool filled, float width, float a) {
    auto e = D2D1::Ellipse(D2D1::Point2F(x, y), r, r);
    if (filled)
        target->FillEllipse(e, brush(c, a));
    else
        target->DrawEllipse(e, brush(c, a), width);
}
void Canvas::arc(float x, float y, float radius, float fraction, uint32_t c, float width) {
    fraction = std::clamp(fraction, 0.f, 1.f);
    if (fraction <= 0)
        return;
    if (fraction >= .999f) {
        circle(x, y, radius, c, false, width);
        return;
    }
    ID2D1PathGeometry *path = nullptr;
    ID2D1GeometrySink *sink = nullptr;
    if (FAILED(g_.factory->CreatePathGeometry(&path)))
        return;
    if (SUCCEEDED(path->Open(&sink))) {
        float a = fraction * 2 * pi - pi / 2;
        sink->BeginFigure(D2D1::Point2F(x, y - radius), D2D1_FIGURE_BEGIN_HOLLOW);
        sink->AddArc(D2D1::ArcSegment(D2D1::Point2F(x + std::cos(a) * radius, y + std::sin(a) * radius),
                                      D2D1::SizeF(radius, radius), 0, D2D1_SWEEP_DIRECTION_CLOCKWISE,
                                      fraction > .5f ? D2D1_ARC_SIZE_LARGE : D2D1_ARC_SIZE_SMALL));
        sink->EndFigure(D2D1_FIGURE_END_OPEN);
        sink->Close();
        sink->Release();
        target->DrawGeometry(path, brush(c), width);
    }
    path->Release();
}
void Canvas::face(Rect r, const Theme &source, const Widget &w, const SYSTEMTIME &time, bool vi, bool preview,
                  const FlipFrame *frame, FlipRenderer *flipRenderer) {
    Theme t = source;
    if (w.customAccent)
        t.accent = w.accent;
    D2D1_MATRIX_3X2_F old;
    target->GetTransform(&old);
    target->PushAxisAlignedClip(r.d2d(), D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
    // Preserve proportions and center inside both wide and tall windows.
    float scale = std::min(r.w / 360.f, r.h / 220.f);
    target->SetTransform(
        D2D1::Matrix3x2F::Scale(scale, scale) *
        D2D1::Matrix3x2F::Translation(r.x + (r.w - 360 * scale) / 2, r.y + (r.h - 220 * scale) / 2) * old);
    if (!w.transparent || preview)
        fill({0, 0, 360, 220}, t.background, 18);
    uint32_t fg = t.foreground, ac = t.accent;
    auto center = DWRITE_TEXT_ALIGNMENT_CENTER;
    auto timeString = clockText(time, w.seconds, w.hour12);
    auto date = dateText(time, vi, w.dateFormat);
    wchar_t h[16], m[16], s[16];
    int hour = w.hour12 ? (time.wHour % 12 == 0 ? 12 : time.wHour % 12) : time.wHour;
    swprintf(h, 16, L"%02d", hour);
    swprintf(m, 16, L"%02d", time.wMinute);
    swprintf(s, 16, L"%02d", time.wSecond);
    if (w.mode != Mode::Clock) {
        auto remaining = w.timer.read(GetTickCount64());
        std::wstring label = w.mode == Mode::Stopwatch   ? (vi ? L"BẤM GIỜ" : L"STOPWATCH")
                             : w.mode == Mode::Countdown ? (vi ? L"ĐẾM NGƯỢC" : L"COUNTDOWN")
                             : w.timer.phase == 0        ? (vi ? L"TẬP TRUNG" : L"FOCUS")
                             : w.timer.phase == 1        ? (vi ? L"NGHỈ NGẮN" : L"SHORT BREAK")
                                                         : (vi ? L"NGHỈ DÀI" : L"LONG BREAK");
        text(label, {24, 24, 312, 28}, 13, ac, true, center);
        text(formatDuration(remaining, w.mode != Mode::Stopwatch), {12, 62, 336, 87}, 62, fg, true, center,
             w.font);
        if (w.mode != Mode::Stopwatch) {
            fill({34, 163, 292, 4}, fg, 2, .12f);
            fill({34, 163,
                  292 * static_cast<float>(
                            std::clamp<double>(1. - static_cast<double>(remaining) / w.timer.duration, 0, 1)),
                  4},
                 ac, 2);
        }
        text(w.timer.running ? (vi ? L"Đang chạy · nhấp đúp để tạm dừng" : L"Running · double-click to pause")
                             : (vi ? L"Nhấp đúp để bắt đầu" : L"Double-click to start"),
             {16, 178, 328, 25}, 12, fg, false, center, w.font, .6f);
        target->SetTransform(old);
        target->PopAxisAlignedClip();
        return;
    }
    switch (t.face) {
    case Face::Flip: {
        if (frame && flipRenderer) {
            float dpiX = 96, dpiY = 96;
            target->GetDpi(&dpiX, &dpiY);
            flipRenderer->draw(*this, t, w, time, vi, *frame, scale * dpiX / 96);
        } else
            drawStaticFlip(*this, t, w, time, vi);
        break;
    }
    case Face::Analog: {
        if ((!w.transparent || preview) && std::wstring(t.id) == L"alpine") {
            // Vector landscape, cached by normal window invalidation; no assets/downloads.
            ID2D1RoundedRectangleGeometry *clip = nullptr;
            ID2D1Layer *layer = nullptr;
            bool layered = false;
            if (g_.factory &&
                SUCCEEDED(g_.factory->CreateRoundedRectangleGeometry(
                    D2D1::RoundedRect(D2D1::RectF(0, 0, 360, 220), 18.f, 18.f), &clip)) &&
                SUCCEEDED(target->CreateLayer(nullptr, &layer))) {
                target->PushLayer(D2D1::LayerParameters(D2D1::RectF(0, 0, 360, 220), clip), layer);
                layered = true;
            }
            for (int i = 0; i < 16; ++i)
                line(0, 180.f + i * 3, 360, 180.f + i * 3, 0x6D8079, 3, .2f);
            line(0, 201, 83, 137, 0x788B82, 28, .6f);
            line(77, 149, 173, 210, 0x788B82, 28, .6f);
            line(200, 205, 285, 148, 0x6C7F77, 32, .6f);
            line(286, 148, 360, 192, 0x6C7F77, 32, .6f);
            if (layered)
                target->PopLayer();
            if (layer)
                layer->Release();
            if (clip)
                clip->Release();
        }
        circle(180, 108, 89, t.light ? 0xFCFBF7 : 0x222F40, true, 1, .97f);
        for (int i = 0; i < 60; ++i) {
            float a = i * pi / 30 - pi / 2;
            float inner = i % 5 == 0 ? 72.f : 79.f;
            line(180 + std::cos(a) * inner, 108 + std::sin(a) * inner, 180 + std::cos(a) * 84,
                 108 + std::sin(a) * 84, fg, i % 5 == 0 ? 2 : 1, i % 5 == 0 ? .7f : .25f);
        }
        auto hand = [&](float f, float len, float width, uint32_t color) {
            float a = f * 2 * pi - pi / 2;
            line(180 - std::cos(a) * 7, 108 - std::sin(a) * 7, 180 + std::cos(a) * len,
                 108 + std::sin(a) * len, color, width);
        };
        hand((time.wHour % 12 + time.wMinute / 60.f) / 12, 45, 4, fg);
        hand((time.wMinute + time.wSecond / 60.f) / 60, 65, 2.5f, fg);
        if (w.seconds)
            hand(time.wSecond / 60.f, 72, 1, ac);
        circle(180, 108, 4, ac);
        if (w.date)
            text(date, {16, 198, 328, 18}, 9, fg, false, center, w.font, .7f);
        break;
    }
    case Face::Digital:
        line(31, 48, 65, 48, ac, 3);
        text(timeString, {24, 60, 312, 94}, w.seconds ? 61.f : 85.f, fg, false, center, w.font);
        if (w.date)
            text(date, {32, 159, 296, 28}, 15, ac, false, center, w.font);
        if (w.hour12)
            text(time.wHour >= 12 ? L"PM" : L"AM", {286, 43, 44, 28}, 12, ac, true, center);
        break;
    case Face::Word: {
        static const std::wstring letters = L"ITLISASAMPMACQUARTERDCTWENTYFIVEXHALFBTENFTOPASTERUNINEONESIXTH"
                                            L"REEFOURFIVETWOEIGHTELEVENSEVENTWELVETENSEOCLOCK";
        auto lit = wordCells(time.wHour, time.wMinute);
        for (int i = 0; i < 110; ++i) {
            bool on = std::find(lit.begin(), lit.end(), i) != lit.end();
            text(std::wstring(1, letters[static_cast<size_t>(i)]),
                 {72.f + (i % 11) * 20, 12.f + (i / 11) * 19, 19, 20}, 12, on ? fg : fg, on, center,
                 L"Consolas", on ? 1.f : .16f);
        }
        for (int i = 0; i < 4; ++i)
            circle(151.f + i * 19, 209, 1.8f, ac, true, 1, time.wMinute % 5 > i ? 1.f : .2f);
        break;
    }
    case Face::Nixie: {
        std::wstring digits = std::wstring(h) + m + (w.seconds ? s : L"");
        int n = static_cast<int>(digits.size());
        float cell = n == 6 ? 43.f : 60.f, total = n * cell + (n - 1) * 5, start = (360 - total) / 2;
        for (int i = 0; i < n; ++i) {
            float x = start + i * (cell + 5);
            fill({x, 43, cell, 123}, 0x242628, cell / 2, .72f);
            stroke({x + 3, 45, cell - 6, 114}, fg, cell / 2, 1, .22f);
            for (int j = 0; j < 4; ++j)
                line(x + 9 + j * (cell - 18) / 3, 55, x + 9 + j * (cell - 18) / 3, 151, fg, .5f, .1f);
            text(std::wstring(1, digits[i]), {x - 2, 55, cell + 4, 99}, n == 6 ? 63.f : 85.f, ac, false,
                 center, L"Bahnschrift", .18f);
            text(std::wstring(1, digits[i]), {x + 2, 55, cell - 4, 99}, n == 6 ? 59.f : 81.f, fg, false,
                 center, L"Bahnschrift");
            fill({x - 1, 158, cell + 2, 10}, 0x777B7D, 2);
            fill({x + 2, 169, cell - 4, 4}, 0x45494C, 1);
        }
        line(23, 177, 337, 177, 0x63666A, 3);
        if (w.date)
            text(date, {24, 184, 312, 23}, 10, fg, false, center, w.font, .55f);
        break;
    }
    case Face::Cyber: {
        circle(180, 110, 90, ac, false, 1, .16f);
        circle(180, 110, 82, ac, false, 8, .07f);
        arc(180, 110, 82, .77f, ac, 3);
        for (int i = 0; i < 60; ++i) {
            float a = i * pi / 30;
            line(180 + std::cos(a) * 73, 110 + std::sin(a) * 73, 180 + std::cos(a) * 76,
                 110 + std::sin(a) * 76, ac, 1, .55f);
        }
        text(timeString, {50, 74, 260, 71}, w.seconds ? 41.f : 62.f, fg, true, center, L"Bahnschrift");
        text(w.date ? date : L"SYSTEM ONLINE", {53, 139, 254, 25}, 10, ac, false, center, L"Consolas");
        text(L"LOCAL TIME  /  SYNCED", {62, 44, 236, 20}, 8, ac, false, center, L"Consolas", .55f);
        break;
    }
    case Face::Orbit:
        circle(180, 110, 83, fg, false, 5, .08f);
        circle(180, 110, 73, fg, false, 3, .06f);
        arc(180, 110, 83, (time.wMinute + time.wSecond / 60.f) / 60, ac, 5);
        arc(180, 110, 73, (time.wHour % 12 + time.wMinute / 60.f) / 12, fg, 3);
        text(timeString, {54, 77, 252, 64}, w.seconds ? 39.f : 58.f, fg, true, center, w.font);
        if (w.date)
            text(date, {74, 135, 212, 23}, 9, ac, false, center, w.font);
        break;
    case Face::Terminal:
        text(L"tiko@desktop:~", {26, 27, 308, 27}, 13, fg, false, DWRITE_TEXT_ALIGNMENT_LEADING, L"Consolas",
             .45f);
        text(L"> date +%T", {26, 58, 308, 26}, 14, ac, false, DWRITE_TEXT_ALIGNMENT_LEADING, L"Consolas");
        text(timeString, {26, 91, 308, 63}, w.seconds ? 49.f : 66.f, fg, false, DWRITE_TEXT_ALIGNMENT_LEADING,
             L"Consolas");
        if (w.date)
            text(date, {26, 163, 308, 27}, 12, fg, false, DWRITE_TEXT_ALIGNMENT_LEADING, L"Consolas", .65f);
        break;
    case Face::Stack:
        text(h, {36, 7, 158, 108}, 98, fg, true, center, w.font);
        text(m, {163, 95, 158, 108}, 98, fg, true, center, w.font);
        line(67, 174, 290, 43, ac, 1, .45f);
        if (w.seconds)
            text(s, {45, 166, 50, 34}, 22, fg, true, center, w.font);
        if (w.date)
            text(date, {196, 20, 143, 30}, 10, fg, false, center, w.font, .65f);
        break;
    case Face::Progress: {
        text(vi ? L"MỘT NGÀY CỦA BẠN" : L"MAKE TODAY COUNT", {30, 25, 300, 27}, 11, ac, true, center);
        text(timeString, {24, 65, 312, 85}, w.seconds ? 59.f : 83.f, fg, false, center, w.font);
        fill({32, 163, 296, 4}, fg, 2, .12f);
        fill({32, 163, 296 * (time.wHour * 60 + time.wMinute) / 1440.f, 4}, ac, 2);
        if (w.date)
            text(date, {30, 177, 300, 22}, 11, fg, false, center, w.font, .6f);
        break;
    }
    }
    if (!w.label.empty())
        text(w.label, {20, 0, 320, 21}, 10, ac, true, center, w.font);
    target->SetTransform(old);
    target->PopAxisAlignedClip();
}
} // namespace tiko
