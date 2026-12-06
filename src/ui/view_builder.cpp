// view_builder — see header.
#include "ui/view_builder.h"

#include <iterator>
#include <vector>

#include "bus/departure_selection.h"
#include "config.h"
#include "ui/format.h"
#include "weather/forecast_selection.h"
#include "weather/sun.h"

namespace ui {
namespace {

constexpr int kOktasTotal = 8;  // 8 oktas = fully overcast = 100 %
constexpr int kFullPercent = 100;
// Night is judged at the middle of a forecast hour.
constexpr int64_t kHalfHour = timeutil::kSecondsPerHour / 2;

bool nightAt(timeutil::UtcSeconds t) {
    return weather::isNight(t, config::smhi::kLatitude, config::smhi::kLongitude);
}

std::string windText(const weather::HourlyForecast& s) {
    if (!s.windSpeedMs) {
        return "";
    }
    std::string text = std::string(config::text::kWind) + " ";
    if (s.windFromDegrees) {
        text +=
            std::string(config::text::kCompass8[weather::compassSector8(*s.windFromDegrees)]) + " ";
    }
    text += formatWhole(*s.windSpeedMs) + " " + config::text::kMetersPerSecond;
    if (s.windGustMs) {
        text += " (" + std::string(config::text::kGust) + " " + formatWhole(*s.windGustMs) + ")";
    }
    return text;
}

std::string cloudText(const weather::HourlyForecast& s) {
    if (!s.cloudOktas) {
        return "";
    }
    const int percent = *s.cloudOktas * kFullPercent / kOktasTotal;
    return std::string(config::text::kCloudiness) + " " + std::to_string(percent) + " " +
           config::text::kPercent;
}

std::string precipitationText(const weather::HourlyForecast& s) {
    const weather::PrecipitationKind kind = weather::precipitationKindForStep(s);
    if (kind == weather::PrecipitationKind::None) {
        return s.precipitationMm ? config::text::kNoPrecipitation : "";
    }
    return std::string(weather::precipitationLabel(kind)) + " " +
           formatOneDecimal(*s.precipitationMm) + " " + config::text::kMillimeters;
}

std::string thunderText(const weather::HourlyForecast& s) {
    const auto thunder = weather::notableThunder(s, config::smhi::kThunderShowThresholdPercent);
    if (!thunder) {
        return "";
    }
    return std::string(config::text::kThunder) + " " + std::to_string(*thunder) + " " +
           config::text::kPercent;
}

HourView hourView(const weather::HourlyForecast& s) {
    HourView h;
    h.hour = formatHour(weather::localStartHour(s));
    h.icon = weather::forTimeOfDay(weather::iconForStep(s), nightAt(s.intervalStart + kHalfHour));
    if (s.temperatureC) {
        h.temperature = formatTemperature(weather::roundTemperature(*s.temperatureC));
    }
    if (weather::precipitationKindForStep(s) != weather::PrecipitationKind::None) {
        h.precipitation = formatOneDecimal(*s.precipitationMm) + " " + config::text::kMillimeters;
    }
    return h;
}

}  // namespace

BusView buildBusView(const BusInput& input, timeutil::UtcSeconds now, std::size_t maxRows) {
    BusView view;
    view.title = config::sl::kBusStopName;
    view.disturbance = input.disturbance;
    if (!input.fetchedAt) {
        view.offline = input.lastFetchFailed;
        view.status = view.offline ? config::text::kOffline : "";
        return view;
    }
    view.offline =
        input.lastFetchFailed ||
        bus::isBusDataStale(*input.fetchedAt, now, config::sl::kBusDataStaleAfterSeconds);
    view.status = formatStatus(*input.fetchedAt, now, view.offline);
    for (const bus::DepartureRow& row :
         bus::selectDepartures(input.departures, now, maxRows, config::sl::kNowThresholdSeconds,
                               config::sl::kOneDeparturePerLineAndDirection)) {
        view.rows.push_back({row.line, row.destination, formatMinutes(row)});
    }
    return view;
}

WeatherView buildWeatherView(const WeatherInput& input, timeutil::UtcSeconds now) {
    WeatherView view;
    view.title = config::text::kWeatherPlace;
    if (input.fetchedAt) {
        // Weather is fetched hourly, so only a failed fetch makes it "offline".
        view.offline = input.lastFetchFailed;
        view.status = formatStatus(*input.fetchedAt, now, view.offline);
    } else {
        view.offline = input.lastFetchFailed;
        view.status = view.offline ? config::text::kOffline : "";
    }

    const std::vector<int> offsets(std::begin(config::smhi::kStripOffsetsHours),
                                   std::end(config::smhi::kStripOffsetsHours));
    const auto steps = weather::selectAtOffsets(input.steps, now, offsets);
    if (steps.empty()) {
        return view;
    }
    view.hasData = true;
    const weather::HourlyForecast& current = steps.front();
    view.icon = weather::forTimeOfDay(weather::iconForStep(current), nightAt(now));
    if (current.temperatureC) {
        view.temperature = formatTemperature(weather::roundTemperature(*current.temperatureC));
    }
    for (const std::string& line : {windText(current), cloudText(current),
                                    precipitationText(current), thunderText(current)}) {
        if (!line.empty()) {
            view.details.push_back(line);
        }
    }
    for (std::size_t i = 1; i < steps.size(); ++i) {
        view.hours.push_back(hourView(steps[i]));
    }
    return view;
}

MessageView buildProvisioningView() {
    return {config::text::kProvisioningTitle, std::string(config::text::kProvisioning) + ". " +
                                                  config::text::kProvisioningTimeoutNote};
}

MessageView buildNoWifiView() {
    return {config::text::kNoWifiTitle, config::text::kNoWifiBody};
}

}  // namespace ui
