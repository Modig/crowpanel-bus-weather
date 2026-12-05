// sun — see header. Formulas: NOAA / Astronomical Almanac low-precision
// solar coordinates (valid for decades around J2000).
#include "weather/sun.h"

#include <cmath>

namespace weather {
namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr double kDegToRad = kPi / 180.0;
constexpr double kSecondsPerDay = 86400.0;
constexpr double kUnixEpochJulianDay = 2440587.5;
constexpr double kJ2000JulianDay = 2451545.0;
// Sunrise/sunset are defined at this elevation (solar radius + refraction).
constexpr double kHorizonDegrees = -0.833;

double normalizeDegrees(double d) {
    d = std::fmod(d, 360.0);
    return d < 0 ? d + 360.0 : d;
}

}  // namespace

double solarElevationDegrees(timeutil::UtcSeconds utc, double latitude, double longitude) {
    const double n = utc / kSecondsPerDay + kUnixEpochJulianDay - kJ2000JulianDay;
    const double meanLongitude = normalizeDegrees(280.460 + 0.9856474 * n);
    const double meanAnomaly = normalizeDegrees(357.528 + 0.9856003 * n) * kDegToRad;
    const double eclipticLongitude =
        (meanLongitude + 1.915 * std::sin(meanAnomaly) + 0.020 * std::sin(2 * meanAnomaly)) *
        kDegToRad;
    const double obliquity = (23.439 - 0.0000004 * n) * kDegToRad;

    const double declination = std::asin(std::sin(obliquity) * std::sin(eclipticLongitude));
    const double rightAscension =
        std::atan2(std::cos(obliquity) * std::sin(eclipticLongitude), std::cos(eclipticLongitude));
    const double siderealHours = std::fmod(18.697374558 + 24.06570982441908 * n, 24.0);
    const double hourAngle = (siderealHours * 15.0 + longitude) * kDegToRad - rightAscension;

    const double lat = latitude * kDegToRad;
    const double sinElevation = std::sin(lat) * std::sin(declination) +
                                std::cos(lat) * std::cos(declination) * std::cos(hourAngle);
    return std::asin(sinElevation) / kDegToRad;
}

bool isNight(timeutil::UtcSeconds utc, double latitude, double longitude) {
    return solarElevationDegrees(utc, latitude, longitude) < kHorizonDegrees;
}

}  // namespace weather
