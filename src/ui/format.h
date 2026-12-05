// format — turns numbers and times into the Swedish strings shown on screen
// (decimal comma, 24-hour clock, "Nu", "5 min", "4°").
#pragma once

#include <string>

#include "bus/departure_selection.h"
#include "timeutil/stockholm_time.h"

namespace ui {

// "HH:MM" in Stockholm local time.
std::string formatClock(timeutil::UtcSeconds utc);
// "HH:00" for the local hour a forecast step starts.
std::string formatHour(int hour);
// "Nu" or "5 min".
std::string formatMinutes(const bus::DepartureRow& row);
// "4°", "-3°".
std::string formatTemperature(int celsius);
// One decimal with a comma: 1.25 -> "1,3", 0 -> "0,0".
std::string formatOneDecimal(float value);
// Whole number with no decimals: 3.6 -> "4".
std::string formatWhole(float value);
// Data age for the offline marker: "3 min", "2 h".
std::string formatAge(int64_t seconds);
// "Uppdaterad 13:24", or when offline "Offline · Uppdaterad 13:24 (12 min sedan)".
std::string formatStatus(timeutil::UtcSeconds fetchedAt, timeutil::UtcSeconds now, bool offline);

}  // namespace ui
