#pragma once
#include "../../resources/resource.h"
#include <map>
#include <windows.h>

namespace tiko {
// Sized handles are owned once per process and reused by the window and tray.
// LR_SHARED cannot distinguish different requested sizes reliably.
class Icons {
  public:
    ~Icons() {
        for (const auto &entry : handles_)
            DestroyIcon(entry.second);
    }
    Icons() = default;
    Icons(const Icons &) = delete;
    Icons &operator=(const Icons &) = delete;
    HICON get(HINSTANCE instance, int pixels) {
        auto found = handles_.find(pixels);
        if (found != handles_.end())
            return found->second;
        auto icon = static_cast<HICON>(
            LoadImageW(instance, MAKEINTRESOURCEW(IDI_TIKO), IMAGE_ICON, pixels, pixels, LR_DEFAULTCOLOR));
        if (icon)
            handles_.emplace(pixels, icon);
        return icon;
    }

  private:
    std::map<int, HICON> handles_;
};
} // namespace tiko
