// forecast — data model for one hourly SMHI forecast step.
//
// Every value is optional because SMHI marks missing data with 9999; the UI
// must be able to leave a field out rather than show a bogus number.
#pragma once

#include <optional>

#include "timeutil/stockholm_time.h"

namespace weather {

struct HourlyForecast {
    // SMHI stamps each step with the END of its one-hour interval; interval
    // values (precipitation) cover [intervalStart, time).
    timeutil::UtcSeconds time = 0;
    timeutil::UtcSeconds intervalStart = 0;

    std::optional<float> temperatureC;
    std::optional<float> windSpeedMs;
    std::optional<float> windGustMs;
    std::optional<int> windFromDegrees;
    std::optional<int> cloudOktas;          // 0 (clear) – 8 (overcast)
    std::optional<float> precipitationMm;   // per hour
    std::optional<int> precipitationType;   // SMHI category 0–12
    std::optional<int> thunderProbability;  // percent
    std::optional<int> symbolCode;          // SMHI weather symbol 1–27
};

}  // namespace weather
