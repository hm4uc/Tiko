#include "../src/presentation/drawing.h"
#include "../src/presentation/flip_renderer.h"
#include <iostream>
#include <vector>

using namespace tiko;
namespace {
bool validPixels(const uint32_t *image, int count) {
    for (int i = 0; i < count; ++i) {
        const auto pixel = image[i], alpha = pixel >> 24;
        if (((pixel >> 16) & 255) > alpha || ((pixel >> 8) & 255) > alpha || (pixel & 255) > alpha)
            return false;
    }
    return true;
}
void writeSheet(const std::vector<uint32_t> &pixels) {
    BITMAPFILEHEADER file{};
    BITMAPINFOHEADER info{};
    info.biSize = sizeof(info);
    info.biWidth = 1440;
    info.biHeight = -440;
    info.biPlanes = 1;
    info.biBitCount = 32;
    info.biSizeImage = static_cast<DWORD>(pixels.size() * sizeof(uint32_t));
    file.bfType = 0x4D42;
    file.bfOffBits = sizeof(file) + sizeof(info);
    file.bfSize = file.bfOffBits + info.biSizeImage;
    HANDLE output =
        CreateFileW(L"build/flip-frames.bmp", GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    if (output != INVALID_HANDLE_VALUE) {
        DWORD written;
        WriteFile(output, &file, sizeof(file), &written, nullptr);
        WriteFile(output, &info, sizeof(info), &written, nullptr);
        WriteFile(output, pixels.data(), info.biSizeImage, &written, nullptr);
        CloseHandle(output);
    }
}
bool flipScenarios(Graphics &graphics, ID2D1DCRenderTarget *target, HDC dc, SIZE size, uint32_t *pixels,
                   int &passed) {
    FlipRenderer renderer(graphics);
    const int count = size.cx * size.cy;
    const float progress[] = {0, .12f, .28f, .49f, .51f, .72f, .88f, 1};
    std::vector<uint32_t> sheet(1440 * 440);
    SYSTEMTIME time{};
    time.wYear = 2026;
    time.wMonth = 12;
    time.wDay = 13;
    for (const auto &theme : themes()) {
        if (theme.face != Face::Flip)
            continue;
        for (bool seconds : {false, true})
            for (bool transparent : {false, true})
                for (unsigned mask : {1u, 2u, 4u, 7u}) {
                    if (!seconds && mask == 4)
                        continue;
                    Widget widget;
                    widget.seconds = seconds;
                    widget.transparent = transparent;
                    FlipFrame frame{{23, 59, 59}, {0, 0, 0}, mask, 0, true};
                    for (int i = 0; i < 3; ++i)
                        if (!(mask & (1u << i)))
                            frame.previous[i] = frame.current[i];
                    std::vector<uint32_t> initial;
                    int frameIndex = 0;
                    for (float p : progress) {
                        frame.progress = p;
                        RECT bounds{0, 0, size.cx, size.cy};
                        if (FAILED(target->BindDC(dc, &bounds)))
                            return false;
                        target->BeginDraw();
                        target->Clear(D2D1::ColorF(0, 0.f));
                        target->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
                        {
                            Canvas canvas(graphics, target);
                            canvas.face({0, 0, static_cast<float>(size.cx), static_cast<float>(size.cy)},
                                        theme, widget, time, true, false, &frame, &renderer);
                        }
                        if (FAILED(target->EndDraw()) || !validPixels(pixels, count)) {
                            std::cerr << "Flip rendering/resource-domain/alpha failure\n";
                            return false;
                        }
                        if (p == 0)
                            initial.assign(pixels, pixels + count);
                        else {
                            int changed = 0;
                            for (int i = 0; i < count; ++i)
                                changed += initial[i] != pixels[i];
                            if (changed < 15) {
                                std::cerr << "Flip is static instead of rendering the moving leaf\n";
                                return false;
                            }
                            const FlipLayout layout(seconds);
                            const float scale = std::min(size.cx / 360.f, size.cy / 220.f);
                            const float originX = (size.cx - 360 * scale) / 2,
                                        originY = (size.cy - 220 * scale) / 2;
                            for (int slot = 0; slot < layout.count; ++slot) {
                                if (mask & (1u << slot))
                                    continue;
                                for (int y = static_cast<int>(originY + (layout.top + 8) * scale);
                                     y < originY + (layout.top + layout.height - 8) * scale; ++y)
                                    for (int x = static_cast<int>(originX + (layout.x[slot] + 8) * scale);
                                         x < originX + (layout.x[slot] + layout.width - 8) * scale; ++x)
                                        if (pixels[y * size.cx + x] != initial[y * size.cx + x]) {
                                            std::cerr << "Unchanged flip field moved\n";
                                            return false;
                                        }
                            }
                        }
                        if (size.cx == 360 && size.cy == 220 && seconds && !transparent && mask == 7 &&
                            std::wstring(theme.id) == L"flip-noir") {
                            for (int y = 0; y < 220; ++y)
                                std::copy(pixels + y * 360, pixels + (y + 1) * 360,
                                          sheet.begin() + (frameIndex / 4 * 220 + y) * 1440 +
                                              frameIndex % 4 * 360);
                        }
                        ++frameIndex;
                        ++passed;
                    }
                }
    }
    if (size.cx == 360 && size.cy == 220)
        writeSheet(sheet);
    return true;
}
} // namespace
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
            if (!flipScenarios(graphics, target, dc, size, static_cast<uint32_t *>(pixels), passed))
                return 7;
            target->Release();
            SelectObject(dc, previous);
            DeleteObject(bitmap);
            DeleteDC(dc);
        }
    }
    CoUninitialize();
    std::cout << "PASS: " << passed
              << " render scenarios (768 static + flip motion/alpha/unchanged fields)\n";
    return 0;
}
