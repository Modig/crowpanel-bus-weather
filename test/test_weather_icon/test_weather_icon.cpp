// Tests for the weather icon table (every SMHI symbol code), precipitation
// type mapping and the fallback rules used when the symbol is missing.
#include <unity.h>

#include <string>

#include "config.h"
#include "weather/weather_icon.h"

using weather::HourlyForecast;
using weather::iconForStep;
using weather::iconForSymbol;
using weather::PrecipitationKind;
using weather::WeatherIcon;

void setUp() {}
void tearDown() {}

static void test_every_symbol_code_maps_to_expected_icon() {
    // Independent restatement of SMHI's table, grouped by meaning.
    const WeatherIcon expected[28] = {
        WeatherIcon::Cloud,  // [0] unused
        WeatherIcon::Sun,
        WeatherIcon::Sun,  // 1–2
        WeatherIcon::SunBehindCloud,
        WeatherIcon::SunBehindCloud,  // 3–4
        WeatherIcon::Cloud,
        WeatherIcon::Cloud,  // 5–6
        WeatherIcon::Fog,    // 7
        WeatherIcon::Rain,
        WeatherIcon::Rain,
        WeatherIcon::Rain,     // 8–10
        WeatherIcon::Thunder,  // 11
        WeatherIcon::Sleet,
        WeatherIcon::Sleet,
        WeatherIcon::Sleet,  // 12–14
        WeatherIcon::Snow,
        WeatherIcon::Snow,
        WeatherIcon::Snow,  // 15–17
        WeatherIcon::Rain,
        WeatherIcon::Rain,
        WeatherIcon::Rain,     // 18–20
        WeatherIcon::Thunder,  // 21
        WeatherIcon::Sleet,
        WeatherIcon::Sleet,
        WeatherIcon::Sleet,  // 22–24
        WeatherIcon::Snow,
        WeatherIcon::Snow,
        WeatherIcon::Snow,  // 25–27
    };
    for (int code = 1; code <= 27; ++code) {
        const auto icon = iconForSymbol(code);
        TEST_ASSERT_TRUE_MESSAGE(icon.has_value(), std::to_string(code).c_str());
        TEST_ASSERT_EQUAL_MESSAGE(static_cast<int>(expected[code]), static_cast<int>(*icon),
                                  std::to_string(code).c_str());
    }
}

static void test_unknown_symbol_codes() {
    TEST_ASSERT_FALSE(iconForSymbol(0).has_value());
    TEST_ASSERT_FALSE(iconForSymbol(28).has_value());
    TEST_ASSERT_FALSE(iconForSymbol(-1).has_value());
    TEST_ASSERT_FALSE(iconForSymbol(9999).has_value());
}

static void test_precipitation_types() {
    const PrecipitationKind expected[] = {
        PrecipitationKind::None,         PrecipitationKind::Rain,  PrecipitationKind::Rain,
        PrecipitationKind::FreezingRain, PrecipitationKind::Sleet, PrecipitationKind::Snow,
        PrecipitationKind::Snow,         PrecipitationKind::Sleet, PrecipitationKind::Hail,
        PrecipitationKind::Snow,         PrecipitationKind::Hail,  PrecipitationKind::Rain,
        PrecipitationKind::FreezingRain,
    };
    for (int type = 0; type <= 12; ++type) {
        TEST_ASSERT_EQUAL_MESSAGE(static_cast<int>(expected[type]),
                                  static_cast<int>(weather::precipitationKindForType(type)),
                                  std::to_string(type).c_str());
    }
    TEST_ASSERT_EQUAL(static_cast<int>(PrecipitationKind::None),
                      static_cast<int>(weather::precipitationKindForType(13)));
    TEST_ASSERT_EQUAL(static_cast<int>(PrecipitationKind::None),
                      static_cast<int>(weather::precipitationKindForType(-1)));
}

static void test_precipitation_needs_an_amount() {
    HourlyForecast step;
    step.precipitationType = 5;
    TEST_ASSERT_EQUAL(static_cast<int>(PrecipitationKind::None),
                      static_cast<int>(weather::precipitationKindForStep(step)));
    step.precipitationMm = 0.0f;
    TEST_ASSERT_EQUAL(static_cast<int>(PrecipitationKind::None),
                      static_cast<int>(weather::precipitationKindForStep(step)));
    step.precipitationMm = 0.3f;
    TEST_ASSERT_EQUAL(static_cast<int>(PrecipitationKind::Snow),
                      static_cast<int>(weather::precipitationKindForStep(step)));
    step.precipitationType.reset();
    TEST_ASSERT_EQUAL(static_cast<int>(PrecipitationKind::None),
                      static_cast<int>(weather::precipitationKindForStep(step)));
}

