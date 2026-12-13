#include "../src/presentation/drawing.h"
#include <iostream>

using namespace tiko;
int wmain() {
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    int passed = 0;
    {
        Graphics graphics;
        if (!graphics.initialize())
            return 1;
        const SIZE sizes[] = {{160, 100}, {360, 220}, {960, 220}, {220, 960}};
        for (auto size : sizes) {
            HDC dc = CreateCompatibleDC(nullptr);
            BITMAPINFO info{};
            info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
            info.bmiHeader.biWidth = size.cx;
            info.bmiHeader.biHeight = -size.cy;
            info.bmiHeader.biPlanes = 1;
            info.bmiHeader.biBitCount = 32;
            info.bmiHeader.biCompression = BI_RGB;
            void *pixels = nullptr;
            HBITMAP bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &pixels, nullptr, 0);
            auto previous = SelectObject(dc, bitmap);
            ID2D1DCRenderTarget *target = nullptr;
            auto properties = D2D1::RenderTargetProperties(
                D2D1_RENDER_TARGET_TYPE_SOFTWARE,
                D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), 96, 96);
            if (!bitmap || FAILED(graphics.factory->CreateDCRenderTarget(&properties, &target)))
                return 2;
            RECT bounds{0, 0, size.cx, size.cy};
            if (FAILED(target->BindDC(dc, &bounds)))
                return 3;
            for (const auto &theme : themes())
                for (int mode = 0; mode < 4; ++mode)
                    for (int transparent = 0; transparent < 2; ++transparent) {
                        Widget widget;
                        widget.seconds = true;
                        widget.transparent = transparent != 0;
                        widget.mode = static_cast<Mode>(mode);
                        widget.timer.setMode(widget.mode, 0);
                        widget.label = L"Đồng hồ";
                        target->BeginDraw();
                        target->Clear(D2D1::ColorF(0, 0.f));
                        target->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
                        SYSTEMTIME time{};
                        time.wYear = 2026;
                        time.wMonth = 12;
                        time.wDay = 13;
                        time.wHour = 23;
                        time.wMinute = 58;
                        time.wSecond = 59;
                        {
                            Canvas canvas(graphics, target);
                            canvas.face({0, 0, static_cast<float>(size.cx), static_cast<float>(size.cy)},
                                        theme, widget, time, true);
                        }
                        if (FAILED(target->EndDraw())) {
                            std::cerr << "Direct2D draw failed\n";
                            return 4;
                        }
                        auto *image = static_cast<uint32_t *>(pixels);
                        int visible = 0, clear = 0;
                        for (int i = 0; i < size.cx * size.cy; ++i) {
                            uint32_t pixel = image[i];
                            int alpha = pixel >> 24;
                            if (alpha)
                                ++visible;
                            else
                                ++clear;
                            if (static_cast<int>((pixel >> 16) & 255) > alpha ||
                                static_cast<int>((pixel >> 8) & 255) > alpha ||
                                static_cast<int>(pixel & 255) > alpha) {
                                std::cerr << "Invalid premultiplied alpha\n";
                                return 5;
                            }
                        }
                        if (visible < 100 || clear == 0) {
                            std::cerr << "Empty face or missing transparent corners\n";
                            return 6;
                        }
                        ++passed;
                    }
            target->Release();
            SelectObject(dc, previous);
            DeleteObject(bitmap);
            DeleteDC(dc);
        }
    }
    CoUninitialize();
    std::cout << "PASS: " << passed << " render scenarios (24 themes x 4 modes x 4 sizes x 2 backgrounds)\n";
    return 0;
}
