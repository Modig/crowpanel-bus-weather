// canvas — an in-memory 1-bit image plus the drawing primitives every screen
// and icon is built from.
//
// The whole UI renders into a Canvas; the device then copies the finished
// buffer to the e-paper, and the host writes it to PNG/PBM. Keeping all
// drawing here (instead of calling the display library) is what makes
// previews and snapshot tests pixel-identical to the device.
//
// Primitives use integer coordinates and exact integer/float operations only
// (no trigonometry), so results are identical on every compiler and CPU.
#pragma once

#include <cstdint>
#include <vector>

namespace ui {

enum class Color : uint8_t { White, Black };

struct Point {
    int x;
    int y;
};

class Canvas {
  public:
    Canvas(int width, int height);

    int width() const { return width_; }
    int height() const { return height_; }
    int bytesPerRow() const { return bytesPerRow_; }

    // Row-major, 8 pixels per byte, most significant bit = leftmost pixel,
    // bit set = black. Same layout as a binary PBM (P4) image.
    const std::vector<uint8_t>& buffer() const { return buffer_; }

    void clear(Color color = Color::White);
    void setPixel(int x, int y, Color color);  // silently clips
    Color pixel(int x, int y) const;           // White outside the canvas

    void hline(int x, int y, int length, Color color);
    void vline(int x, int y, int length, Color color);
    void fillRect(int x, int y, int w, int h, Color color);
    void rect(int x, int y, int w, int h, int thickness, Color color);

    void fillCircle(int cx, int cy, int r, Color color);
    void ring(int cx, int cy, int r, int thickness, Color color);
    // Part of a ring with y >= cy + fromDy (relative to the centre); used for
    // smiles and umbrella hooks without needing angles.
    void lowerArc(int cx, int cy, int r, int thickness, int fromDy, Color color);
    void upperArc(int cx, int cy, int r, int thickness, int toDy, Color color);

    // Even-odd scanline fill; works for concave shapes too.
    void fillPolygon(const std::vector<Point>& points, Color color);
    // A line `thickness` pixels wide with round ends.
    void thickLine(Point a, Point b, int thickness, Color color);

    bool operator==(const Canvas& other) const;

  private:
    // Pixels at distance (squared, in half-pixel units) inside [rIn, rOut) of
    // the centre, restricted to rows yMin..yMax relative to the centre.
    void annulus(int cx, int cy, int rOut, int rIn, int yMin, int yMax, Color color);

    int width_;
    int height_;
    int bytesPerRow_;
    std::vector<uint8_t> buffer_;
};

}  // namespace ui
