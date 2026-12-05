// weather_icon — see header. Code tables from SMHI's SNOW1g documentation
// (copied in docs/api-notes.md).
#include "weather/weather_icon.h"

#include "config.h"

namespace weather {
namespace {

constexpr int kFirstSymbol = 1;
constexpr int kThunderstormPrecipType = 2;

// Index = symbol code - 1.
constexpr WeatherIcon kSymbolIcons[] = {
    WeatherIcon::Sun,             // 1  Clear sky
    WeatherIcon::Sun,             // 2  Nearly clear sky
    WeatherIcon::SunBehindCloud,  // 3  Variable cloudiness
    WeatherIcon::SunBehindCloud,  // 4  Halfclear sky
    WeatherIcon::Cloud,           // 5  Cloudy sky
    WeatherIcon::Cloud,           // 6  Overcast
    WeatherIcon::Fog,             // 7  Fog
    WeatherIcon::Rain,            // 8  Light rain showers
    WeatherIcon::Rain,            // 9  Moderate rain showers
    WeatherIcon::Rain,            // 10 Heavy rain showers
    WeatherIcon::Thunder,         // 11 Thunderstorm
    WeatherIcon::Sleet,           // 12 Light sleet showers
    WeatherIcon::Sleet,           // 13 Moderate sleet showers
    WeatherIcon::Sleet,           // 14 Heavy sleet showers
    WeatherIcon::Snow,            // 15 Light snow showers
    WeatherIcon::Snow,            // 16 Moderate snow showers
    WeatherIcon::Snow,            // 17 Heavy snow showers
    WeatherIcon::Rain,            // 18 Light rain
    WeatherIcon::Rain,            // 19 Moderate rain
    WeatherIcon::Rain,            // 20 Heavy rain
    WeatherIcon::Thunder,         // 21 Thunder
    WeatherIcon::Sleet,           // 22 Light sleet
    WeatherIcon::Sleet,           // 23 Moderate sleet
    WeatherIcon::Sleet,           // 24 Heavy sleet
    WeatherIcon::Snow,            // 25 Light snowfall
    WeatherIcon::Snow,            // 26 Moderate snowfall
    WeatherIcon::Snow,            // 27 Heavy snowfall
};
constexpr int kSymbolCount = sizeof(kSymbolIcons) / sizeof(kSymbolIcons[0]);

// Index = SMHI precipitation category.
constexpr PrecipitationKind kPrecipitationKinds[] = {
    PrecipitationKind::None,          // 0  No precipitation
    PrecipitationKind::Rain,          // 1  Rain
    PrecipitationKind::Rain,          // 2  Thunderstorm (rain; thunder shown by icon)
    PrecipitationKind::FreezingRain,  // 3  Freezing rain
    PrecipitationKind::Sleet,         // 4  Mixed/ice
    PrecipitationKind::Snow,          // 5  Snow
    PrecipitationKind::Snow,          // 6  Wet snow
    PrecipitationKind::Sleet,         // 7  Mixture of rain and snow
    PrecipitationKind::Hail,          // 8  Ice pellets
    PrecipitationKind::Snow,          // 9  Graupel (snow pellets)
    PrecipitationKind::Hail,          // 10 Hail
    PrecipitationKind::Rain,          // 11 Drizzle
    PrecipitationKind::FreezingRain,  // 12 Freezing drizzle
};
constexpr int kPrecipitationTypeCount =
    sizeof(kPrecipitationKinds) / sizeof(kPrecipitationKinds[0]);

WeatherIcon iconForPrecipitation(PrecipitationKind kind) {
    switch (kind) {
        case PrecipitationKind::Snow:
            return WeatherIcon::Snow;
        case PrecipitationKind::Sleet:
        case PrecipitationKind::Hail:
            return WeatherIcon::Sleet;
        case PrecipitationKind::Rain:
        case PrecipitationKind::FreezingRain:
        case PrecipitationKind::None:
            break;
    }
    return WeatherIcon::Rain;
}

WeatherIcon iconForCloudCover(int oktas) {
    if (oktas <= config::smhi::kMostlyClearOktas) {
        return WeatherIcon::Sun;
    }
    if (oktas <= config::smhi::kPartlyCloudyOktas) {
        return WeatherIcon::SunBehindCloud;
    }
    return WeatherIcon::Cloud;
}

}  // namespace

std::optional<WeatherIcon> iconForSymbol(int symbolCode) {
    const int index = symbolCode - kFirstSymbol;
    if (index < 0 || index >= kSymbolCount) {
        return std::nullopt;
    }
    return kSymbolIcons[index];
}

PrecipitationKind precipitationKindForType(int type) {
    if (type < 0 || type >= kPrecipitationTypeCount) {
        return PrecipitationKind::None;
    }
    return kPrecipitationKinds[type];
}

WeatherIcon iconForStep(const HourlyForecast& step) {
    if (step.symbolCode) {
        if (auto icon = iconForSymbol(*step.symbolCode)) {
            return *icon;
        }
    }
    if (step.precipitationType && *step.precipitationType == kThunderstormPrecipType) {
        return WeatherIcon::Thunder;
    }
    const PrecipitationKind kind = precipitationKindForStep(step);
    if (kind != PrecipitationKind::None) {
        return iconForPrecipitation(kind);
    }
    if (step.cloudOktas) {
        return iconForCloudCover(*step.cloudOktas);
    }
    return WeatherIcon::Cloud;
}

PrecipitationKind precipitationKindForStep(const HourlyForecast& step) {
    if (!step.precipitationMm || *step.precipitationMm <= 0.0f || !step.precipitationType) {
        return PrecipitationKind::None;
    }
    return precipitationKindForType(*step.precipitationType);
}

WeatherIcon forTimeOfDay(WeatherIcon icon, bool isNight) {
    if (!isNight) {
        return icon;
    }
    switch (icon) {
        case WeatherIcon::Sun:
            return WeatherIcon::Moon;
        case WeatherIcon::SunBehindCloud:
            return WeatherIcon::MoonBehindCloud;
        default:
            return icon;
    }
}

const char* precipitationLabel(PrecipitationKind kind) {
    switch (kind) {
        case PrecipitationKind::Rain:
            return config::text::kPrecipRain;
        case PrecipitationKind::Snow:
            return config::text::kPrecipSnow;
        case PrecipitationKind::Sleet:
            return config::text::kPrecipSleet;
        case PrecipitationKind::Hail:
            return config::text::kPrecipHail;
        case PrecipitationKind::FreezingRain:
            return config::text::kPrecipFreezingRain;
        case PrecipitationKind::None:
            break;
    }
    return "";
}

}  // namespace weather
