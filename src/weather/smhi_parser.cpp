// smhi_parser — see header.
#include "weather/smhi_parser.h"

#include <cmath>

#include "config.h"

namespace weather {
namespace {

constexpr int kSecondsPerStep = timeutil::kSecondsPerHour;

// Parameter names as listed by /parameter.json (see docs/api-notes.md).
constexpr char kTemperature[] = "air_temperature";
constexpr char kWindSpeed[] = "wind_speed";
constexpr char kWindGust[] = "wind_speed_of_gust";
constexpr char kWindDirection[] = "wind_from_direction";
constexpr char kCloudCover[] = "cloud_area_fraction";
constexpr char kPrecipitation[] = "precipitation_amount_mean";
constexpr char kPrecipitationType[] = "predominant_precipitation_type_at_surface";
constexpr char kThunder[] = "thunderstorm_probability";
constexpr char kSymbol[] = "symbol_code";

bool isPresent(JsonVariantConst v) {
    return v.is<float>() && v.as<double>() != config::smhi::kMissingValue;
}

std::optional<float> readFloat(JsonVariantConst data, const char* name) {
    JsonVariantConst v = data[name];
    if (!isPresent(v)) {
        return std::nullopt;
    }
    return v.as<float>();
}

std::optional<int> readInt(JsonVariantConst data, const char* name) {
    JsonVariantConst v = data[name];
    if (!isPresent(v)) {
        return std::nullopt;
    }
    return static_cast<int>(std::lround(v.as<double>()));
}

}  // namespace

JsonDocument forecastFilter() {
    JsonDocument filter;
    JsonObject step = filter["timeSeries"].add<JsonObject>();
    step["time"] = true;
    step["intervalParametersStartTime"] = true;
    for (const char* name : {kTemperature, kWindSpeed, kWindGust, kWindDirection, kCloudCover,
                             kPrecipitation, kPrecipitationType, kThunder, kSymbol}) {
        step["data"][name] = true;
    }
    return filter;
}

ForecastParseResult parseForecast(JsonVariantConst root) {
    ForecastParseResult result;
    JsonArrayConst series = root["timeSeries"].as<JsonArrayConst>();
    if (series.isNull()) {
        return result;
    }
    result.ok = true;

    for (JsonVariantConst item : series) {
        const auto time = timeutil::parseTimestamp(item["time"].as<const char*>());
        if (!time) {
            ++result.skipped;
            continue;
        }
        const auto start =
            timeutil::parseTimestamp(item["intervalParametersStartTime"].as<const char*>());
        JsonVariantConst data = item["data"];

        HourlyForecast f;
        f.time = *time;
        f.intervalStart = start ? *start : *time - kSecondsPerStep;
        f.temperatureC = readFloat(data, kTemperature);
        f.windSpeedMs = readFloat(data, kWindSpeed);
        f.windGustMs = readFloat(data, kWindGust);
        f.windFromDegrees = readInt(data, kWindDirection);
        f.cloudOktas = readInt(data, kCloudCover);
        f.precipitationMm = readFloat(data, kPrecipitation);
        f.precipitationType = readInt(data, kPrecipitationType);
        f.thunderProbability = readInt(data, kThunder);
        f.symbolCode = readInt(data, kSymbol);
        result.steps.push_back(f);
    }
    return result;
}

}  // namespace weather
