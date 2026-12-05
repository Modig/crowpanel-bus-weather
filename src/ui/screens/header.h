// header — the title bar shared by all screens: title on the left, status
// ("Uppdaterad 13:24" / offline marker) on the right, rule underneath.
#pragma once

#include <string>

#include "ui/canvas/canvas.h"

namespace ui {

constexpr int kMarginX = 16;       // left/right page margin
constexpr int kHeaderHeight = 40;  // including the rule
constexpr int kRuleThickness = 2;

// Draws the header; the offline status is drawn inverted (white on black) so
// it stands out. Returns the first free pixel row below the header.
int drawHeader(Canvas& canvas, const std::string& title, const std::string& status, bool offline);

}  // namespace ui
