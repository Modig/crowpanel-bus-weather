// font — see header. Format reference: U8g2 csrc/u8g2_font.c
// (u8g2_font_get_glyph_data, u8g2_font_decode_glyph).
#include "ui/text/font.h"

#include <algorithm>

#include "ui/text/utf8.h"

namespace ui {
namespace {

// Font header layout (byte offsets).
constexpr int kBitsPer0 = 2;
constexpr int kBitsPer1 = 3;
constexpr int kBitsPerCharWidth = 4;
constexpr int kBitsPerCharHeight = 5;
constexpr int kBitsPerCharX = 6;
constexpr int kBitsPerCharY = 7;
constexpr int kBitsPerDeltaX = 8;
constexpr int kAscentA = 13;
constexpr int kDescentG = 14;
constexpr int kStartUpperA = 17;  // 16-bit big endian offset
constexpr int kStartLowerA = 19;
constexpr int kHeaderSize = 23;
// Each glyph record: [encoding][offset to next record][bitstream...]
constexpr int kGlyphRecordHeader = 2;
constexpr char32_t kLastLatin1 = 0xFF;

int readOffset(const uint8_t* p) {
    return (p[0] << 8) | p[1];
}

// Reads the variable-width fields of U8g2's glyph bitstream (LSB first).
class BitReader {
  public:
    explicit BitReader(const uint8_t* data) : ptr_(data) {}

    unsigned unsignedBits(int count) {
        unsigned value = *ptr_ >> bitPos_;
        int end = bitPos_ + count;
        if (end >= 8) {
            ++ptr_;
            value |= static_cast<unsigned>(*ptr_) << (8 - bitPos_);
            end -= 8;
        }
        bitPos_ = end;
        return value & ((1u << count) - 1u);
    }

    int signedBits(int count) { return static_cast<int>(unsignedBits(count)) - (1 << (count - 1)); }

  private:
    const uint8_t* ptr_;
    int bitPos_ = 0;
};

}  // namespace

int Font::ascent() const {
    return static_cast<int8_t>(data_[kAscentA]);
}

int Font::descent() const {
    return -static_cast<int8_t>(data_[kDescentG]);
}

const uint8_t* Font::glyph(char32_t codePoint) const {
    if (codePoint > kLastLatin1) {
        return nullptr;
    }
    const uint8_t* p = data_ + kHeaderSize;
    // The header holds shortcuts to the first 'A' and 'a' records.
    if (codePoint >= U'a') {
        p += readOffset(data_ + kStartLowerA);
    } else if (codePoint >= U'A') {
        p += readOffset(data_ + kStartUpperA);
    }
    for (;;) {
        const uint8_t next = p[1];
        if (next == 0) {
            return nullptr;
        }
        if (p[0] == codePoint) {
            return p + kGlyphRecordHeader;
        }
        p += next;
    }
}

const uint8_t* Font::glyphOrFallback(char32_t codePoint) const {
    const uint8_t* g = glyph(codePoint);
    return g != nullptr ? g : glyph(kReplacementChar);
}

bool Font::hasGlyph(char32_t codePoint) const {
    return glyph(codePoint) != nullptr;
}

int Font::drawGlyph(Canvas* canvas, int x, int y, const uint8_t* g, Color color) const {
    BitReader bits(g);
    const int width = static_cast<int>(bits.unsignedBits(data_[kBitsPerCharWidth]));
    const int height = static_cast<int>(bits.unsignedBits(data_[kBitsPerCharHeight]));
    const int offsetX = bits.signedBits(data_[kBitsPerCharX]);
    const int offsetY = bits.signedBits(data_[kBitsPerCharY]);
    const int advance = bits.signedBits(data_[kBitsPerDeltaX]);
    if (canvas == nullptr || width == 0) {
        return advance;
    }

    // Glyph pixels are run-length encoded: alternating runs of background
    // (a) and foreground (b) pixels, row by row, with a repeat bit.
    const int left = x + offsetX;
    const int top = y - (height + offsetY);
    int col = 0;
    int row = 0;
    auto run = [&](int length, bool foreground) {
        while (length > 0) {
            const int span = std::min(length, width - col);
            if (foreground) {
                canvas->hline(left + col, top + row, span, color);
            }
            length -= span;
            col += span;
            if (col == width) {
                col = 0;
                ++row;
            }
        }
    };
    while (row < height) {
        const int background = static_cast<int>(bits.unsignedBits(data_[kBitsPer0]));
        const int foreground = static_cast<int>(bits.unsignedBits(data_[kBitsPer1]));
        do {
            run(background, false);
            run(foreground, true);
        } while (bits.unsignedBits(1) != 0 && row < height);
    }
    return advance;
}

int Font::textWidth(const std::string& utf8) const {
    int width = 0;
    for (std::size_t pos = 0; pos < utf8.size();) {
        if (const uint8_t* g = glyphOrFallback(nextCodePoint(utf8, pos))) {
            width += drawGlyph(nullptr, 0, 0, g, Color::Black);
        }
    }
    return width;
}

int Font::drawText(Canvas& canvas, int x, int y, const std::string& utf8, Color color) const {
    for (std::size_t pos = 0; pos < utf8.size();) {
        if (const uint8_t* g = glyphOrFallback(nextCodePoint(utf8, pos))) {
            x += drawGlyph(&canvas, x, y, g, color);
        }
    }
    return x;
}

}  // namespace ui
