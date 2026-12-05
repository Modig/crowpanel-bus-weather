// Tests for the SL departures parser: the real response saved in M2 plus
// hand-made edge cases (missing fields, cancellations, Swedish characters).
#include <unity.h>

#include <string>

#include "../support/fixtures.h"
#include "bus/departures_parser.h"

using bus::Departure;
using bus::parseDeparturesJson;
using timeutil::CivilTime;
using timeutil::fromStockholm;

void setUp() {}
void tearDown() {}

static timeutil::UtcSeconds local(int h, int m, int s) {
    return fromStockholm(CivilTime{2026, 12, 5, h, m, s});
}

static void test_real_response() {
    const auto result = parseDeparturesJson(readFixture("sl_departures_skalby_2026-12-05.json"));
    TEST_ASSERT_TRUE(result.ok);
    TEST_ASSERT_EQUAL(6, result.departures.size());
    TEST_ASSERT_EQUAL(0, result.skipped);

    const Departure& first = result.departures[0];
    TEST_ASSERT_EQUAL_STRING("541", first.line.c_str());
    TEST_ASSERT_EQUAL(2, first.directionCode);
    TEST_ASSERT_EQUAL_STRING("Jakobsbergs station", first.destination.c_str());
    TEST_ASSERT_TRUE(first.isRealtime);
    TEST_ASSERT_FALSE(first.isCancelled);
    // expected (13:29:23) wins over scheduled (13:29:48)
    TEST_ASSERT_EQUAL_INT64(local(13, 29, 23), first.time);

    TEST_ASSERT_EQUAL_STRING("Vällingby", result.departures[1].destination.c_str());
    TEST_ASSERT_EQUAL(1, result.departures[1].directionCode);
}

static void test_empty_list() {
    const auto result = parseDeparturesJson(std::string(R"({"departures": [], "x": 1})"));
    TEST_ASSERT_TRUE(result.ok);
    TEST_ASSERT_EQUAL(0, result.departures.size());
}

static void test_missing_departures_array_is_error() {
    TEST_ASSERT_FALSE(parseDeparturesJson(std::string(R"({"message": "error"})")).ok);
    TEST_ASSERT_FALSE(parseDeparturesJson(std::string(R"({"departures": {}})")).ok);
}

static void test_invalid_json_is_error() {
    TEST_ASSERT_FALSE(parseDeparturesJson(std::string(R"({"departures": [)")).ok);
    TEST_ASSERT_FALSE(parseDeparturesJson(std::string("")).ok);
}

static void test_edge_cases() {
    const auto result = parseDeparturesJson(readFixture("sl_departures_edge_cases.json"));
    TEST_ASSERT_TRUE(result.ok);
    // Skipped: missing line, missing destination, no times, unparsable time.
    TEST_ASSERT_EQUAL(4, result.skipped);
    TEST_ASSERT_EQUAL(4, result.departures.size());

    // Missing `expected` falls back to `scheduled`; unknown fields are ignored.
    const Departure& noExpected = result.departures[0];
    TEST_ASSERT_FALSE(noExpected.isRealtime);
    TEST_ASSERT_EQUAL_INT64(local(13, 26, 0), noExpected.time);

    // Cancelled via state and journey.state.
    TEST_ASSERT_TRUE(result.departures[1].isCancelled);

    // Swedish characters survive as UTF-8.
    TEST_ASSERT_EQUAL_STRING("Hägersten via Älvsjö, Östberga",
                             result.departures[2].destination.c_str());
    TEST_ASSERT_FALSE(result.departures[2].isCancelled);

    // Missing direction_code becomes 0; ATSTOP is still a departure.
    const Departure& atStop = result.departures[3];
    TEST_ASSERT_EQUAL(0, atStop.directionCode);
    TEST_ASSERT_FALSE(atStop.isCancelled);
}

static void test_filter_drops_unused_fields() {
    JsonDocument doc;
    deserializeJson(doc, readFixture("sl_departures_skalby_2026-12-05.json"),
                    DeserializationOption::Filter(bus::departuresFilter()));
    TEST_ASSERT_TRUE(doc["departures"][0]["stop_area"].isNull());
    TEST_ASSERT_TRUE(doc["departures"][0]["display"].isNull());
    TEST_ASSERT_TRUE(doc["stop_deviations"].isNull());
    TEST_ASSERT_FALSE(doc["departures"][0]["destination"].isNull());
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_real_response);
    RUN_TEST(test_empty_list);
    RUN_TEST(test_missing_departures_array_is_error);
    RUN_TEST(test_invalid_json_is_error);
    RUN_TEST(test_edge_cases);
    RUN_TEST(test_filter_drops_unused_fields);
    return UNITY_END();
}
