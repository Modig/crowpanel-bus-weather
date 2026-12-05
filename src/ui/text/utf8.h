// utf8 — minimal UTF-8 decoding. All text (API data and config strings) is
// UTF-8; the fonts are indexed by Unicode code point.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace ui {

constexpr char32_t kReplacementChar = U'?';

// Decodes the code point starting at text[pos] and advances pos past it.
// Malformed sequences yield kReplacementChar and advance by one byte, so a
// broken string can never stall or crash the renderer.
char32_t nextCodePoint(const std::string& text, std::size_t& pos);

// Number of code points (characters) in a UTF-8 string.
std::size_t codePointCount(const std::string& text);

}  // namespace ui
