// font — measures and draws UTF-8 text with U8g2-format bitmap fonts.
//
// Only the font *data* comes from U8g2 (see src/ui/fonts/). The decoder here
// is our own, written against U8g2's documented RLE glyph format, so it runs
// unchanged on the host and the device. Fonts cover Latin-1 (U+0020–U+00FF);
// anything outside is drawn as '?'.
#pragma once

#include <cstdint>
#include <string>

#include "ui/canvas/canvas.h"

namespace ui {

class Font {
  public:
    explicit constexpr Font(const uint8_t* data) : data_(data) {}

    // Height of capital letters above the baseline ("A").
    int ascent() const;
    // Depth below the baseline of letters like "g" (positive number).
    int descent() const;
    // Ascent + descent: the vertical space one line of text needs.
    int lineHeight() const { return ascent() + descent(); }

    bool hasGlyph(char32_t codePoint) const;
    int textWidth(const std::string& utf8) const;
    // Draws with the baseline at y; returns the x after the last glyph.
    int drawText(Canvas& canvas, int x, int y, const std::string& utf8,
                 Color color = Color::Black) const;

  private:
    const uint8_t* glyph(char32_t codePoint) const;
    const uint8_t* glyphOrFallback(char32_t codePoint) const;
    int drawGlyph(Canvas* canvas, int x, int y, const uint8_t* glyph, Color color) const;

    const uint8_t* data_;
};

}  // namespace ui
