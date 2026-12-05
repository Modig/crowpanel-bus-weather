// view_builder — combines domain data (departures, disturbance, forecast)
// with the current time into the views the screens draw.
#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "bus/departure.h"
#include "ui/views.h"
#include "weather/forecast.h"

namespace ui {

struct BusInput {
    std::vector<bus::Departure> departures;         // last successfully fetched
    std::optional<timeutil::UtcSeconds> fetchedAt;  // none = never fetched
    bool lastFetchFailed = false;
    std::string disturbance;  // header of the selected deviation, or empty
};

struct WeatherInput {
    std::vector<weather::HourlyForecast> steps;
    std::optional<timeutil::UtcSeconds> fetchedAt;
    bool lastFetchFailed = false;
};

// maxRows comes from the bus screen layout (busRowCapacity()). Data counts as
// offline when the last fetch failed or it is older than the stale limit;
// minutes are always recomputed from the stored departure times.
BusView buildBusView(const BusInput& input, timeutil::UtcSeconds now, std::size_t maxRows);

WeatherView buildWeatherView(const WeatherInput& input, timeutil::UtcSeconds now);

// Wi-Fi setup portal instructions.
MessageView buildProvisioningView();
// No Wi-Fi settings and the portal timed out: how to try again.
MessageView buildNoWifiView();

}  // namespace ui
