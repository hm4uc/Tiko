#pragma once
#include "drawing.h"
#include "flip_renderer.h"

namespace tiko {
class Application;
class WidgetWindow {
  public:
    WidgetWindow(Application &app, int id);
    ~WidgetWindow();
    HWND hwnd = nullptr;
    int id;
    void create();
    void apply();
    void render();
    void schedule();
    void menu();
    bool attachedToDesktop() const;

  private:
    Application &app_;
    FlipClock flipClock_;
    FlipRenderer flipRenderer_;
    bool motion_ = true;
    UINT frameInterval_ = 16;
    ID2D1DCRenderTarget *target_ = nullptr;
    HDC dc_ = nullptr;
    HBITMAP bitmap_ = nullptr;
    HGDIOBJ previous_ = nullptr;
    int bitmapWidth_ = 0, bitmapHeight_ = 0;
    bool applying_ = false;
    void disposeSurface();
    void persistBounds();
    void toggleTimer();
    void motionPreference();
    static LRESULT CALLBACK procedure(HWND, UINT, WPARAM, LPARAM);
};
} // namespace tiko
