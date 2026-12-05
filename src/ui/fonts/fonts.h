// fonts — the fonts each part of the UI uses, named by role so a layout can
// be retuned in one place. Data: U8g2 FreeUniversal (fur = regular,
// fub = bold) and Logisoso, all with Latin-1 coverage.
#pragma once

#include "ui/fonts/u8g2_font_data.h"
#include "ui/text/font.h"

namespace ui::fonts {

inline const Font kHeaderTitle{fontdata::fub20_tf};   // stop / place name
inline const Font kHeaderInfo{fontdata::fur14_tf};    // "Uppdaterad 13:24", "Offline"
inline const Font kDepartureRow{fontdata::fub25_tf};  // bus table rows
inline const Font kFooter{fontdata::fur17_tf};        // disturbance text
// Digits, minus and ° only: U8g2's logisoso58 has empty glyphs for å/Å.
inline const Font kTemperatureLarge{fontdata::logisoso58_tf};
inline const Font kWeatherDetail{fontdata::fur17_tf};  // wind, clouds, rain
inline const Font kStripLabel{fontdata::fub17_tf};     // strip hour + temperature
inline const Font kStripDetail{fontdata::fur14_tf};    // strip precipitation
inline const Font kMessageTitle{fontdata::fub25_tf};   // provisioning screen
inline const Font kMessageBody{fontdata::fur20_tf};

}  // namespace ui::fonts
