// forecast_selection — see header.
#include "weather/forecast_selection.h"

#include <algorithm>
#include <cmath>

namespace weather {
namespace {
constexpr int kDegreesPerCircle = 360;
constexpr int kCompassSectors = 8;
}  // namespace

std::vector<HourlyForecast> selectUpcoming(const std::vector<HourlyForecast>& steps,
                                           timeutil::UtcSeconds now, std::size_t count) {
    std::vector<HourlyForecast> sorted = steps;
    std::sort(sorted.begin(), sorted.end(),
              [](const HourlyForecast& a, const HourlyForecast& b) { return a.time < b.time; });

    std::vector<HourlyForecast> result;
    for (const HourlyForecast& step : sorted) {
        if (result.size() == count) {
            break;
        }
        if (step.time > now) {
            result.push_back(step);
        }
    }
    return result;
}

int localStartHour(const HourlyForecast& step) {
    return timeutil::toStockholm(step.intervalStart).hour;
}

int roundTemperature(float celsius) {
    const long rounded = std::lround(celsius);  // halves away from zero
    return rounded == 0 ? 0 : static_cast<int>(rounded);
}

int compassSector8(int fromDegrees) {
    const int normalized = ((fromDegrees % kDegreesPerCircle) + kDegreesPerCircle) %
                           kDegreesPerCircle;
    // Each sector is 45° wide and centred on its direction, hence the half-sector shift.
    const int sectorWidthTimes2 = 2 * kDegreesPerCircle / kCompassSectors;
    return ((2 * normalized + sectorWidthTimes2 / 2) / sectorWidthTimes2) % kCompassSectors;
}

std::optional<int> notableThunder(const HourlyForecast& step, int thresholdPercent) {
    if (step.thunderProbability && *step.thunderProbability >= thresholdPercent) {
        return step.thunderProbability;
    }
    return std::nullopt;
}

}  // namespace weather
