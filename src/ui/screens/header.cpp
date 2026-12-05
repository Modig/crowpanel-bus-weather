// header — see header.h.
#include "ui/screens/header.h"

#include "ui/fonts/fonts.h"
#include "ui/text/text_layout.h"

namespace ui {
namespace {
constexpr int kTitleBaseline = 28;
constexpr int kStatusPadding = 3;  // around inverted offline text
constexpr int kTitleStatusGap = 16;
}  // namespace

int drawHeader(Canvas& canvas, const std::string& title, const std::string& status, bool offline) {
    const Font& titleFont = fonts::kHeaderTitle;
    const Font& statusFont = fonts::kHeaderInfo;
    const int right = canvas.width() - kMarginX;

    const int statusWidth = statusFont.textWidth(status);
    const int statusX = right - statusWidth;
    if (!status.empty()) {
        if (offline) {
            canvas.fillRect(statusX - kStatusPadding,
                            kTitleBaseline - statusFont.ascent() - kStatusPadding,
                            statusWidth + 2 * kStatusPadding,
                            statusFont.lineHeight() + 2 * kStatusPadding, Color::Black);
        }
        statusFont.drawText(canvas, statusX, kTitleBaseline, status,
                            offline ? Color::White : Color::Black);
    }

    const int titleWidth = statusX - kTitleStatusGap - kMarginX;
    titleFont.drawText(canvas, kMarginX, kTitleBaseline,
                       truncateToWidth(titleFont, title, titleWidth));
    canvas.fillRect(kMarginX, kHeaderHeight - kRuleThickness, canvas.width() - 2 * kMarginX,
                    kRuleThickness, Color::Black);
    return kHeaderHeight;
}

}  // namespace ui
