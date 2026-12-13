#pragma once
#include "../domain/model.h"
#include <windows.h>

namespace tiko {
HWND desktopHost();
RECT visibleWidgetRect(const Widget &widget);
} // namespace tiko
