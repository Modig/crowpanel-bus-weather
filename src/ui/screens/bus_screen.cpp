// bus_screen — departure table:
//
//   Skälby idrottsplats                        Uppdaterad 13:24
//   ─────────────────────────────────────────────────────────────
//   541   Jakobsbergs station                              5 min
//   541   Vällingby                                        8 min
//   ...
//   ─────────────────────────────────────────────────────────────
//   /!\  Förseningar på grund av spårfel mellan ...
#include <algorithm>

#include "config.h"
#include "ui/fonts/fonts.h"
#include "ui/icons/icons.h"
#include "ui/screens/header.h"
#include "ui/screens/screens.h"
#include "ui/text/text_layout.h"

namespace ui {
namespace {

constexpr int kFooterHeight = 40;  // reserved even without a disturbance,
                                   // so rows don't jump when one appears
constexpr int kRowGap = 6;         // extra space between rows
constexpr int kColumnGap = 20;
// Widest content the fixed columns must hold.
constexpr char kWidestLine[] = "888X";
constexpr char kWidestMinutes[] = "888 min";
constexpr int kWarningIconSize = 28;
constexpr int kWarningTextGap = 12;

}  // namespace

BusLayout busLayout(int canvasWidth, int canvasHeight) {
    const Font& rowFont = fonts::kDepartureRow;
    BusLayout l{};
    l.bodyTop = kHeaderHeight;
    l.bodyBottom = canvasHeight - kFooterHeight;
    l.rowPitch = rowFont.lineHeight() + kRowGap;
    l.rows = std::clamp((l.bodyBottom - l.bodyTop) / l.rowPitch, kMinRows, kMaxRows);
    l.lineX = kMarginX;
    l.destinationX = l.lineX + rowFont.textWidth(kWidestLine) + kColumnGap;
    l.minutesRight = canvasWidth - kMarginX;
    l.destinationWidth =
        l.minutesRight - rowFont.textWidth(kWidestMinutes) - kColumnGap - l.destinationX;
    return l;
}

std::size_t busRowCapacity() {
    return static_cast<std::size_t>(
        busLayout(config::display::kWidth, config::display::kHeight).rows);
}

void drawBusScreen(Canvas& canvas, const BusView& view) {
    canvas.clear();
    drawHeader(canvas, view.title, view.status, view.offline);

    const Font& rowFont = fonts::kDepartureRow;
    const BusLayout l = busLayout(canvas.width(), canvas.height());
    // Centre the block of rows vertically within the body.
    const int usedHeight = l.rows * l.rowPitch;
    const int firstBaseline =
        l.bodyTop + (l.bodyBottom - l.bodyTop - usedHeight) / 2 + kRowGap / 2 + rowFont.ascent();

    if (view.rows.empty()) {
        const std::string text = config::text::kNoDepartures;
        const int y = (l.bodyTop + l.bodyBottom + rowFont.ascent()) / 2;
        rowFont.drawText(canvas, (canvas.width() - rowFont.textWidth(text)) / 2, y, text);
    }
    const int rowCount = std::min(static_cast<int>(view.rows.size()), l.rows);
    for (int i = 0; i < rowCount; ++i) {
        const DepartureRowView& row = view.rows[i];
        const int y = firstBaseline + i * l.rowPitch;
        rowFont.drawText(canvas, l.lineX, y, row.line);
        rowFont.drawText(canvas, l.destinationX, y,
                         truncateToWidth(rowFont, row.destination, l.destinationWidth));
        rowFont.drawText(canvas, l.minutesRight - rowFont.textWidth(row.minutes), y, row.minutes);
    }

    if (!view.disturbance.empty()) {
        const Font& footerFont = fonts::kFooter;
        canvas.fillRect(kMarginX, l.bodyBottom, canvas.width() - 2 * kMarginX, kRuleThickness,
                        Color::Black);
        const int iconY = l.bodyBottom + (kFooterHeight - kWarningIconSize) / 2;
        drawWarningIcon(canvas, kMarginX, iconY, kWarningIconSize);
        const int textX = kMarginX + kWarningIconSize + kWarningTextGap;
        const int baseline = l.bodyBottom + (kFooterHeight + footerFont.ascent()) / 2;
        footerFont.drawText(
            canvas, textX, baseline,
            truncateToWidth(footerFont, view.disturbance, canvas.width() - kMarginX - textX));
    }
}

}  // namespace ui
