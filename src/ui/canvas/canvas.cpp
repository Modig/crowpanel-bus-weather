// canvas — see header.
#include "ui/canvas/canvas.h"

#include <algorithm>
#include <cmath>

namespace ui {
namespace {
constexpr int kBitsPerByte = 8;
constexpr uint8_t kLeftmostBit = 0x80;
}  // namespace

Canvas::Canvas(int width, int height)
    : width_(width),
      height_(height),
      bytesPerRow_((width + kBitsPerByte - 1) / kBitsPerByte),
      buffer_(static_cast<std::size_t>(bytesPerRow_) * height, 0) {}

void Canvas::clear(Color color) {
    std::fill(buffer_.begin(), buffer_.end(), color == Color::Black ? 0xFF : 0x00);
}

void Canvas::setPixel(int x, int y, Color color) {
    if (x < 0 || y < 0 || x >= width_ || y >= height_) {
        return;
    }
    uint8_t& byte = buffer_[static_cast<std::size_t>(y) * bytesPerRow_ + x / kBitsPerByte];
    const uint8_t mask = kLeftmostBit >> (x % kBitsPerByte);
    if (color == Color::Black) {
        byte |= mask;
    } else {
        byte &= static_cast<uint8_t>(~mask);
    }
}

Color Canvas::pixel(int x, int y) const {
    if (x < 0 || y < 0 || x >= width_ || y >= height_) {
        return Color::White;
    }
    const uint8_t byte = buffer_[static_cast<std::size_t>(y) * bytesPerRow_ + x / kBitsPerByte];
    return (byte & (kLeftmostBit >> (x % kBitsPerByte))) ? Color::Black : Color::White;
}

void Canvas::hline(int x, int y, int length, Color color) {
    for (int i = 0; i < length; ++i) {
        setPixel(x + i, y, color);
    }
}

void Canvas::vline(int x, int y, int length, Color color) {
    for (int i = 0; i < length; ++i) {
        setPixel(x, y + i, color);
    }
}

void Canvas::fillRect(int x, int y, int w, int h, Color color) {
    for (int row = 0; row < h; ++row) {
        hline(x, y + row, w, color);
    }
}

void Canvas::rect(int x, int y, int w, int h, int thickness, Color color) {
    fillRect(x, y, w, thickness, color);
    fillRect(x, y + h - thickness, w, thickness, color);
    fillRect(x, y, thickness, h, color);
    fillRect(x + w - thickness, y, thickness, h, color);
}

void Canvas::annulus(int cx, int cy, int rOut, int rIn, int yMin, int yMax, Color color) {
    // Compare squared distances of pixel centres in doubled units, so radius r
    // includes exactly the pixels whose centre lies within r + 0.5.
    const int64_t outer = static_cast<int64_t>(2 * rOut + 1) * (2 * rOut + 1);
    const int64_t inner = rIn > 0 ? static_cast<int64_t>(2 * rIn + 1) * (2 * rIn + 1) : -1;
    for (int dy = std::max(-rOut, yMin); dy <= std::min(rOut, yMax); ++dy) {
        for (int dx = -rOut; dx <= rOut; ++dx) {
            const int64_t d = static_cast<int64_t>(4) * (dx * dx + dy * dy);
            if (d <= outer && d > inner) {
                setPixel(cx + dx, cy + dy, color);
            }
        }
    }
}

void Canvas::fillCircle(int cx, int cy, int r, Color color) {
    annulus(cx, cy, r, 0, -r, r, color);
}

void Canvas::ring(int cx, int cy, int r, int thickness, Color color) {
    annulus(cx, cy, r, r - thickness, -r, r, color);
}

void Canvas::lowerArc(int cx, int cy, int r, int thickness, int fromDy, Color color) {
    annulus(cx, cy, r, r - thickness, fromDy, r, color);
}

void Canvas::upperArc(int cx, int cy, int r, int thickness, int toDy, Color color) {
    annulus(cx, cy, r, r - thickness, -r, toDy, color);
}

void Canvas::fillPolygon(const std::vector<Point>& points, Color color) {
    if (points.size() < 3) {
        return;
    }
    int minY = points[0].y;
    int maxY = points[0].y;
    for (const Point& p : points) {
        minY = std::min(minY, p.y);
        maxY = std::max(maxY, p.y);
    }
    std::vector<int> crossings;
    for (int y = minY; y <= maxY; ++y) {
        // Sample at the pixel row's centre to avoid double-counting vertices.
        const double sampleY = y + 0.5;
        crossings.clear();
        for (std::size_t i = 0; i < points.size(); ++i) {
            const Point& a = points[i];
            const Point& b = points[(i + 1) % points.size()];
            if ((a.y <= sampleY) == (b.y <= sampleY)) {
                continue;
            }
            const double t = (sampleY - a.y) / (b.y - a.y);
            crossings.push_back(static_cast<int>(std::lround(a.x + t * (b.x - a.x))));
        }
        std::sort(crossings.begin(), crossings.end());
        for (std::size_t i = 0; i + 1 < crossings.size(); i += 2) {
            hline(crossings[i], y, crossings[i + 1] - crossings[i], color);
        }
    }
}

void Canvas::thickLine(Point a, Point b, int thickness, Color color) {
    const int radius = std::max(0, thickness / 2);
    const double dx = b.x - a.x;
    const double dy = b.y - a.y;
    const double length = std::sqrt(dx * dx + dy * dy);
    if (length > 0) {
        const double half = thickness / 2.0;
        const int nx = static_cast<int>(std::lround(-dy / length * half));
        const int ny = static_cast<int>(std::lround(dx / length * half));
        fillPolygon({{a.x + nx, a.y + ny},
                     {b.x + nx, b.y + ny},
                     {b.x - nx, b.y - ny},
                     {a.x - nx, a.y - ny}},
                    color);
    }
    fillCircle(a.x, a.y, radius, color);
    fillCircle(b.x, b.y, radius, color);
}

bool Canvas::operator==(const Canvas& other) const {
    return width_ == other.width_ && height_ == other.height_ && buffer_ == other.buffer_;
}

}  // namespace ui
