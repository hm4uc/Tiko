#include "application.h"
#include "presentation/manager_window.h"
#include <commctrl.h>
#include <shellapi.h>

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, LPWSTR, int) {
    HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    INITCOMMONCONTROLSEX controls{sizeof(controls), ICC_STANDARD_CLASSES | ICC_WIN95_CLASSES};
    InitCommonControlsEx(&controls);
    int argc = 0;
    auto argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    bool background = false, portable = false, smoke = false, renderTest = false;
    std::wstring config;
    for (int i = 1; i < argc; ++i) {
        if (wcscmp(argv[i], L"--background") == 0)
            background = true;
        if (wcscmp(argv[i], L"--portable") == 0)
            portable = true;
        if (wcscmp(argv[i], L"--smoke-test") == 0)
            smoke = true;
        if (wcscmp(argv[i], L"--render-test") == 0) {
            smoke = true;
            renderTest = true;
        }
        if (wcscmp(argv[i], L"--config") == 0 && i + 1 < argc)
            config = argv[++i];
        if (wcscmp(argv[i], L"--quit") == 0) {
            auto hwnd = FindWindowW(L"Tiko.Controller", nullptr);
            if (hwnd)
                PostMessageW(hwnd, WM_CLOSE, 0, 0);
            LocalFree(argv);
            if (SUCCEEDED(com))
                CoUninitialize();
            return 0;
        }
    }
    LocalFree(argv);
    if (smoke && config.empty()) {
        wchar_t temp[MAX_PATH];
        GetTempPathW(MAX_PATH, temp);
        config = std::wstring(temp) + L"tiko-smoke-" + std::to_wstring(GetCurrentProcessId()) + L".ini";
    }
    int result = 0;
    {
        tiko::Application application;
        if (application.initialize(instance, background, portable, config)) {
            if (renderTest) {
                for (const auto &theme : tiko::themes())
                    application.addWidget(theme.id);
                application.addWidget(L"progress", tiko::Mode::Countdown);
                application.addWidget(L"minimal", tiko::Mode::Stopwatch);
                application.addWidget(L"orbit", tiko::Mode::Pomodoro);
            }
            if (smoke)
                SetTimer(application.controller, 99, 12000, nullptr);
            result = application.run();
        }
    }
    if (SUCCEEDED(com))
        CoUninitialize();
    return result;
}
