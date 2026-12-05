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

    bool operator==(const MessageView& o) const { return title == o.title && body == o.body; }
};

// Whatever is on the panel: one of the three screens.
struct ScreenView {
    enum class Kind { Bus, Weather, Message };
    Kind kind = Kind::Bus;
    BusView bus;
    WeatherView weather;
    MessageView message;

    static ScreenView of(BusView v) { return {Kind::Bus, std::move(v), {}, {}}; }
    static ScreenView of(WeatherView v) { return {Kind::Weather, {}, std::move(v), {}}; }
    static ScreenView of(MessageView v) { return {Kind::Message, {}, {}, std::move(v)}; }

    bool operator==(const ScreenView& o) const {
        if (kind != o.kind) {
            return false;
        }
        switch (kind) {
            case Kind::Bus:
                return bus == o.bus;
            case Kind::Weather:
                return weather == o.weather;
            case Kind::Message:
                return message == o.message;
        }
        return false;
    }
    bool operator!=(const ScreenView& o) const { return !(*this == o); }
};

}  // namespace ui
