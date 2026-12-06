// weather_screen — current hour large on the left, later hours in a strip
// (config::smhi::kStripOffsetsHours, e.g. +3, +6 and +12 hours):
//
//   Järfälla                                   Uppdaterad 13:02
//   ─────────────────────────────────────────────────────────────
//   ( big icon )   4°                 │  16:00    19:00    01:00
//                  Vind SV 4 m/s      │   icon     icon     icon
//                  Molnighet 100 %    │    4°       3°       1°
//                  Uppehåll           │  0,2 mm
#include "config.h"
#include "ui/fonts/fonts.h"
#include "ui/icons/icons.h"
#include "ui/screens/header.h"
#include "ui/screens/screens.h"
#include "ui/text/text_layout.h"

namespace ui {
namespace {

constexpr int kBigIconSize = 150;
constexpr int kBigIconTop = 70;
constexpr int kInfoX = kMarginX + kBigIconSize + 16;
constexpr int kInfoRight = 456;  // details are truncated before the strip
constexpr int kTemperatureBaseline = 112;
constexpr int kFirstDetailBaseline = 150;
constexpr int kDetailPitch = 27;
constexpr int kStripLeft = 468;  // vertical rule position
constexpr int kStripPaddingLeft = 8;
constexpr int kStripTop = 52;
constexpr int kStripHourBaseline = kStripTop + 22;
constexpr int kStripIconTop = kStripTop + 36;
constexpr int kStripIconSize = 64;
constexpr int kStripTempBaseline = kStripIconTop + kStripIconSize + 30;
constexpr int kStripPrecipBaseline = kStripTempBaseline + 28;
constexpr int kStripRuleBottomMargin = 12;

void drawCentered(Canvas& canvas, const Font& font, int centerX, int baseline,
                  const std::string& text) {
    font.drawText(canvas, centerX - font.textWidth(text) / 2, baseline, text);
}

void drawStrip(Canvas& canvas, const WeatherView& view) {
    if (view.hours.empty()) {
        return;
    }
    canvas.fillRect(kStripLeft, kStripTop, kRuleThickness,
                    canvas.height() - kStripTop - kStripRuleBottomMargin, Color::Black);
    const int left = kStripLeft + kRuleThickness + kStripPaddingLeft;
    const int columnWidth =
        (canvas.width() - kMarginX - left) / static_cast<int>(view.hours.size());
    for (std::size_t i = 0; i < view.hours.size(); ++i) {
        const HourView& h = view.hours[i];
        const int centerX = left + columnWidth * static_cast<int>(i) + columnWidth / 2;
        drawCentered(canvas, fonts::kStripLabel, centerX, kStripHourBaseline, h.hour);
        drawWeatherIcon(canvas, h.icon, centerX - kStripIconSize / 2, kStripIconTop,
                        kStripIconSize);
        drawCentered(canvas, fonts::kStripLabel, centerX, kStripTempBaseline, h.temperature);
        drawCentered(canvas, fonts::kStripDetail, centerX, kStripPrecipBaseline, h.precipitation);
    }
}

}  // namespace

void drawWeatherScreen(Canvas& canvas, const WeatherView& view) {
    canvas.clear();
    const int bodyTop = drawHeader(canvas, view.title, view.status, view.offline);

    if (!view.hasData) {
        const Font& font = fonts::kMessageBody;
        drawCentered(canvas, font, canvas.width() / 2,
                     (bodyTop + canvas.height() + font.ascent()) / 2, config::text::kNoWeatherData);
        return;
    }

    drawWeatherIcon(canvas, view.icon, kMarginX, kBigIconTop, kBigIconSize);
    fonts::kTemperatureLarge.drawText(canvas, kInfoX, kTemperatureBaseline, view.temperature);
    const Font& detailFont = fonts::kWeatherDetail;
    for (std::size_t i = 0; i < view.details.size(); ++i) {
        detailFont.drawText(canvas, kInfoX,
                            kFirstDetailBaseline + kDetailPitch * static_cast<int>(i),
                            truncateToWidth(detailFont, view.details[i], kInfoRight - kInfoX));
    }
    drawStrip(canvas, view);
}

}  // namespace ui
