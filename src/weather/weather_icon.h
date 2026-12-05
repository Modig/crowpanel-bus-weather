// weather_icon — which illustration and precipitation label to show.
//
// All SMHI symbol codes map to one of eight friendly icons in a single table
// (weather_icon.cpp). When a symbol is missing, the icon is derived from the
// precipitation type and cloud cover instead.
#pragma once

#include <optional>

#include "weather/forecast.h"

namespace weather {

enum class WeatherIcon {
    Sun,              // clear: smiling sun
    SunBehindCloud,   // partly cloudy: sun peeking behind a cloud
    Cloud,            // cloudy: fluffy cloud with a face
    Rain,             // umbrella with raindrops
    Snow,             // snowman with falling flakes
    Sleet,            // umbrella with drops and flakes
    Thunder,          // cloud with lightning bolt
    Fog,              // cloud with wavy lines
    Moon,             // clear night: smiling crescent moon with stars
    MoonBehindCloud,  // partly cloudy night
};

enum class PrecipitationKind { None, Rain, Snow, Sleet, Hail, FreezingRain };

// SMHI symbol code 1–27 -> icon; nothing for unknown codes.
std::optional<WeatherIcon> iconForSymbol(int symbolCode);

// SMHI predominant_precipitation_type_at_surface (0–12) -> kind.
// Unknown categories are treated as no precipitation.
PrecipitationKind precipitationKindForType(int type);

// The icon for a step: symbol code if valid, otherwise precipitation type,
// otherwise cloud cover, otherwise a plain cloud.
WeatherIcon iconForStep(const HourlyForecast& step);

// What to say about precipitation: None when the amount is missing or zero,
// even if SMHI still reports a type.
PrecipitationKind precipitationKindForStep(const HourlyForecast& step);

// At night the sun icons become moon icons; everything else is unchanged.
WeatherIcon forTimeOfDay(WeatherIcon icon, bool isNight);

// Swedish label from config.h; empty string for None.
const char* precipitationLabel(PrecipitationKind kind);

}  // namespace weather