static void test_labels_are_swedish() {
    TEST_ASSERT_EQUAL_STRING("Snö", weather::precipitationLabel(PrecipitationKind::Snow));
    TEST_ASSERT_EQUAL_STRING("Regn", weather::precipitationLabel(PrecipitationKind::Rain));
    TEST_ASSERT_EQUAL_STRING("", weather::precipitationLabel(PrecipitationKind::None));
}

static void test_symbol_wins_over_fallbacks() {
    HourlyForecast step;
    step.symbolCode = 1;
    step.cloudOktas = 8;
    step.precipitationMm = 2.0f;
    step.precipitationType = 1;
    TEST_ASSERT_EQUAL(static_cast<int>(WeatherIcon::Sun), static_cast<int>(iconForStep(step)));
}

static void test_fallback_from_precipitation() {
    HourlyForecast step;
    step.symbolCode = 9999;  // invalid symbol is ignored
    step.precipitationMm = 1.0f;
    step.precipitationType = 5;
    TEST_ASSERT_EQUAL(static_cast<int>(WeatherIcon::Snow), static_cast<int>(iconForStep(step)));
    step.precipitationType = 7;
    TEST_ASSERT_EQUAL(static_cast<int>(WeatherIcon::Sleet), static_cast<int>(iconForStep(step)));
    step.precipitationType = 10;
    TEST_ASSERT_EQUAL(static_cast<int>(WeatherIcon::Sleet), static_cast<int>(iconForStep(step)));
    step.precipitationType = 1;
    TEST_ASSERT_EQUAL(static_cast<int>(WeatherIcon::Rain), static_cast<int>(iconForStep(step)));
    step.precipitationType = 2;
    TEST_ASSERT_EQUAL(static_cast<int>(WeatherIcon::Thunder), static_cast<int>(iconForStep(step)));
}

static void test_fallback_from_cloud_cover() {
    HourlyForecast step;
    step.cloudOktas = config::smhi::kMostlyClearOktas;
    TEST_ASSERT_EQUAL(static_cast<int>(WeatherIcon::Sun), static_cast<int>(iconForStep(step)));
    step.cloudOktas = config::smhi::kMostlyClearOktas + 1;
    TEST_ASSERT_EQUAL(static_cast<int>(WeatherIcon::SunBehindCloud),
                      static_cast<int>(iconForStep(step)));
    step.cloudOktas = config::smhi::kPartlyCloudyOktas + 1;
    TEST_ASSERT_EQUAL(static_cast<int>(WeatherIcon::Cloud), static_cast<int>(iconForStep(step)));
}

static void test_nothing_known_gives_cloud() {
    TEST_ASSERT_EQUAL(static_cast<int>(WeatherIcon::Cloud),
                      static_cast<int>(iconForStep(HourlyForecast{})));
}

static void test_night_swaps_sun_for_moon() {
    TEST_ASSERT_EQUAL(static_cast<int>(WeatherIcon::Moon),
                      static_cast<int>(weather::forTimeOfDay(WeatherIcon::Sun, true)));
    TEST_ASSERT_EQUAL(static_cast<int>(WeatherIcon::MoonBehindCloud),
                      static_cast<int>(weather::forTimeOfDay(WeatherIcon::SunBehindCloud, true)));
    TEST_ASSERT_EQUAL(static_cast<int>(WeatherIcon::Sun),
                      static_cast<int>(weather::forTimeOfDay(WeatherIcon::Sun, false)));
    for (WeatherIcon other : {WeatherIcon::Cloud, WeatherIcon::Rain, WeatherIcon::Snow,
                              WeatherIcon::Sleet, WeatherIcon::Thunder, WeatherIcon::Fog}) {
        TEST_ASSERT_EQUAL(static_cast<int>(other),
                          static_cast<int>(weather::forTimeOfDay(other, true)));
    }
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_every_symbol_code_maps_to_expected_icon);
    RUN_TEST(test_unknown_symbol_codes);
    RUN_TEST(test_precipitation_types);
    RUN_TEST(test_precipitation_needs_an_amount);
    RUN_TEST(test_labels_are_swedish);
    RUN_TEST(test_symbol_wins_over_fallbacks);
    RUN_TEST(test_fallback_from_precipitation);
    RUN_TEST(test_fallback_from_cloud_cover);
    RUN_TEST(test_nothing_known_gives_cloud);
    RUN_TEST(test_night_swaps_sun_for_moon);
    return UNITY_END();
}
