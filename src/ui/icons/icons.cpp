// icons — see header.
//
// Every illustration is designed on a 100 × 100 grid. Pen converts grid units
// to pixels for the requested size, so the large icon and the small strip
// icons come from the same code. Outlined shapes are drawn as "black shape,
// then a slightly smaller white shape on top", which also erases whatever
// was behind them (e.g. a cloud in front of the sun).
#include "ui/icons/icons.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace ui {
namespace {

using weather::WeatherIcon;

constexpr int kGrid = 100;
// Stroke width in grid units, and the minimum in pixels so small icons stay
// visible.
constexpr int kStroke = 5;
constexpr int kMinStrokePx = 2;
// cos/sin of 45°, for rays and snowflake arms (keeps drawing free of trig).
constexpr double kDiag = 0.70710678118654752;
constexpr double kDirections[8][2] = {{1, 0},  {kDiag, kDiag},   {0, 1},  {-kDiag, kDiag},
                                      {-1, 0}, {-kDiag, -kDiag}, {0, -1}, {kDiag, -kDiag}};

class Pen {
  public:
    Pen(Canvas& canvas, int x, int y, int size) : c(canvas), x0_(x), y0_(y), size_(size) {}

    int px(double gridX) const { return x0_ + scale(gridX); }
    int py(double gridY) const { return y0_ + scale(gridY); }
    int scale(double grid) const { return static_cast<int>(std::lround(grid * size_ / kGrid)); }
    int stroke() const { return std::max(kMinStrokePx, scale(kStroke)); }
    Point at(double gx, double gy) const { return {px(gx), py(gy)}; }

    void disc(double gx, double gy, double gr, Color color = Color::Black) const {
        c.fillCircle(px(gx), py(gy), scale(gr), color);
    }
    // Outlined, white-filled circle.
    void outlinedCircle(double gx, double gy, double gr) const {
        disc(gx, gy, gr);
        c.fillCircle(px(gx), py(gy), scale(gr) - stroke(), Color::White);
    }
    void line(double ax, double ay, double bx, double by, int thickness) const {
        c.thickLine(at(ax, ay), at(bx, by), thickness, Color::Black);
    }
    void smile(double gx, double gy, double gr) const {
        // Only the part of the ring below the centre: a smile, no angles needed.
        const int r = scale(gr);
        c.lowerArc(px(gx), py(gy), r, std::max(kMinStrokePx, stroke() * 2 / 3), r / 3,
                   Color::Black);
    }
    void eyes(double leftX, double rightX, double gy, double gr) const {
        disc(leftX, gy, gr);
        disc(rightX, gy, gr);
    }

    Canvas& c;

