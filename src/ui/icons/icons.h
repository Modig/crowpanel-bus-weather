// icons — the friendly weather illustrations and the warning triangle,
// drawn with canvas primitives so they scale cleanly to any size in pure
// black and white.
#pragma once

#include "ui/canvas/canvas.h"
#include "weather/weather_icon.h"

namespace ui {

// Draws the icon inside the square (x, y, size × size).
void drawWeatherIcon(Canvas& canvas, weather::WeatherIcon icon, int x, int y, int size);

// Outlined triangle with an exclamation mark, inside (x, y, size × size).
void drawWarningIcon(Canvas& canvas, int x, int y, int size);

}  // namespace ui
