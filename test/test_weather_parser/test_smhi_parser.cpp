// Tests for the SMHI SNOW1g parser and forecast-step selection: the real
// response from M2, missing values (9999), step order, local-time labels
// across DST changes, and the parameter units we rely on.
#include <unity.h>

#include <string>
#include <vector>

#include "../support/fixtures.h"
#include "config.h"
#include "weather/forecast_selection.h"
#include "weather/smhi_parser.h"

using timeutil::UtcSeconds;
using weather::HourlyForecast;
using weather::parseForecastJson;

void setUp() {}
void tearDown() {}

namespace {
UtcSeconds at(const char* iso) {
    return *timeutil::parseTimestamp(iso);
}
}  // namespace

static void test_real_response() {
    const auto r = parseForecastJson(readFixture("smhi_snow1g_jarfalla_2026-12-05.json"));
    TEST_ASSERT_TRUE(r.ok);
    TEST_ASSERT_EQUAL(5, r.steps.size());  // fetched with timeseries=5
    const HourlyForecast& first = r.steps[0];
    TEST_ASSERT_EQUAL_INT64(at("2026-12-05T13:00:00Z"), first.time);
    TEST_ASSERT_EQUAL_INT64(at("2026-12-05T12:00:00Z"), first.intervalStart);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 3.8f, *first.temperatureC);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 3.9f, *first.windSpeedMs);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 9.0f, *first.windGustMs);
    TEST_ASSERT_EQUAL(244, *first.windFromDegrees);
    TEST_ASSERT_EQUAL(8, *first.cloudOktas);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, *first.precipitationMm);
    TEST_ASSERT_EQUAL(0, *first.precipitationType);
    TEST_ASSERT_EQUAL(2, *first.thunderProbability);
    TEST_ASSERT_EQUAL(6, *first.symbolCode);
}

static void test_real_response_with_configured_count() {
    // Fetched at 11:11Z with the configured timeseries count. SMHI started at
    // the model's reference hour (10:45Z), i.e. the step that was already over.
    const auto r = parseForecastJson(readFixture("smhi_snow1g_jarfalla_2026-12-06.json"));
    TEST_ASSERT_TRUE(r.ok);
    TEST_ASSERT_EQUAL(config::smhi::kTimeseriesCount, r.steps.size());
    TEST_ASSERT_EQUAL_INT64(at("2026-12-06T10:00:00Z"), r.steps.front().intervalStart);
    for (std::size_t i = 1; i < r.steps.size(); ++i) {  // hourly all the way
        TEST_ASSERT_EQUAL_INT64(timeutil::kSecondsPerHour, r.steps[i].time - r.steps[i - 1].time);
    }
}

static void test_missing_values_become_empty() {
    const auto r = parseForecastJson(readFixture("smhi_edge_cases.json"));
    TEST_ASSERT_TRUE(r.ok);
    TEST_ASSERT_EQUAL(4, r.steps.size());
    TEST_ASSERT_EQUAL(1, r.skipped);  // "not a time"

    const HourlyForecast& allMissing = r.steps[1];
    TEST_ASSERT_FALSE(allMissing.temperatureC.has_value());
    TEST_ASSERT_FALSE(allMissing.windSpeedMs.has_value());
    TEST_ASSERT_FALSE(allMissing.windGustMs.has_value());
    TEST_ASSERT_FALSE(allMissing.windFromDegrees.has_value());
    TEST_ASSERT_FALSE(allMissing.cloudOktas.has_value());
    TEST_ASSERT_FALSE(allMissing.precipitationMm.has_value());
    TEST_ASSERT_FALSE(allMissing.precipitationType.has_value());
    TEST_ASSERT_FALSE(allMissing.thunderProbability.has_value());
    TEST_ASSERT_FALSE(allMissing.symbolCode.has_value());

    // Absent keys are missing too.
    TEST_ASSERT_FALSE(r.steps[2].windSpeedMs.has_value());
}

static void test_missing_interval_start_defaults_to_one_hour_before() {
    const auto r = parseForecastJson(readFixture("smhi_edge_cases.json"));
    const HourlyForecast& last = r.steps[3];
    TEST_ASSERT_EQUAL_INT64(at("2026-10-25T02:00:00Z"), last.intervalStart);
}

static void test_invalid_input() {
    TEST_ASSERT_FALSE(parseForecastJson(std::string(R"({"timeSeries": 5})")).ok);
    TEST_ASSERT_FALSE(parseForecastJson(std::string("{")).ok);
    const auto empty = parseForecastJson(std::string(R"({"timeSeries": []})"));
    TEST_ASSERT_TRUE(empty.ok);
    TEST_ASSERT_EQUAL(0, empty.steps.size());
}