  private:
    int x0_;
    int y0_;
    int size_;
};

// --- building blocks -------------------------------------------------------

void sun(const Pen& p, double cx, double cy, double r, bool face) {
    const double rayStart = r + 7;
    const double rayEnd = r + 15;
    for (const auto& d : kDirections) {
        p.line(cx + d[0] * rayStart, cy + d[1] * rayStart, cx + d[0] * rayEnd, cy + d[1] * rayEnd,
               p.stroke());
    }
    p.outlinedCircle(cx, cy, r);
    if (face) {
        p.eyes(cx - r * 0.35, cx + r * 0.35, cy - r * 0.2, r * 0.12);
        p.smile(cx, cy + r * 0.05, r * 0.5);
    }
}

// Crescent: the part of the big circle not covered by a circle offset to the
// upper right. Outline = crescent minus a crescent shrunk by the stroke.
void moon(const Pen& p, double cx, double cy, double r, bool face) {
    const int bx = p.px(cx);
    const int by = p.py(cy);
    const int br = p.scale(r);
    const int ox = p.px(cx + r * 0.6);
    const int oy = p.py(cy - r * 0.3);
    const int orr = p.scale(r * 0.78);
    const int s = p.stroke();
    auto inside = [](int x, int y, int cx0, int cy0, int rad) {
        const int64_t dx = x - cx0;
        const int64_t dy = y - cy0;
        return 4 * (dx * dx + dy * dy) <= static_cast<int64_t>(2 * rad + 1) * (2 * rad + 1);
    };
    for (int y = by - br; y <= by + br; ++y) {
        for (int x = bx - br; x <= bx + br; ++x) {
            const bool crescent = inside(x, y, bx, by, br) && !inside(x, y, ox, oy, orr);
            if (!crescent) {
                continue;
            }
            const bool innerCrescent =
                inside(x, y, bx, by, br - s) && !inside(x, y, ox, oy, orr + s);
            p.c.setPixel(x, y, innerCrescent ? Color::White : Color::Black);
        }
    }
    if (face) {
        p.disc(cx - r * 0.5, cy + r * 0.05, r * 0.09);
        p.smile(cx - r * 0.42, cy + r * 0.22, r * 0.24);
    }
}

void star(const Pen& p, double cx, double cy, double r) {
    const int t = std::max(1, p.stroke() / 2);
    p.line(cx - r, cy, cx + r, cy, t);
    p.line(cx, cy - r, cx, cy + r, t);
}

void snowflake(const Pen& p, double cx, double cy, double r) {
    const int t = std::max(1, p.stroke() / 2);
    for (int i = 0; i < 4; ++i) {
        const auto& d = kDirections[i];
        p.line(cx - d[0] * r, cy - d[1] * r, cx + d[0] * r, cy + d[1] * r, t);
    }
}

// Cloud on a 100 × 60 local grid at (ox, oy), scaled by k: three puffs on a
// flat base.
struct CloudShape {
    double ox, oy, k;
};
constexpr double kPuffs[3][3] = {{25, 38, 17}, {48, 26, 24}, {74, 36, 19}};
constexpr double kBaseLeft = 8, kBaseRight = 93, kBaseTop = 36, kBaseBottom = 56;

void cloudFill(const Pen& p, const CloudShape& s, double grow, Color color) {
    for (const auto& puff : kPuffs) {
        p.disc(s.ox + puff[0] * s.k, s.oy + puff[1] * s.k, puff[2] * s.k + grow, color);
    }
    const int left = p.px(s.ox + kBaseLeft * s.k - grow);
    const int top = p.py(s.oy + kBaseTop * s.k);
    const int right = p.px(s.ox + kBaseRight * s.k + grow);
    const int bottom = p.py(s.oy + kBaseBottom * s.k + grow);
    p.c.fillRect(left, top, right - left, bottom - top, color);
}

void cloud(const Pen& p, const CloudShape& s, bool face) {
    cloudFill(p, s, kStroke, Color::Black);
    cloudFill(p, s, 0, Color::White);
    if (face) {
        const double cx = s.ox + 49 * s.k;
        const double cy = s.oy + 36 * s.k;
        p.eyes(cx - 9 * s.k, cx + 9 * s.k, cy, 3 * s.k);
        p.smile(cx, cy + 3 * s.k, 9 * s.k);
    }
}

void raindrop(const Pen& p, double cx, double cy, double r) {
    p.disc(cx, cy, r);
    p.c.fillPolygon({p.at(cx - r, cy), p.at(cx, cy - r * 2.4), p.at(cx + r, cy)}, Color::Black);
}

// Umbrella with a scalloped canopy and a J-shaped handle, spanning x 14–86.
void umbrella(const Pen& p) {
    const double cx = 50, cy = 46, r = 36;
    p.c.upperArc(p.px(cx), p.py(cy), p.scale(r), p.scale(r) + 1, 0, Color::Black);
    for (double scallopX : {cx - r * 2 / 3, cx, cx + r * 2 / 3}) {
        p.disc(scallopX, cy + 1, r / 3 - 1, Color::White);
    }
    p.line(cx, cy - 4, cx, 82, p.stroke());
    p.c.lowerArc(p.px(cx - 7), p.py(82), p.scale(7) + p.stroke() / 2, p.stroke(), 0, Color::Black);
}

// --- icons -----------------------------------------------------------------

void drawSun(const Pen& p) {
    sun(p, 50, 50, 26, true);
}

void drawMoon(const Pen& p) {
    moon(p, 46, 52, 36, true);
    star(p, 80, 22, 6);
    star(p, 88, 50, 4);
    star(p, 62, 12, 4);
}

void drawSunBehindCloud(const Pen& p) {
    sun(p, 36, 34, 18, false);
    cloud(p, {18, 40, 0.8}, true);
}

void drawMoonBehindCloud(const Pen& p) {
    moon(p, 36, 34, 26, false);
    star(p, 80, 16, 5);
    cloud(p, {18, 40, 0.8}, true);
}

void drawCloud(const Pen& p) {
    cloud(p, {2, 18, 0.96}, true);
}

void drawRain(const Pen& p) {
    umbrella(p);
    raindrop(p, 14, 70, 4);
    raindrop(p, 86, 66, 4);
    raindrop(p, 24, 92, 4);
    raindrop(p, 78, 92, 4);
}

void drawSleet(const Pen& p) {
    umbrella(p);
    raindrop(p, 14, 70, 4);
    snowflake(p, 86, 66, 6);
    snowflake(p, 22, 90, 6);
    raindrop(p, 78, 92, 4);
}

void drawSnow(const Pen& p) {
    p.outlinedCircle(50, 77, 21);
    p.outlinedCircle(50, 36, 18);
    p.eyes(43, 57, 29, 2.4);
    p.c.fillPolygon({p.at(50, 33), p.at(64, 36), p.at(50, 39)}, Color::Black);  // carrot
    p.smile(50, 37, 9);
    p.disc(50, 70, 2.6);
    p.disc(50, 82, 2.6);
    for (const auto& flake : {std::array<double, 2>{14, 18}, {86, 16}, {12, 58}, {88, 54}}) {
        snowflake(p, flake[0], flake[1], 6);
    }
}

void drawThunder(const Pen& p) {
    cloud(p, {2, 2, 0.96}, true);
    p.c.fillPolygon({p.at(54, 56), p.at(38, 80), p.at(50, 80), p.at(42, 99), p.at(66, 72),
                     p.at(54, 72), p.at(62, 56)},
                    Color::Black);
}

void drawFog(const Pen& p) {
    cloud(p, {6, 0, 0.88}, true);
    // Waves: alternating upper and lower half-rings.
    const double r = 7;
    const int t = std::max(kMinStrokePx, p.stroke() * 2 / 3);
    for (double y : {70.0, 84.0, 98.0}) {
        for (int k = 0; k < 5; ++k) {
            const int cx = p.px(15 + 2 * r * k);
            const int cy = p.py(y - 4);
            if (k % 2 == 0) {
                p.c.upperArc(cx, cy, p.scale(r), t, 0, Color::Black);
            } else {
                p.c.lowerArc(cx, cy, p.scale(r), t, 0, Color::Black);
            }
        }
    }
}

}  // namespace

