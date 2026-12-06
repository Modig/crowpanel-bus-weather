// Tests for the deep-sleep state: round trips with real data, rejection of
// empty/old/corrupt blocks, worst-case size, UTF-8-safe shortening.
#include <unity.h>

#include <string>

#include "../support/fixtures.h"
#include "app/byte_codec.h"
#include "app/persistence.h"
#include "bus/departures_parser.h"
#include "config.h"
#include "ui/view_builder.h"
#include "weather/smhi_parser.h"

using app::AppState;
using app::loadState;
using app::PersistentState;
using app::saveState;

void setUp() {}
void tearDown() {}

namespace {

timeutil::UtcSeconds at(const char* iso) {
    return *timeutil::parseTimestamp(iso);
}

AppState realisticState() {
    AppState s;
    s.scheduler.mode = app::Mode::Bus;
    s.scheduler.busSessionEnd = at("2026-12-05T13:30:00");
    s.scheduler.lastDeviationFetch = at("2026-12-05T13:20:00");
    s.scheduler.consecutiveFailures = 2;
    s.scheduler.retryAt = at("2026-12-05T13:22:00");
    s.bus.departures =
        bus::parseDeparturesJson(readFixture("sl_departures_skalby_2026-12-05.json")).departures;
    bus::Deviation d;
    d.header = "Förseningar på grund av spårfel";
    d.importance = 7;
    d.publishFrom = at("2026-12-05T12:00:00Z");
    d.publishUpto = at("2026-12-05T14:00:00Z");
    d.lines = {"43", "43X"};
    d.stopAreas = {6051};
    s.bus.deviations = {d};
    s.bus.fetchedAt = at("2026-12-05T13:20:00");
    s.weather.steps =
        weather::parseForecastJson(readFixture("smhi_snow1g_jarfalla_2026-12-06.json")).steps;
    s.weather.steps[1].windGustMs.reset();  // a missing value must stay missing
    s.weather.fetchedAt = at("2026-12-06T11:11:06Z");
    s.weather.lastFetchFailed = true;
    s.refresh = {true, 4};
    s.shown = ui::ScreenView::of(ui::buildBusView(
        {s.bus.departures, s.bus.fetchedAt, false, d.header}, at("2026-12-05T13:21:00"), 5));
    s.lastTimeSync = at("2026-12-05T12:00:00Z");
    return s;
}

void assertSameDeparture(const bus::Departure& a, const bus::Departure& b) {
    TEST_ASSERT_EQUAL_STRING(a.line.c_str(), b.line.c_str());
    TEST_ASSERT_EQUAL_STRING(a.destination.c_str(), b.destination.c_str());
    TEST_ASSERT_EQUAL(a.directionCode, b.directionCode);
    TEST_ASSERT_EQUAL_INT64(a.time, b.time);
    TEST_ASSERT_EQUAL(a.isRealtime, b.isRealtime);
    TEST_ASSERT_EQUAL(a.isCancelled, b.isCancelled);
}

}  // namespace

static void test_round_trip_bus_state() {
    const AppState original = realisticState();
    PersistentState block{};
    TEST_ASSERT_TRUE(saveState(original, block));
    AppState loaded;
    TEST_ASSERT_TRUE(loadState(block, loaded));

    TEST_ASSERT_TRUE(loaded.scheduler.mode == app::Mode::Bus);
    TEST_ASSERT_EQUAL_INT64(original.scheduler.busSessionEnd, loaded.scheduler.busSessionEnd);
    TEST_ASSERT_EQUAL_INT64(*original.scheduler.lastDeviationFetch,
                            *loaded.scheduler.lastDeviationFetch);
    TEST_ASSERT_FALSE(loaded.scheduler.lastWeatherFetch.has_value());
    TEST_ASSERT_EQUAL(2, loaded.scheduler.consecutiveFailures);
    TEST_ASSERT_EQUAL_INT64(*original.scheduler.retryAt, *loaded.scheduler.retryAt);

    TEST_ASSERT_EQUAL(original.bus.departures.size(), loaded.bus.departures.size());
    for (std::size_t i = 0; i < loaded.bus.departures.size(); ++i) {
        assertSameDeparture(original.bus.departures[i], loaded.bus.departures[i]);
    }
    const bus::Deviation& d = loaded.bus.deviations.at(0);
    TEST_ASSERT_EQUAL_STRING("Förseningar på grund av spårfel", d.header.c_str());
    TEST_ASSERT_EQUAL(7, d.importance);
    TEST_ASSERT_EQUAL_STRING("43X", d.lines.at(1).c_str());
    TEST_ASSERT_EQUAL(6051, d.stopAreas.at(0));
    TEST_ASSERT_EQUAL_INT64(*original.bus.fetchedAt, *loaded.bus.fetchedAt);

    TEST_ASSERT_TRUE(loaded.refresh.hasPrevious);
    TEST_ASSERT_EQUAL(4, loaded.refresh.partialsSinceFull);
    TEST_ASSERT_TRUE(*loaded.shown == *original.shown);  // exact view, for partial refresh
    TEST_ASSERT_EQUAL_INT64(*original.lastTimeSync, *loaded.lastTimeSync);
}

