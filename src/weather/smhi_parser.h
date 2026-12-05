// smhi_parser — turns an SMHI SNOW1g v1 point-forecast response into
// HourlyForecast steps. Same filter-then-walk approach as the SL parsers, so
// the device can parse straight from the network stream.
#pragma once

#include <ArduinoJson.h>

#include <vector>

#include "weather/forecast.h"

namespace weather {

struct ForecastParseResult {
    bool ok = false;  // false: invalid JSON or no "timeSeries" array
    std::vector<HourlyForecast> steps;
    int skipped = 0;  // steps without a valid time
};

JsonDocument forecastFilter();
ForecastParseResult parseForecast(JsonVariantConst root);

template <typename TInput>
ForecastParseResult parseForecastJson(TInput&& input) {
    JsonDocument doc;
    const DeserializationError error = deserializeJson(
        doc, std::forward<TInput>(input), DeserializationOption::Filter(forecastFilter()));
    if (error) {
        return {};
    }
    return parseForecast(doc.as<JsonVariantConst>());
}

}  // namespace weather
