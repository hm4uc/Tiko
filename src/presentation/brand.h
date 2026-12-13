// Generated from resources/brand/tiko.svg by scripts/generate-brand.ps1. Do not edit.
#pragma once
#include "drawing.h"
namespace tiko {
inline void drawBrand(Canvas &canvas, Rect rect) {
    D2D1_MATRIX_3X2_F original; canvas.target->GetTransform(&original);
    canvas.target->SetTransform(D2D1::Matrix3x2F::Scale(rect.w / 64, rect.h / 64) * D2D1::Matrix3x2F::Translation(rect.x, rect.y) * original);
    canvas.fill({4, 4, 56, 56}, 0xB6F36A, 15);
    canvas.circle(32, 32, 17, 0x20311D, false, 4.5f);
    canvas.line(32, 21, 32, 32, 0x20311D, 4.5f);
    canvas.line(32, 32, 43, 32, 0x20311D, 4.5f);
    canvas.circle(32, 21, 2.25f, 0x20311D);
    canvas.circle(32, 32, 2.25f, 0x20311D);
    canvas.circle(43, 32, 2.25f, 0x20311D);
    canvas.target->SetTransform(original);
}
} // namespace tiko
