#pragma once
#include "../domain/model.h"
#include <d2d1.h>
#include <dwrite.h>
#include <map>
#include <windows.h>

namespace tiko {
struct FlipFrame;
class FlipRenderer;
struct Rect {
    float x, y, w, h;
    D2D1_RECT_F d2d() const {
        return D2D1::RectF(x, y, x + w, y + h);
    }
    bool contains(float px, float py) const {
        return px >= x && py >= y && px < x + w && py < y + h;
    }
};
class Graphics {
  public:
    ID2D1Factory *factory = nullptr;
    IDWriteFactory *write = nullptr;
    ID2D1StrokeStyle *roundStroke = nullptr;
    bool initialize();
    ~Graphics();
    IDWriteTextFormat *format(const std::wstring &family, float size, bool bold);

  private:
    std::map<std::wstring, IDWriteTextFormat *> formats_;
};
class Canvas {
  public:
    Canvas(Graphics &g, ID2D1RenderTarget *target);
    ~Canvas();
    void fill(Rect r, uint32_t color, float radius = 0, float alpha = 1);
    void stroke(Rect r, uint32_t color, float radius = 0, float width = 1, float alpha = 1);
    void text(const std::wstring &value, Rect r, float size, uint32_t color, bool bold = false,
              DWRITE_TEXT_ALIGNMENT align = DWRITE_TEXT_ALIGNMENT_LEADING,
              const std::wstring &family = L"Segoe UI", float alpha = 1);
    void line(float x1, float y1, float x2, float y2, uint32_t color, float width = 1, float alpha = 1);
    void circle(float x, float y, float radius, uint32_t color, bool fill = true, float width = 1,
                float alpha = 1);
    void arc(float x, float y, float radius, float fraction, uint32_t color, float width);
    void face(Rect r, const Theme &theme, const Widget &widget, const SYSTEMTIME &time, bool vi,
              bool preview = false, const FlipFrame *frame = nullptr, FlipRenderer *flipRenderer = nullptr);
    ID2D1Factory *factory() const {
        return g_.factory;
    }
    ID2D1StrokeStyle *roundStroke() const {
        return g_.roundStroke;
    }
    ID2D1SolidColorBrush *solidBrush(uint32_t color, float alpha = 1) {
        return brush(color, alpha);
    }
    ID2D1RenderTarget *target;

  private:
    Graphics &g_;
    ID2D1SolidColorBrush *brush_ = nullptr;
    ID2D1SolidColorBrush *brush(uint32_t color, float alpha = 1);
};
} // namespace tiko
