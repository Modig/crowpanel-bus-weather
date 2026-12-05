// views — "view models": exactly what each screen shows, as ready-made
// strings and icons. Screens draw a view; nothing else.
//
// Because a view holds everything visible, comparing the new view with the
// previous one tells us whether the e-paper needs a refresh at all.
#pragma once

#include <string>
#include <vector>

#include "weather/weather_icon.h"

namespace ui {

struct DepartureRowView {
    std::string line;
    std::string destination;
    std::string minutes;  // "5 min" or "Nu"

    bool operator==(const DepartureRowView& o) const {
        return line == o.line && destination == o.destination && minutes == o.minutes;
    }
};

struct BusView {
    std::string title;   // stop name
    std::string status;  // "Uppdaterad 13:24" / "Offline · ..."
    bool offline = false;
    std::vector<DepartureRowView> rows;  // empty -> "Inga avgångar"
    std::string disturbance;             // empty -> no footer

    bool operator==(const BusView& o) const {
        return title == o.title && status == o.status && offline == o.offline && rows == o.rows &&
               disturbance == o.disturbance;
    }
    bool operator!=(const BusView& o) const { return !(*this == o); }
};

struct HourView {
    std::string hour;  // "14:00"
    weather::WeatherIcon icon = weather::WeatherIcon::Cloud;
    std::string temperature;    // "4°" or "" if unknown
    std::string precipitation;  // "1,2 mm" or "" if dry/unknown

    bool operator==(const HourView& o) const {
        return hour == o.hour && icon == o.icon && temperature == o.temperature &&
               precipitation == o.precipitation;
    }
};

struct WeatherView {
    std::string title;
    std::string status;
    bool offline = false;
    bool hasData = false;  // false -> "Ingen väderdata ännu"
    weather::WeatherIcon icon = weather::WeatherIcon::Cloud;
    std::string temperature;           // large, "4°"
    std::vector<std::string> details;  // wind, clouds, precipitation, thunder
    std::vector<HourView> hours;       // the strip

    bool operator==(const WeatherView& o) const {
        return title == o.title && status == o.status && offline == o.offline &&
               hasData == o.hasData && icon == o.icon && temperature == o.temperature &&
               details == o.details && hours == o.hours;
    }
    bool operator!=(const WeatherView& o) const { return !(*this == o); }
};

struct MessageView {
    std::string title;
    std::string body;
};

}  // namespace ui
