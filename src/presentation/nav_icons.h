#pragma once
#include "drawing.h"
#include <cmath>

namespace tiko {
inline void drawNavIcon(Canvas &canvas, Rect rect, int page, uint32_t color) {
    D2D1_MATRIX_3X2_F original;
    canvas.target->GetTransform(&original);
    canvas.target->SetTransform(D2D1::Matrix3x2F::Scale(rect.w / 24.f, rect.h / 24.f) *
                                D2D1::Matrix3x2F::Translation(rect.x, rect.y) * original);
    auto *brush = canvas.solidBrush(color);
    auto *style = canvas.roundStroke();
    auto roundLine = [&](float x1, float y1, float x2, float y2, float width = 1.8f) {
        canvas.target->DrawLine(D2D1::Point2F(x1, y1), D2D1::Point2F(x2, y2), brush, width, style);
    };
    switch (page) {
    case 0: // Discover: 2x2 grid
        canvas.stroke({3.5f, 3.5f, 7.f, 7.f}, color, 1.6f, 1.8f);
        canvas.stroke({13.5f, 3.5f, 7.f, 7.f}, color, 1.6f, 1.8f);
        canvas.stroke({3.5f, 13.5f, 7.f, 7.f}, color, 1.6f, 1.8f);
        canvas.stroke({13.5f, 13.5f, 7.f, 7.f}, color, 1.6f, 1.8f);
        break;
    case 1: // My widgets: desktop display with widget card
        canvas.stroke({3.5f, 4.5f, 17.f, 12.5f}, color, 2.2f, 1.8f);
        roundLine(12.f, 17.f, 12.f, 20.5f);
        roundLine(8.5f, 20.5f, 15.5f, 20.5f);
        canvas.stroke({11.5f, 7.8f, 5.5f, 4.6f}, color, 1.1f, 1.5f);
        break;
    case 2: // Focus & timers: stopwatch
        canvas.circle(12.f, 13.5f, 7.f, color, false, 1.8f);
        roundLine(9.5f, 3.3f, 14.5f, 3.3f);
        roundLine(12.f, 3.3f, 12.f, 6.5f);
        roundLine(12.f, 9.5f, 12.f, 13.5f);
        roundLine(12.f, 13.5f, 15.2f, 13.5f);
        break;
    case 3: // Alarms: bell
        if (auto *factory = canvas.factory()) {
            ID2D1PathGeometry *bell = nullptr;
            ID2D1GeometrySink *sink = nullptr;
            if (SUCCEEDED(factory->CreatePathGeometry(&bell))) {
                if (SUCCEEDED(bell->Open(&sink))) {
                    sink->BeginFigure(D2D1::Point2F(6.2f, 14.5f), D2D1_FIGURE_BEGIN_HOLLOW);
                    sink->AddBezier(D2D1::BezierSegment(D2D1::Point2F(6.2f, 8.8f), D2D1::Point2F(8.4f, 5.2f),
                                                        D2D1::Point2F(12.f, 5.2f)));
                    sink->AddBezier(D2D1::BezierSegment(D2D1::Point2F(15.6f, 5.2f),
                                                        D2D1::Point2F(17.8f, 8.8f),
                                                        D2D1::Point2F(17.8f, 14.5f)));
                    sink->AddLine(D2D1::Point2F(19.5f, 17.4f));
                    sink->AddLine(D2D1::Point2F(4.5f, 17.4f));
                    sink->EndFigure(D2D1_FIGURE_END_CLOSED);
                    sink->BeginFigure(D2D1::Point2F(10.f, 19.6f), D2D1_FIGURE_BEGIN_HOLLOW);
                    sink->AddQuadraticBezier(
                        D2D1::QuadraticBezierSegment(D2D1::Point2F(12.f, 21.4f), D2D1::Point2F(14.f, 19.6f)));
                    sink->EndFigure(D2D1_FIGURE_END_OPEN);
                    if (SUCCEEDED(sink->Close()))
                        canvas.target->DrawGeometry(bell, brush, 1.8f, style);
                    sink->Release();
                }
                bell->Release();
            }
        }
        roundLine(12.f, 3.2f, 12.f, 5.2f);
        break;
    case 4: { // Settings: 6-tooth minimalist gear
        constexpr float tau = 6.28318530718f;
        canvas.circle(12.f, 12.f, 5.4f, color, false, 1.8f);
        canvas.circle(12.f, 12.f, 2.2f, color, false, 1.6f);
        for (int k = 0; k < 6; ++k) {
            const float angle = k * tau / 6.f;
            const float c = std::cos(angle), s = std::sin(angle);
            roundLine(12.f + c * 6.0f, 12.f + s * 6.0f, 12.f + c * 8.4f, 12.f + s * 8.4f, 2.0f);
        }
        break;
    }
    }
    canvas.target->SetTransform(original);
}

inline void drawCheckMark(Canvas &canvas, Rect rect, uint32_t color) {
    D2D1_MATRIX_3X2_F original;
    canvas.target->GetTransform(&original);
    canvas.target->SetTransform(D2D1::Matrix3x2F::Scale(rect.w / 12.f, rect.h / 12.f) *
                                D2D1::Matrix3x2F::Translation(rect.x, rect.y) * original);
    auto *brush = canvas.solidBrush(color);
    auto *style = canvas.roundStroke();
    canvas.target->DrawLine(D2D1::Point2F(2.2f, 6.2f), D2D1::Point2F(4.8f, 8.8f), brush, 1.9f, style);
    canvas.target->DrawLine(D2D1::Point2F(4.8f, 8.8f), D2D1::Point2F(9.8f, 3.3f), brush, 1.9f, style);
    canvas.target->SetTransform(original);
}

inline void drawPlusMark(Canvas &canvas, Rect rect, uint32_t color) {
    D2D1_MATRIX_3X2_F original;
    canvas.target->GetTransform(&original);
    canvas.target->SetTransform(D2D1::Matrix3x2F::Scale(rect.w / 12.f, rect.h / 12.f) *
                                D2D1::Matrix3x2F::Translation(rect.x, rect.y) * original);
    auto *brush = canvas.solidBrush(color);
    auto *style = canvas.roundStroke();
    canvas.target->DrawLine(D2D1::Point2F(6.f, 2.5f), D2D1::Point2F(6.f, 9.5f), brush, 1.8f, style);
    canvas.target->DrawLine(D2D1::Point2F(2.5f, 6.f), D2D1::Point2F(9.5f, 6.f), brush, 1.8f, style);
    canvas.target->SetTransform(original);
}
} // namespace tiko
