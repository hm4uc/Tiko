#pragma once
#include "../domain/flip_clock.h"
#include "drawing.h"
#include <array>

namespace tiko {
struct FlipLayout {
    int count;
    float width, height = 142, top = 32, font;
    std::array<float, 3> x;
    explicit FlipLayout(bool seconds)
        : count(seconds ? 3 : 2), width(seconds ? 96.f : 146.f), font(seconds ? 76.f : 115.f),
          x(seconds ? std::array<float, 3>{18, 132, 246} : std::array<float, 3>{26, 188, 0}) {}
};
void drawStaticFlip(Canvas &canvas, const Theme &theme, const Widget &widget, const SYSTEMTIME &time,
                    bool vietnamese);

// Each window owns at most old/new bitmaps for each of its three cards.
// Compatible targets stay in that window's Direct2D resource domain.
class FlipRenderer {
  public:
    explicit FlipRenderer(Graphics &graphics) : graphics_(graphics) {}
    ~FlipRenderer() {
        clear();
    }
    FlipRenderer(const FlipRenderer &) = delete;
    FlipRenderer &operator=(const FlipRenderer &) = delete;
    void clear();
    void draw(Canvas &canvas, const Theme &theme, const Widget &widget, const SYSTEMTIME &time,
              bool vietnamese, const FlipFrame &frame, float pixelScale);

  private:
    struct Tile {
        int value = -1;
        ID2D1Bitmap *bitmap = nullptr;
    };
    Graphics &graphics_;
    ID2D1RenderTarget *owner_ = nullptr;
    ID2D1SolidColorBrush *shade_ = nullptr;
    ID2D1PathGeometry *mask_ = nullptr;
    std::array<std::array<Tile, 2>, 3> tiles_{};
    std::wstring font_, theme_;
    UINT pixelWidth_ = 0, pixelHeight_ = 0;
    uint32_t foreground_ = 0;
    bool seconds_ = false;
    ID2D1Bitmap *tile(Canvas &, const Theme &, const Widget &, const FlipLayout &, int slot, int value,
                      int preserve);
    void card(Canvas &, const FlipLayout &, int slot, ID2D1Bitmap *oldBitmap, ID2D1Bitmap *newBitmap,
              float progress);
};
} // namespace tiko