void drawWeatherIcon(Canvas& canvas, WeatherIcon icon, int x, int y, int size) {
    const Pen p(canvas, x, y, size);
    switch (icon) {
        case WeatherIcon::Sun:
            return drawSun(p);
        case WeatherIcon::SunBehindCloud:
            return drawSunBehindCloud(p);
        case WeatherIcon::Cloud:
            return drawCloud(p);
        case WeatherIcon::Rain:
            return drawRain(p);
        case WeatherIcon::Snow:
            return drawSnow(p);
        case WeatherIcon::Sleet:
            return drawSleet(p);
        case WeatherIcon::Thunder:
            return drawThunder(p);
        case WeatherIcon::Fog:
            return drawFog(p);
        case WeatherIcon::Moon:
            return drawMoon(p);
        case WeatherIcon::MoonBehindCloud:
            return drawMoonBehindCloud(p);
    }
}

void drawWarningIcon(Canvas& canvas, int x, int y, int size) {
    const Pen p(canvas, x, y, size);
    p.c.fillPolygon({p.at(50, 2), p.at(98, 94), p.at(2, 94)}, Color::Black);
    const double inset = kStroke * 2.2;
    p.c.fillPolygon({p.at(50, 2 + inset * 1.8), p.at(98 - inset * 1.7, 94 - inset * 0.9),
                     p.at(2 + inset * 1.7, 94 - inset * 0.9)},
                    Color::White);
    p.line(50, 34, 50, 64, std::max(kMinStrokePx, p.scale(10)));
    p.disc(50, 78, 6);
}

}  // namespace ui
