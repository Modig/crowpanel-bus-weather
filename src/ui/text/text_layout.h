// text_layout — fitting text into a given pixel width: truncation with an
// ellipsis and word wrapping. Works on whole code points, so "å" is never
// split into broken bytes.
#pragma once

#include <string>
#include <vector>

#include "ui/text/font.h"

namespace ui {

// Latin-1 fonts have no "…" glyph, so three periods stand in for it.
constexpr char kEllipsis[] = "...";

// Returns text unchanged if it fits, otherwise the longest prefix (without
// trailing spaces) that fits together with the ellipsis. If not even the
// ellipsis fits, returns an empty string.
std::string truncateToWidth(const Font& font, const std::string& text, int maxWidth);

// Greedy word wrap on spaces. Words wider than maxWidth are truncated.
std::vector<std::string> wrapWords(const Font& font, const std::string& text, int maxWidth);

}  // namespace ui