static void test_select_current_and_next_hours() {
    const auto r = parseForecastJson(readFixture("smhi_snow1g_jarfalla_2026-12-05.json"));
    // 13:22 local = 12:22Z: the 12–13Z step is the current hour.
    auto steps = weather::selectUpcoming(r.steps, at("2026-12-05T12:22:00Z"), 5);
    TEST_ASSERT_EQUAL(5, steps.size());
    TEST_ASSERT_EQUAL_INT64(at("2026-12-05T13:00:00Z"), steps[0].time);
    TEST_ASSERT_EQUAL_INT64(at("2026-12-05T17:00:00Z"), steps[4].time);

    // An hour later (e.g. after a failed refresh) the old data still works.
    steps = weather::selectUpcoming(r.steps, at("2026-12-05T13:22:00Z"), 5);
    TEST_ASSERT_EQUAL(4, steps.size());
    TEST_ASSERT_EQUAL_INT64(at("2026-12-05T14:00:00Z"), steps[0].time);

    // Exactly on the hour the step ending now is over.
    steps = weather::selectUpcoming(r.steps, at("2026-12-05T13:00:00Z"), 1);
    TEST_ASSERT_EQUAL_INT64(at("2026-12-05T14:00:00Z"), steps[0].time);
}

static void test_select_at_strip_offsets() {
    const auto r = parseForecastJson(readFixture("smhi_snow1g_jarfalla_2026-12-06.json"));
    const std::vector<int> offsets{3, 6, 12};
    // 12:12 local = 11:12Z: current 11–12Z, then 14Z, 17Z and 23Z.
    auto steps = weather::selectAtOffsets(r.steps, at("2026-12-06T11:12:00Z"), offsets);
    TEST_ASSERT_EQUAL(4, steps.size());
    TEST_ASSERT_EQUAL_INT64(at("2026-12-06T11:00:00Z"), steps[0].intervalStart);
    TEST_ASSERT_EQUAL_INT64(at("2026-12-06T14:00:00Z"), steps[1].intervalStart);
    TEST_ASSERT_EQUAL_INT64(at("2026-12-06T17:00:00Z"), steps[2].intervalStart);
    TEST_ASSERT_EQUAL_INT64(at("2026-12-06T23:00:00Z"), steps[3].intervalStart);

    // Two failed refreshes later the download still reaches +12 h.
    steps = weather::selectAtOffsets(r.steps, at("2026-12-06T13:20:00Z"), offsets);
    TEST_ASSERT_EQUAL(4, steps.size());
    TEST_ASSERT_EQUAL_INT64(at("2026-12-07T01:00:00Z"), steps[3].intervalStart);

    // One more hour and +12 h is past the data: it is left out, the rest stays.
    steps = weather::selectAtOffsets(r.steps, at("2026-12-06T14:20:00Z"), offsets);
    TEST_ASSERT_EQUAL(3, steps.size());
    TEST_ASSERT_EQUAL_INT64(at("2026-12-06T20:00:00Z"), steps[2].intervalStart);

    // Nothing covers now: nothing at all.
    TEST_ASSERT_EQUAL(
        0, weather::selectAtOffsets(r.steps, at("2026-12-07T02:00:00Z"), offsets).size());
}

static void test_select_at_offsets_skips_gaps() {
    const auto r = parseForecastJson(readFixture("smhi_snow1g_jarfalla_2026-12-06.json"));
    std::vector<HourlyForecast> gappy;
    for (const HourlyForecast& s : r.steps) {
        if (s.intervalStart != at("2026-12-06T17:00:00Z")) {
            gappy.push_back(s);
        }
    }
    const auto steps = weather::selectAtOffsets(gappy, at("2026-12-06T11:12:00Z"), {3, 6, 12});
    TEST_ASSERT_EQUAL(3, steps.size());  // +6 h missing, never replaced by a neighbour
    TEST_ASSERT_EQUAL_INT64(at("2026-12-06T14:00:00Z"), steps[1].intervalStart);
    TEST_ASSERT_EQUAL_INT64(at("2026-12-06T23:00:00Z"), steps[2].intervalStart);
}

static void test_select_sorts_steps() {
    const auto r = parseForecastJson(readFixture("smhi_edge_cases.json"));
    const auto steps = weather::selectUpcoming(r.steps, at("2026-10-24T23:30:00Z"), 10);
    TEST_ASSERT_EQUAL(4, steps.size());
    for (std::size_t i = 1; i < steps.size(); ++i) {
        TEST_ASSERT_TRUE(steps[i - 1].time < steps[i].time);
    }
}

static void test_local_hours_across_october_dst() {
    const auto r = parseForecastJson(readFixture("smhi_edge_cases.json"));
    const auto steps = weather::selectUpcoming(r.steps, at("2026-10-24T23:30:00Z"), 10);
    // Starts 23Z, 00Z, 01Z, 02Z -> 01 CEST, 02 CEST, 02 CET, 03 CET.
    TEST_ASSERT_EQUAL(1, weather::localStartHour(steps[0]));
    TEST_ASSERT_EQUAL(2, weather::localStartHour(steps[1]));
    TEST_ASSERT_EQUAL(2, weather::localStartHour(steps[2]));
    TEST_ASSERT_EQUAL(3, weather::localStartHour(steps[3]));
}

