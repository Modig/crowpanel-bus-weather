// text_layout — see header.
#include "ui/text/text_layout.h"

#include <sstream>

#include "ui/text/utf8.h"

namespace ui {

std::string truncateToWidth(const Font& font, const std::string& text, int maxWidth) {
    if (font.textWidth(text) <= maxWidth) {
        return text;
    }
    const int available = maxWidth - font.textWidth(kEllipsis);
    if (available < 0) {
        return "";
    }
    std::size_t fitEnd = 0;  // byte length of the longest fitting prefix
    for (std::size_t pos = 0; pos < text.size();) {
        nextCodePoint(text, pos);
        if (font.textWidth(text.substr(0, pos)) > available) {
            break;
        }
        fitEnd = pos;
    }
    std::string prefix = text.substr(0, fitEnd);
    while (!prefix.empty() && prefix.back() == ' ') {
        prefix.pop_back();
    }
    return prefix + kEllipsis;
}

std::vector<std::string> wrapWords(const Font& font, const std::string& text, int maxWidth) {
    std::vector<std::string> lines;
    std::istringstream words(text);
    std::string word;
    std::string line;
    while (words >> word) {
        const std::string candidate = line.empty() ? word : line + " " + word;
        if (font.textWidth(candidate) <= maxWidth) {
            line = candidate;
            continue;
        }
        if (!line.empty()) {
            lines.push_back(line);
        }
        line = truncateToWidth(font, word, maxWidth);
    }
    if (!line.empty()) {
        lines.push_back(line);
    }
    return lines;
}

}  // namespace ui
