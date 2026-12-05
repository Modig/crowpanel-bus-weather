// message_screen — a title and a wrapped paragraph, centred. Used for the
// Wi-Fi provisioning instructions.
#include "ui/fonts/fonts.h"
#include "ui/screens/header.h"
#include "ui/screens/screens.h"
#include "ui/text/text_layout.h"

namespace ui {
namespace {
constexpr int kTitleBodyGap = 18;
constexpr int kLineGap = 8;
}  // namespace

void drawMessageScreen(Canvas& canvas, const MessageView& view) {
    canvas.clear();
    const Font& titleFont = fonts::kMessageTitle;
    const Font& bodyFont = fonts::kMessageBody;
    const int maxWidth = canvas.width() - 2 * kMarginX;
    const std::vector<std::string> lines = wrapWords(bodyFont, view.body, maxWidth);

    const int bodyPitch = bodyFont.lineHeight() + kLineGap;
    const int totalHeight =
        titleFont.lineHeight() + kTitleBodyGap + bodyPitch * static_cast<int>(lines.size());
    int baseline = (canvas.height() - totalHeight) / 2 + titleFont.ascent();

    const std::string title = truncateToWidth(titleFont, view.title, maxWidth);
    titleFont.drawText(canvas, (canvas.width() - titleFont.textWidth(title)) / 2, baseline, title);
    baseline += titleFont.descent() + kTitleBodyGap + bodyFont.ascent();
    for (const std::string& line : lines) {
        bodyFont.drawText(canvas, (canvas.width() - bodyFont.textWidth(line)) / 2, baseline, line);
        baseline += bodyPitch;
    }
}

void drawScreen(Canvas& canvas, const ScreenView& view) {
    switch (view.kind) {
        case ScreenView::Kind::Bus:
            return drawBusScreen(canvas, view.bus);
        case ScreenView::Kind::Weather:
            return drawWeatherScreen(canvas, view.weather);
        case ScreenView::Kind::Message:
            return drawMessageScreen(canvas, view.message);
    }
}

}  // namespace ui