static void test_round_trip_weather_state_and_view() {
    AppState original = realisticState();
    original.scheduler.mode = app::Mode::Weather;
    original.shown = ui::ScreenView::of(ui::buildWeatherView(
        {original.weather.steps, original.weather.fetchedAt, true}, at("2026-12-06T11:12:00Z")));
    PersistentState block{};
    TEST_ASSERT_TRUE(saveState(original, block));
    AppState loaded;
    TEST_ASSERT_TRUE(loadState(block, loaded));
    TEST_ASSERT_TRUE(loaded.scheduler.mode == app::Mode::Weather);
    TEST_ASSERT_TRUE(*loaded.shown == *original.shown);
    TEST_ASSERT_EQUAL(config::smhi::kTimeseriesCount, loaded.weather.steps.size());
    TEST_ASSERT_EQUAL(3, loaded.shown->weather.hours.size());
    const auto& a = original.weather.steps[0];
    const auto& b = loaded.weather.steps[0];
    TEST_ASSERT_EQUAL_INT64(a.time, b.time);
    TEST_ASSERT_EQUAL_FLOAT(*a.temperatureC, *b.temperatureC);
    TEST_ASSERT_EQUAL(*a.symbolCode, *b.symbolCode);
    TEST_ASSERT_FALSE(loaded.weather.steps[1].windGustMs.has_value());
    TEST_ASSERT_TRUE(loaded.weather.lastFetchFailed);
}

static void test_empty_block_is_rejected() {
    PersistentState block{};  // as after power-up: zeroed RTC memory
    AppState state = realisticState();
    TEST_ASSERT_FALSE(loadState(block, state));
    TEST_ASSERT_EQUAL(2, state.scheduler.consecutiveFailures);  // untouched
}

static void test_corrupt_or_foreign_blocks_are_rejected() {
    PersistentState block{};
    TEST_ASSERT_TRUE(saveState(realisticState(), block));
    AppState state;

    PersistentState flipped = block;
    flipped.data[10] ^= 0x01;
    TEST_ASSERT_FALSE(loadState(flipped, state));

    PersistentState otherVersion = block;
    otherVersion.version += 1;
    TEST_ASSERT_FALSE(loadState(otherVersion, state));

    PersistentState badSize = block;
    badSize.size = sizeof(block.data) + 1;
    TEST_ASSERT_FALSE(loadState(badSize, state));

    // Valid checksum over truncated data: the reader runs out and fails.
    PersistentState truncated = block;
    truncated.size = block.size / 2;
    truncated.checksum = app::crc32(truncated.data, truncated.size);
    TEST_ASSERT_FALSE(loadState(truncated, state));
}

static void test_worst_case_state_fits() {
    AppState s;
    const std::string longText(300, 'x');
    bus::Departure dep;
    dep.line = longText;
    dep.destination = longText;
    s.bus.departures.assign(50, dep);
    bus::Deviation dev;
    dev.header = longText;
    dev.lines.assign(20, longText);
    dev.stopAreas.assign(20, 1);
    s.bus.deviations.assign(20, dev);
    weather::HourlyForecast step;
    step.temperatureC = 1;
    step.windSpeedMs = 1;
    step.windGustMs = 1;
    step.windFromDegrees = 1;
    step.cloudOktas = 1;
    step.precipitationMm = 1;
    step.precipitationType = 1;
    step.thunderProbability = 1;
    step.symbolCode = 1;
    s.weather.steps.assign(50, step);
    ui::WeatherView wv;
    wv.title = wv.status = wv.temperature = longText;
    wv.details.assign(20, longText);
    wv.hours.assign(20, ui::HourView{longText, weather::WeatherIcon::Sun, longText, longText});
    s.shown = ui::ScreenView::of(wv);
    PersistentState block{};
    TEST_ASSERT_TRUE(saveState(s, block));

    ui::BusView bv;
    bv.title = bv.status = bv.disturbance = longText;
    bv.rows.assign(20, ui::DepartureRowView{longText, longText, longText});
    s.shown = ui::ScreenView::of(bv);
    TEST_ASSERT_TRUE(saveState(s, block));
    AppState loaded;
    TEST_ASSERT_TRUE(loadState(block, loaded));
    TEST_ASSERT_EQUAL(8, loaded.bus.departures.size());
    TEST_ASSERT_EQUAL(3, loaded.bus.deviations.size());
}

static void test_typical_state_uses_under_two_thirds_of_capacity() {
    PersistentState block{};
    TEST_ASSERT_TRUE(saveState(realisticState(), block));
    TEST_ASSERT_TRUE(block.size < app::kPackedStateCapacity * 2 / 3);
}

static void test_shortening_never_splits_utf8() {
    uint8_t buffer[64];
    app::ByteWriter w(buffer, sizeof(buffer));
    w.str("aåäö", 4);  // "a" + "å"(2) + first byte of "ä" -> must stop after "å"
    app::ByteReader r(buffer, w.size());
    TEST_ASSERT_EQUAL_STRING("aå", r.str().c_str());
}

static void test_reader_and_writer_bounds() {
    uint8_t buffer[4];
    app::ByteWriter w(buffer, sizeof(buffer));
    w.i32(7);
    TEST_ASSERT_TRUE(w.ok());
    w.u8(1);
    TEST_ASSERT_FALSE(w.ok());
    app::ByteReader r(buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(7, r.i32());
    TEST_ASSERT_EQUAL_INT64(0, r.i64());
    TEST_ASSERT_FALSE(r.ok());
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_round_trip_bus_state);
    RUN_TEST(test_round_trip_weather_state_and_view);
    RUN_TEST(test_empty_block_is_rejected);
    RUN_TEST(test_corrupt_or_foreign_blocks_are_rejected);
    RUN_TEST(test_worst_case_state_fits);
    RUN_TEST(test_typical_state_uses_under_two_thirds_of_capacity);
    RUN_TEST(test_shortening_never_splits_utf8);
    RUN_TEST(test_reader_and_writer_bounds);
    return UNITY_END();
}
