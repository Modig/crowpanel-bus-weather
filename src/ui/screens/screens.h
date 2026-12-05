// screens — draw a complete screen (792 × 272) from a view.
#pragma once

#include <cstddef>

#include "ui/canvas/canvas.h"
#include "ui/views.h"

namespace ui {

// Geometry of the departure table, derived from the fonts and the space the
// header and footer need, so the row count is computed rather than guessed.
struct BusLayout {
    int bodyTop;     // first pixel row below the header
    int bodyBottom;  // first pixel row of the footer
    int rowPitch;    // vertical distance between row baselines
    int rows;        // how many rows fit (clamped to kMinRows..kMaxRows)
    int lineX;       // left edge of the line-number column
    int destinationX;
    int destinationWidth;
    int minutesRight;  // minutes are right-aligned to this x
};

constexpr int kMinRows = 4;
constexpr int kMaxRows = 6;

BusLayout busLayout(int canvasWidth, int canvasHeight);
std::size_t busRowCapacity();  // rows for the real 792 × 272 panel

void drawBusScreen(Canvas& canvas, const BusView& view);
void drawWeatherScreen(Canvas& canvas, const WeatherView& view);
void drawMessageScreen(Canvas& canvas, const MessageView& view);
void drawScreen(Canvas& canvas, const ScreenView& view);

}  // namespace ui
