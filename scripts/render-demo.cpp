// Documentation artwork rendered by the same Canvas and FlipRenderer as Tiko.
// Sample time is injected; no desktop capture, personal wallpaper or settings.
#include "../src/presentation/brand.h"
#include "../src/presentation/flip_renderer.h"
#include <iostream>

using namespace tiko;
class Surface {
  public:
    Surface(Graphics &graphics, int width, int height) : width_(width), height_(height) {
        dc_ = CreateCompatibleDC(nullptr);
        BITMAPINFO info{};
        info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth = width;
        info.bmiHeader.biHeight = -height;
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = 32;
        bitmap_ = CreateDIBSection(dc_, &info, DIB_RGB_COLORS, &pixels_, nullptr, 0);
        previous_ = SelectObject(dc_, bitmap_);
        auto properties = D2D1::RenderTargetProperties(
            D2D1_RENDER_TARGET_TYPE_SOFTWARE,
            D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), 96, 96);
        if (!bitmap_ || FAILED(graphics.factory->CreateDCRenderTarget(&properties, &target)))
            throw "Could not create demo surface";
        RECT bounds{0, 0, width, height};
        if (FAILED(target->BindDC(dc_, &bounds)))
            throw "Could not bind demo surface";
    }
    ~Surface() {
        target->Release();
        SelectObject(dc_, previous_);
        DeleteObject(bitmap_);
        DeleteDC(dc_);
    }
    ID2D1DCRenderTarget *target = nullptr;
    void begin() {
        target->BeginDraw();
        target->Clear(D2D1::ColorF(0x141916));
        target->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
    }
    void save(const wchar_t *path) {
        if (FAILED(target->EndDraw()))
            throw "Demo render failed";
        BITMAPFILEHEADER file{};
        BITMAPINFOHEADER info{};
        info.biSize = sizeof(info);
        info.biWidth = width_;
        info.biHeight = -height_;
        info.biPlanes = 1;
        info.biBitCount = 32;
        info.biSizeImage = width_ * height_ * 4;
        file.bfType = 0x4D42;
        file.bfOffBits = sizeof(file) + sizeof(info);
        file.bfSize = file.bfOffBits + info.biSizeImage;
        HANDLE output = CreateFileW(path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
        if (output == INVALID_HANDLE_VALUE)
            throw "Could not write demo image";
        DWORD written;
        const bool saved = WriteFile(output, &file, sizeof(file), &written, nullptr) &&
                           WriteFile(output, &info, sizeof(info), &written, nullptr) &&
                           WriteFile(output, pixels_, info.biSizeImage, &written, nullptr);
        CloseHandle(output);
        if (!saved)
            throw "Could not finish demo image";
    }
  private:
    HDC dc_ = nullptr;
    HBITMAP bitmap_ = nullptr;
    HGDIOBJ previous_ = nullptr;
    void *pixels_ = nullptr;
    int width_, height_;
};
int wmain() {
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    int result = 0;
    try {
        Graphics graphics;
        if (!graphics.initialize())
            throw "Could not initialize Direct2D";
        SYSTEMTIME time{2026, 12, 0, 13, 10, 39, 28, 0};
        {
            Surface surface(graphics, 1200, 720);
            surface.begin();
            Canvas canvas(graphics, surface.target);
            drawBrand(canvas, {30, 25, 44, 44});
            canvas.text(L"tiko", {86, 20, 200, 54}, 38, 0xEEF1E9, true);
            canvas.text(L"A little time. A lot of you.", {600, 30, 564, 40}, 20, 0xB6F36A, false,
                        DWRITE_TEXT_ALIGNMENT_TRAILING);
            const wchar_t *ids[] = {L"flip-noir", L"alpine", L"minimal", L"word", L"nixie", L"cyber"};
            for (int i = 0; i < 6; ++i) {
                const float x = 36.f + (i % 3) * 384.f, y = 108.f + (i / 3) * 280.f;
                const auto &theme = themeById(ids[i]);
                Widget widget;
                widget.seconds = true;
                canvas.face({x, y, 360, 220}, theme, widget, time, false, true);
                canvas.text(theme.name, {x + 2, y + 229, 356, 26}, 15, 0xEEF1E9, true);
            }
            canvas.text(L"24 faces   /   Windows native   /   Always offline", {36, 675, 1128, 24}, 12,
                        0x8E9C8E);
            surface.save(L"build/demo-gallery.bmp");
        }
        {
            Surface surface(graphics, 600, 450);
            FlipRenderer renderer(graphics);
            FlipClock clock;
            Widget widget;
            widget.seconds = true;
            for (int index = 0; index < 100; ++index) {
                const int elapsed = index * 40, second = 58 + elapsed / 1000;
                time.wHour = second < 60 ? 12 : 13;
                time.wMinute = second < 60 ? 59 : 0;
                time.wSecond = second % 60;
                time.wMilliseconds = elapsed % 1000;
                clock.observe({time.wHour, time.wMinute, time.wSecond, time.wMilliseconds,
                               1000 + elapsed / 1000, true, false}, 10000 + elapsed);
                const auto frame = clock.frame(10000 + elapsed);
                surface.begin();
                Canvas canvas(graphics, surface.target);
                drawBrand(canvas, {26, 20, 38, 38});
                canvas.text(L"tiko", {74, 18, 180, 43}, 30, 0xEEF1E9, true);
                canvas.text(L"FLIP CLOCK", {360, 27, 210, 28}, 12, 0xB6F36A, true,
                            DWRITE_TEXT_ALIGNMENT_TRAILING);
                canvas.face({30, 78, 540, 330}, themeById(L"flip-noir"), widget, time, false, false,
                            &frame, &renderer);
                canvas.text(L"One timeline. Three cards.", {30, 417, 540, 23}, 12, 0x8E9C8E, false,
                            DWRITE_TEXT_ALIGNMENT_CENTER);
                wchar_t path[MAX_PATH];
                swprintf(path, MAX_PATH, L"build/demo-frames/frame-%03d.bmp", index);
                surface.save(path);
            }
        }
    } catch (const char *error) {
        std::cerr << error << '\n';
        result = 1;
    }
    CoUninitialize();
    return result;
}
