// sun — is the sun up? Used to swap sun icons for moon icons at night.
//
// Computed locally (NOAA's low-precision solar position formulas, accurate to
// about a minute for sunrise/sunset), so it costs no extra network request.
#pragma once

#include "timeutil/stockholm_time.h"

namespace weather {

// Sun elevation above the horizon in degrees at the given place and time.
double solarElevationDegrees(timeutil::UtcSeconds utc, double latitude, double longitude);

// True when the sun's upper edge is below the horizon (elevation < -0.833°,
// which accounts for the sun's radius and atmospheric refraction).
bool isNight(timeutil::UtcSeconds utc, double latitude, double longitude);

}  // namespace weather
