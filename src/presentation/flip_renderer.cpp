#include "flip_renderer.h"
#include "../platform/settings.h"
#include <cmath>
#include <cwchar>

namespace tiko {
namespace {
constexpr float pi = 3.14159265358979323846f;
std::wstring digits(int value) {
    wchar_t text[8];
    swprintf(text, 8, L"%02d", value);
    return text;
}
void tileArtwork(Canvas &canvas, const Theme &theme, const Widget &widget, const FlipLayout &layout,
                 int value) {
    canvas.fill({0, 0, layout.width, layout.height}, theme.light ? 0xFAF8F2 : 0x222527, 10);
    canvas.text(digits(value), {0, -6, layout.width, layout.height}, layout.font, theme.foreground, true,
                DWRITE_TEXT_ALIGNMENT_CENTER, widget.font);
}
void details(Canvas &canvas, const Theme &theme, const Widget &widget, const SYSTEMTIME &time, bool vi,
             const FlipLayout &layout) {
    const wchar_t *labelsVI[] = {L"GIỜ", L"PHÚT", L"GIÂY"};
    const wchar_t *labelsEN[] = {L"HOURS", L"MINUTES", L"SECONDS"};
    for (int i = 0; i < layout.count; ++i) {
        const float x = layout.x[i], hinge = layout.top + layout.height / 2;
        canvas.line(x, hinge, x + layout.width, hinge, theme.background, 2);
        canvas.line(x + 3, hinge + 1.5f, x + layout.width - 3, hinge + 1.5f, theme.foreground, .5f, .08f);
        canvas.circle(x + 1, hinge, 2.5f, theme.background);
        canvas.circle(x + layout.width - 1, hinge, 2.5f, theme.background);
        canvas.text(vi ? labelsVI[i] : labelsEN[i], {x, 178, layout.width, 17}, 9, theme.foreground, false,
                    DWRITE_TEXT_ALIGNMENT_CENTER, L"Segoe UI", .52f);
    }
    if (widget.hour12)
        canvas.text(time.wHour >= 12 ? L"PM" : L"AM", {layout.x[0] + 5, 36, 29, 18}, 9, theme.foreground,
                    true, DWRITE_TEXT_ALIGNMENT_CENTER);
    if (widget.date)
        canvas.text(dateText(time, vi), {16, 197, 328, 17}, 10, theme.foreground, false,
                    DWRITE_TEXT_ALIGNMENT_CENTER, widget.font, .62f);
}
} // namespace
void drawStaticFlip(Canvas &canvas, const Theme &theme, const Widget &widget, const SYSTEMTIME &time,
                    bool vi) {
    FlipLayout layout(widget.seconds);
    const int hour = widget.hour12 ? (time.wHour % 12 == 0 ? 12 : time.wHour % 12) : time.wHour;
    const int values[] = {hour, time.wMinute, time.wSecond};
    D2D1_MATRIX_3X2_F original;
    canvas.target->GetTransform(&original);
    for (int i = 0; i < layout.count; ++i) {
        canvas.target->SetTransform(D2D1::Matrix3x2F::Translation(layout.x[i], layout.top) * original);
        tileArtwork(canvas, theme, widget, layout, values[i]);
    }
    canvas.target->SetTransform(original);
    details(canvas, theme, widget, time, vi, layout);
}
void FlipRenderer::clear() {
    for (auto &slot : tiles_)
        for (auto &entry : slot) {
            if (entry.bitmap)
                entry.bitmap->Release();
            entry = {};
        }
    if (shade_)
        shade_->Release();
    shade_ = nullptr;
    owner_ = nullptr;
    pixelWidth_ = pixelHeight_ = 0;
    theme_.clear();
    font_.clear();
}
ID2D1Bitmap *FlipRenderer::tile(Canvas &canvas, const Theme &theme, const Widget &widget,
                                const FlipLayout &layout, int slot, int value, int preserve) {
    auto &entries = tiles_[slot];
    for (auto &entry : entries)
        if (entry.bitmap && entry.value == value)
            return entry.bitmap;
    Tile *entry = &entries[0];
    if (entry->bitmap && entry->value == preserve)
        entry = &entries[1];
    if (entry->bitmap)
        entry->bitmap->Release();
    *entry = {};
    ID2D1BitmapRenderTarget *target = nullptr;
    const auto size = D2D1::SizeF(layout.width, layout.height);
    const auto pixels = D2D1::SizeU(pixelWidth_, pixelHeight_);
    if (FAILED(canvas.target->CreateCompatibleRenderTarget(
            &size, &pixels, nullptr, D2D1_COMPATIBLE_RENDER_TARGET_OPTIONS_NONE, &target)))
        return nullptr;
    target->BeginDraw();
    target->Clear(D2D1::ColorF(0, 0.f));
    target->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
    {
        Canvas tileCanvas(graphics_, target);
        tileArtwork(tileCanvas, theme, widget, layout, value);
    }
    const HRESULT result = target->EndDraw();
    if (SUCCEEDED(result) && SUCCEEDED(target->GetBitmap(&entry->bitmap)))
        entry->value = value;
    target->Release();
    return entry->bitmap;
}
void FlipRenderer::card(Canvas &canvas, const FlipLayout &layout, int slot, ID2D1Bitmap *oldBitmap,
                        ID2D1Bitmap *newBitmap, float progress) {
    auto *target = canvas.target;
    const float x = layout.x[slot], y = layout.top, w = layout.width, h = layout.height, half = h / 2,
                hinge = y + half;
    auto bitmap = [&](ID2D1Bitmap *source, Rect dest, Rect rect) {
        const auto destination = dest.d2d(), sourceRect = rect.d2d();
        target->DrawBitmap(source, &destination, 1, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR, &sourceRect);
    };
    if (progress >= 1 || oldBitmap == newBitmap) {
        bitmap(newBitmap, {x, y, w, h}, {0, 0, w, h});
        return;
    }
    if (progress <= 0) {
        bitmap(oldBitmap, {x, y, w, h}, {0, 0, w, h});
        return;
    }
    bitmap(newBitmap, {x, y, w, half}, {0, 0, w, half});
    bitmap(oldBitmap, {x, hinge, w, half}, {0, half, w, half});
    const float eased = progress * progress * (3 - 2 * progress), angle = eased * pi;
    const float sine = std::sin(angle), cosine = std::cos(angle);
    // A small, soft shadow lies on the stationary page below the hinge.
    for (int band = 0; band < 6; ++band)
        canvas.fill({x, hinge + band * 2.f, w, 2}, 0, 0, sine * .14f * (1 - band / 6.f));
    const bool front = progress < .5f;
    if (std::abs(cosine) > .003f) {
        const auto previousMode = target->GetAntialiasMode();
        target->SetAntialiasMode(D2D1_ANTIALIAS_MODE_ALIASED);
        // Horizontal strips project the card onto a perspective trapezoid.
        // The source is cached, so glyphs are not rasterized on each frame.
        const int strips = 24;
        for (int strip = 0; strip < strips; ++strip) {
            const float nearDistance = half * strip / strips, farDistance = half * (strip + 1) / strips,
                        middle = (nearDistance + farDistance) / 2;
            auto scale = [&](float distance) { return 800.f / (800.f - distance * sine); };
            auto project = [&](float distance) { return hinge - distance * cosine * scale(distance); };
            const float top = front ? project(farDistance) : project(nearDistance),
                        bottom = front ? project(nearDistance) : project(farDistance);
            const float width = w * scale(middle);
            Rect destination{x + (w - width) / 2, top, width, std::max(.05f, bottom - top) + .22f};
            Rect source{0, front ? half - farDistance : half + nearDistance, w, farDistance - nearDistance};
            ID2D1Bitmap *page = front ? oldBitmap : newBitmap;
            bitmap(page, destination, source);
            if (shade_) {
                shade_->SetOpacity(sine * (front ? .34f : .24f));
                const auto d = destination.d2d(), s = source.d2d();
                target->FillOpacityMask(page, shade_, D2D1_OPACITY_MASK_CONTENT_GRAPHICS, &d, &s);
            }
        }
        target->SetAntialiasMode(previousMode);
    }
}
void FlipRenderer::draw(Canvas &canvas, const Theme &theme, const Widget &widget, const SYSTEMTIME &time,
                        bool vi, const FlipFrame &frame, float pixelScale) {
    const FlipLayout layout(widget.seconds);
    const UINT width = std::max(1u, static_cast<UINT>(std::ceil(layout.width * pixelScale)));
    const UINT height = std::max(1u, static_cast<UINT>(std::ceil(layout.height * pixelScale)));
    if (owner_ != canvas.target || pixelWidth_ != width || pixelHeight_ != height || theme_ != theme.id ||
        font_ != widget.font || foreground_ != theme.foreground || seconds_ != widget.seconds) {
        clear();
        owner_ = canvas.target;
        pixelWidth_ = width;
        pixelHeight_ = height;
        theme_ = theme.id;
        font_ = widget.font;
        foreground_ = theme.foreground;
        seconds_ = widget.seconds;
        owner_->CreateSolidColorBrush(D2D1::ColorF(0), &shade_);
    }
    for (int i = 0; i < layout.count; ++i) {
        const bool moving = frame.active && (frame.changed & (1u << i));
        auto *current =
            tile(canvas, theme, widget, layout, i, frame.current[i], moving ? frame.previous[i] : -1);
        auto *previous =
            moving ? tile(canvas, theme, widget, layout, i, frame.previous[i], frame.current[i]) : current;
        if (!current || !previous) {
            drawStaticFlip(canvas, theme, widget, time, vi);
            return;
        }
        card(canvas, layout, i, previous, current, moving ? frame.progress : 1.f);
    }
    details(canvas, theme, widget, time, vi, layout);
}
} // namespace tiko