static void test_local_hours_across_march_dst_and_winter() {
    HourlyForecast step;
    step.intervalStart = at("2026-03-29T00:00:00Z");
    TEST_ASSERT_EQUAL(1, weather::localStartHour(step));
    step.intervalStart = at("2026-03-29T01:00:00Z");
    TEST_ASSERT_EQUAL(3, weather::localStartHour(step));
    step.intervalStart = at("2026-12-05T12:00:00Z");
    TEST_ASSERT_EQUAL(13, weather::localStartHour(step));
}

static void test_temperature_rounding() {
    TEST_ASSERT_EQUAL(4, weather::roundTemperature(3.8f));
    TEST_ASSERT_EQUAL(3, weather::roundTemperature(3.4f));
    TEST_ASSERT_EQUAL(-3, weather::roundTemperature(-2.5f));
    TEST_ASSERT_EQUAL(0, weather::roundTemperature(-0.4f));  // no "-0"
    TEST_ASSERT_EQUAL(0, weather::roundTemperature(0.4f));
}

static void test_compass_sectors() {
    TEST_ASSERT_EQUAL(0, weather::compassSector8(0));
    TEST_ASSERT_EQUAL(0, weather::compassSector8(22));
    TEST_ASSERT_EQUAL(1, weather::compassSector8(23));
    TEST_ASSERT_EQUAL(2, weather::compassSector8(90));
    TEST_ASSERT_EQUAL(5, weather::compassSector8(244));  // SV
    TEST_ASSERT_EQUAL(7, weather::compassSector8(337));
    TEST_ASSERT_EQUAL(0, weather::compassSector8(338));
    TEST_ASSERT_EQUAL(0, weather::compassSector8(350));
    TEST_ASSERT_EQUAL(0, weather::compassSector8(360));
    TEST_ASSERT_EQUAL(6, weather::compassSector8(-90));
    TEST_ASSERT_EQUAL_STRING("SV", config::text::kCompass8[weather::compassSector8(244)]);
}

static void test_thunder_threshold() {
    HourlyForecast step;
    const int threshold = config::smhi::kThunderShowThresholdPercent;
    TEST_ASSERT_FALSE(weather::notableThunder(step, threshold).has_value());
    step.thunderProbability = threshold - 1;
    TEST_ASSERT_FALSE(weather::notableThunder(step, threshold).has_value());
    step.thunderProbability = threshold;
    TEST_ASSERT_EQUAL(threshold, *weather::notableThunder(step, threshold));
}

// Guards against SMHI changing the units our display assumes.
static void test_parameter_units() {
    JsonDocument doc;
    TEST_ASSERT_FALSE(deserializeJson(doc, readFixture("smhi_snow1g_parameters.json")));
    struct Expected {
        const char* name;
        const char* unit;
    };
    const Expected expected[] = {
        {"air_temperature", "Cel"},
        {"wind_speed", "m/s"},
        {"wind_speed_of_gust", "m s**-1"},
        {"wind_from_direction", "degree"},
        {"cloud_area_fraction", "oktas"},
        {"precipitation_amount_mean", "kg/m2"},
        {"predominant_precipitation_type_at_surface", "category"},
        {"thunderstorm_probability", "percent"},
    };
    for (const Expected& e : expected) {
        bool found = false;
        for (JsonVariantConst p : doc["parameter"].as<JsonArrayConst>()) {
            if (std::string(p["name"].as<const char*>()) == e.name) {
                TEST_ASSERT_EQUAL_STRING_MESSAGE(e.unit, p["unit"].as<const char*>(), e.name);
                TEST_ASSERT_EQUAL_MESSAGE(9999, p["missingValue"].as<int>(), e.name);
                found = true;
            }
        }
        TEST_ASSERT_TRUE_MESSAGE(found, e.name);
    }
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_real_response);
    RUN_TEST(test_real_response_with_configured_count);
    RUN_TEST(test_missing_values_become_empty);
    RUN_TEST(test_missing_interval_start_defaults_to_one_hour_before);
    RUN_TEST(test_invalid_input);
    RUN_TEST(test_select_current_and_next_hours);
    RUN_TEST(test_select_at_strip_offsets);
    RUN_TEST(test_select_at_offsets_skips_gaps);
    RUN_TEST(test_select_sorts_steps);
    RUN_TEST(test_local_hours_across_october_dst);
    RUN_TEST(test_local_hours_across_march_dst_and_winter);
    RUN_TEST(test_temperature_rounding);
    RUN_TEST(test_compass_sectors);
    RUN_TEST(test_thunder_threshold);
    RUN_TEST(test_parameter_units);
    return UNITY_END();
}
