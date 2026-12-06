// forecast_selection — picks the forecast steps to show (the current hour plus
// upcoming ones) and derives display-ready values from a step.
#pragma once

#include <cstddef>
#include <vector>

#include "weather/forecast.h"

namespace weather {

// Steps from the one covering `now` onwards, in time order, at most `count`.
// A step covers [intervalStart, time), so the first step whose `time` is after
// `now` is the current hour. Steps already over are dropped, which keeps an
// hour-old download useful if a refresh fails.
std::vector<HourlyForecast> selectUpcoming(const std::vector<HourlyForecast>& steps,
                                           timeutil::UtcSeconds now, std::size_t count);

// The step covering `now` (as in selectUpcoming), followed by the steps that
// start `offsetsHours` hours after it, in the given order. An offset the data
// does not reach (e.g. an old download) is left out. Empty if no step covers
// `now` or later.
std::vector<HourlyForecast> selectAtOffsets(const std::vector<HourlyForecast>& steps,
                                            timeutil::UtcSeconds now,
                                            const std::vector<int>& offsetsHours);

// Stockholm wall-clock hour (0–23) at which a step starts, for labels like "14".
int localStartHour(const HourlyForecast& step);

// Temperature for display: rounded to whole degrees, never "-0".
int roundTemperature(float celsius);

// Index into an 8-point compass (0 = N, 1 = NE, ... 7 = NW).
int compassSector8(int fromDegrees);

// Thunder probability worth mentioning (>= threshold), else nothing.
std::optional<int> notableThunder(const HourlyForecast& step, int thresholdPercent);

}  // namespace weather
