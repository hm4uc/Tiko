#pragma once
#include "drawing.h"
#include "layout.h"
#include <vector>

namespace tiko {
class Application;
class ManagerWindow {
  public:
    explicit ManagerWindow(Application &app);
    ~ManagerWindow();
    HWND hwnd = nullptr;
    int page = 0, selectedWidget = 0, selectedTheme = 0;
    void create();
    void refresh(bool controls = true);
    void show();

  private:
    struct Hit {
        Rect rect;
        int action;
        int value;
        std::wstring label;
    };
    Application &app_;
    ID2D1HwndRenderTarget *target_ = nullptr;
    HFONT uiFont_ = nullptr;
    HBRUSH editBrush_ = nullptr;
    std::vector<Hit> hits_;
    std::vector<HWND> controls_;
    HWND search_ = nullptr;
    int category_ = 0, scroll_ = 0, hover_ = -1, keyboard_ = -1;
    float dpi_ = 1;
    float fontDpi_ = 0;
    bool rebuilding_ = false;
    std::wstring query_, status_;
    int lastEditorPage_ = -1, lastEditorWidget_ = 0;
    int editingAlarm_ = 0;
    void render();
    void updateIcons(UINT dpi);
    void layoutControls();
    void destroyControls();
    HWND control(const wchar_t *cls, const std::wstring &title, DWORD style, int id, Rect r);
    void label(const std::wstring &title, Rect r);
    void button(Canvas &, Rect, const std::wstring &, int action, int value = 0, bool primary = false);
    void action(int action, int value);
    void onCommand(int id, int code);
    bool applyEditor();
    void selectPage(int next);
    Widget *selected();
    std::wstring textOf(int id);
    void setText(int id, const std::wstring &text);
    void alarmEditor();
    void configFile(bool importing);
    void chooseFont();
    void chooseAccent();
    void help();
    static LRESULT CALLBACK procedure(HWND, UINT, WPARAM, LPARAM);
};
} // namespace tiko
