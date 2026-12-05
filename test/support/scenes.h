// Sample screens rendered from fixtures and hand-made data. Shared by the
// snapshot tests (test/test_ui_snapshots) and the PNG preview tool
// (tools/preview), so what you review is exactly what is tested.
#pragma once

#include <string>
#include <vector>

#include "bus/departures_parser.h"
#include "bus/deviations.h"
#include "config.h"
#include "fixtures.h"
#include "ui/canvas/canvas.h"
#include "ui/icons/icons.h"
#include "ui/screens/screens.h"
#include "ui/view_builder.h"
#include "weather/smhi_parser.h"

namespace scenes {

struct Scene {
    std::string name;
    ui::Canvas canvas;
};

inline timeutil::UtcSeconds at(const char* iso) {
    return *timeutil::parseTimestamp(iso);
}

inline ui::Canvas panel() {
    return ui::Canvas(config::display::kWidth, config::display::kHeight);
}

inline bus::Departure dep(const char* line, int dir, const char* dest, const char* localTime) {
    bus::Departure d;
    d.line = line;
    d.directionCode = dir;
    d.destination = dest;
    d.time = at(localTime);
    d.isRealtime = true;
    return d;
}

inline weather::HourlyForecast step(const char* endUtc, float temp, int symbol, float precip,
                                    int precipType, float wind, float gust, int dir, int clouds,
                                    int thunder) {
    weather::HourlyForecast s;
    s.time = at(endUtc);
    s.intervalStart = s.time - timeutil::kSecondsPerHour;
    s.temperatureC = temp;
    s.symbolCode = symbol;
    s.precipitationMm = precip;
    s.precipitationType = precipType;
    s.windSpeedMs = wind;
    s.windGustMs = gust;
    s.windFromDegrees = dir;
    s.cloudOktas = clouds;
    s.thunderProbability = thunder;
    return s;
}

inline Scene busScene(const std::string& name, const ui::BusInput& input, const char* now) {
    Scene s{name, panel()};
    ui::drawBusScreen(s.canvas, ui::buildBusView(input, at(now), ui::busRowCapacity()));
    return s;
}

inline Scene weatherScene(const std::string& name, const ui::WeatherInput& input, const char* now) {
    Scene s{name, panel()};
    ui::drawWeatherScreen(s.canvas, ui::buildWeatherView(input, at(now)));
    return s;
}

inline std::vector<Scene> allScenes() {
    std::vector<Scene> scenes;
    const auto realDepartures =
        bus::parseDeparturesJson(readFixture("sl_departures_skalby_2026-12-05.json")).departures;

    // Real SL data as fetched on 2026-12-05.
    scenes.push_back(busScene("bus_real", {realDepartures, at("2026-12-05T13:21:30"), false, ""},
                              "2026-12-05T13:22:00"));

    // Busy stop: more departures than fit, long Swedish names, a disturbance.
    const auto deviations =
        bus::parseDeviationsJson(readFixture("sl_deviations_train_2026-12-05.json")).deviations;
    const auto disturbance = bus::selectDisturbance(deviations, at("2026-12-05T12:45:00+01:00"),
                                                    bus::disturbanceCriteriaFromConfig());
    const std::vector<bus::Departure> busy = {
        dep("541", 2, "Jakobsbergs station", "2026-12-05T12:45:20"),
        dep("518", 1, "Hägersten via Älvsjö, Östberga och Årsta", "2026-12-05T12:46:30"),
        dep("541", 1, "Vällingby", "2026-12-05T12:51:00"),
        dep("518", 2, "Kista", "2026-12-05T12:53:00"),
        dep("178X", 1, "Mörby station", "2026-12-05T12:59:00"),
        dep("567", 1, "Görväln", "2026-12-05T13:05:00"),
        dep("560", 2, "Barkarby station", "2026-12-05T13:07:00"),
    };
    scenes.push_back(
        busScene("bus_busy_disturbance",
                 {busy, at("2026-12-05T12:45:00"), false, disturbance ? disturbance->header : ""},
                 "2026-12-05T12:45:00"));

    // Wi-Fi lost for 12 minutes: minutes recomputed, offline marker.
    scenes.push_back(busScene("bus_offline", {realDepartures, at("2026-12-05T13:10:00"), true, ""},
                              "2026-12-05T13:22:00"));

    scenes.push_back(
        busScene("bus_empty", {{}, at("2026-12-05T01:30:00"), false, ""}, "2026-12-05T01:30:00"));

    // Real SMHI data as fetched on 2026-12-05 (overcast, daytime).
    const auto realForecast =
        weather::parseForecastJson(readFixture("smhi_snow1g_jarfalla_2026-12-05.json")).steps;
    scenes.push_back(weatherScene("weather_real", {realForecast, at("2026-12-05T12:16:11Z"), false},
                                  "2026-12-05T12:22:00Z"));

    // Clear night going partly cloudy (moon icons).
    scenes.push_back(weatherScene("weather_night",
                                  {{step("2026-12-05T21:00:00Z", -3.4f, 1, 0, 0, 2, 4, 20, 0, 0),
                                    step("2026-12-05T22:00:00Z", -4.1f, 2, 0, 0, 2, 4, 20, 1, 0),
                                    step("2026-12-05T23:00:00Z", -4.6f, 3, 0, 0, 3, 5, 30, 4, 0),
                                    step("2026-12-06T00:00:00Z", -5.0f, 6, 0, 0, 3, 6, 30, 8, 0),
                                    step("2026-12-06T01:00:00Z", -5.2f, 7, 0, 0, 1, 2, 30, 8, 0)},
                                   at("2026-12-05T20:02:00Z"),
                                   false},
                                  "2026-12-05T20:10:00Z"));

    // Winter snow with sleet later.
    scenes.push_back(
        weatherScene("weather_snow",
                     {{step("2026-12-05T13:00:00Z", -0.4f, 26, 1.2f, 5, 8, 14, 10, 8, 0),
                       step("2026-12-05T14:00:00Z", 0.2f, 26, 1.6f, 6, 9, 15, 15, 8, 0),
                       step("2026-12-05T15:00:00Z", 0.8f, 23, 0.9f, 7, 9, 16, 20, 8, 0),
                       step("2026-12-05T16:00:00Z", 1.4f, 19, 2.3f, 1, 10, 17, 30, 8, 0),
                       step("2026-12-05T17:00:00Z", 1.1f, 12, 0.4f, 7, 8, 13, 30, 8, 0)},
                      at("2026-12-05T12:02:00Z"),
                      false},
                     "2026-12-05T12:10:00Z"));

    // Summer thunderstorm (thunder probability shown).
    scenes.push_back(
        weatherScene("weather_thunder",
                     {{step("2026-07-10T13:00:00Z", 24.6f, 11, 3.4f, 2, 6, 15, 225, 7, 40),
                       step("2026-07-10T14:00:00Z", 23.2f, 21, 1.1f, 2, 5, 12, 225, 6, 35),
                       step("2026-07-10T15:00:00Z", 22.0f, 9, 0.6f, 1, 4, 9, 240, 5, 12),
                       step("2026-07-10T16:00:00Z", 21.7f, 4, 0, 0, 3, 7, 250, 3, 5),
                       step("2026-07-10T17:00:00Z", 21.3f, 1, 0, 0, 3, 6, 250, 1, 2)},
                      at("2026-07-10T12:02:00Z"),
                      false},
                     "2026-07-10T12:10:00Z"));

    // Fetch failed for two hours: old forecast, offline marker.
    scenes.push_back(weatherScene("weather_offline",
                                  {realForecast, at("2026-12-05T12:16:11Z"), true},
                                  "2026-12-05T14:20:00Z"));

    scenes.push_back(
        weatherScene("weather_no_data", {{}, std::nullopt, true}, "2026-12-05T12:10:00Z"));

    {
        Scene s{"provisioning", panel()};
        ui::drawMessageScreen(s.canvas, ui::buildProvisioningView());
        scenes.push_back(std::move(s));
    }
    {
        Scene s{"no_wifi", panel()};
        ui::drawMessageScreen(s.canvas, ui::buildNoWifiView());
        scenes.push_back(std::move(s));
    }

    // Every icon at the large and strip sizes, plus the warning triangle.
    {
        using weather::WeatherIcon;
        const WeatherIcon icons[] = {
            WeatherIcon::Sun,  WeatherIcon::SunBehindCloud, WeatherIcon::Cloud,   WeatherIcon::Rain,
            WeatherIcon::Snow, WeatherIcon::Sleet,          WeatherIcon::Thunder, WeatherIcon::Fog,
            WeatherIcon::Moon, WeatherIcon::MoonBehindCloud};
        constexpr int kLarge = 170;
        constexpr int kSmall = 64;
        constexpr int kGap = 12;
        const int count = static_cast<int>(sizeof(icons) / sizeof(icons[0]));
        Scene s{"icon_gallery",
                ui::Canvas(count * (kLarge + kGap) + kGap, kLarge + kSmall + 3 * kGap)};
        for (int i = 0; i < count; ++i) {
            const int x = kGap + i * (kLarge + kGap);
            ui::drawWeatherIcon(s.canvas, icons[i], x, kGap, kLarge);
            ui::drawWeatherIcon(s.canvas, icons[i], x + (kLarge - kSmall) / 2, kLarge + 2 * kGap,
                                kSmall);
        }
        ui::drawWarningIcon(s.canvas, kGap, kLarge + 2 * kGap, 28);
        scenes.push_back(std::move(s));
    }
    return scenes;
}

}  // namespace scenes
