// Tests for choosing the departure rows: one per line+direction, ordering,
// row limit, past/cancelled entries, rounding, "Nu", midnight and DST nights.
#include <unity.h>

#include "bus/departure_selection.h"
#include "config.h"

using bus::Departure;
using bus::DepartureRow;
using bus::selectDepartures;
using timeutil::CivilTime;
using timeutil::fromStockholm;
using timeutil::UtcSeconds;

void setUp() {}
void tearDown() {}

namespace {
constexpr std::size_t kManyRows = 10;
constexpr int kNow = config::sl::kNowThresholdSeconds;
constexpr bool kOnePerDirection = true;
constexpr bool kAllDepartures = false;
const UtcSeconds kT0 = fromStockholm(CivilTime{2026, 12, 5, 13, 0, 0});

Departure dep(const char* line, int direction, const char* dest, UtcSeconds time,
              bool cancelled = false) {
    Departure d;
    d.line = line;
    d.directionCode = direction;
    d.destination = dest;
    d.time = time;
    d.isCancelled = cancelled;
    return d;
}
}  // namespace

static void test_one_per_line_and_direction() {
    const std::vector<Departure> input = {
        dep("541", 2, "Jakobsbergs station", kT0 + 300),
        dep("541", 1, "Vällingby", kT0 + 360),
        dep("541", 2, "Jakobsbergs station", kT0 + 1200),
        dep("518", 1, "Kista", kT0 + 360),
        dep("518", 2, "Vällingby", kT0 + 480),
        dep("518", 1, "Kista", kT0 + 900),
    };
    const auto rows = selectDepartures(input, kT0, kManyRows, kNow, kOnePerDirection);
    TEST_ASSERT_EQUAL(4, rows.size());
    TEST_ASSERT_EQUAL_STRING("541", rows[0].line.c_str());
    TEST_ASSERT_EQUAL(5, rows[0].minutes);
    // Same time: tie broken by line, then destination.
    TEST_ASSERT_EQUAL_STRING("518", rows[1].line.c_str());
    TEST_ASSERT_EQUAL_STRING("541", rows[2].line.c_str());
    TEST_ASSERT_EQUAL_STRING("Vällingby", rows[3].destination.c_str());
    TEST_ASSERT_EQUAL(8, rows[3].minutes);
}

static void test_all_departures_mode_shows_next_buses_of_any_line() {
    const std::vector<Departure> input = {
        dep("541", 2, "Jakobsbergs station", kT0 + 1200),
        dep("541", 1, "Vällingby", kT0 + 360),
        dep("541", 2, "Jakobsbergs station", kT0 + 300),
        dep("541", 1, "Vällingby", kT0 + 1260),
        dep("541", 2, "Jakobsbergs station", kT0 - 30),  // already gone
        dep("541", 1, "Vällingby", kT0 + 2100),
        dep("541", 2, "Jakobsbergs station", kT0 + 2400),
    };
    const auto rows = selectDepartures(input, kT0, 5, kNow, kAllDepartures);
    TEST_ASSERT_EQUAL(5, rows.size());
    const int expectedMinutes[] = {5, 6, 20, 21, 35};
    const char* expectedDest[] = {"Jakobsbergs station", "Vällingby", "Jakobsbergs station",
                                  "Vällingby", "Vällingby"};
    for (int i = 0; i < 5; ++i) {
        TEST_ASSERT_EQUAL(expectedMinutes[i], rows[i].minutes);
        TEST_ASSERT_EQUAL_STRING(expectedDest[i], rows[i].destination.c_str());
    }
}

static void test_all_departures_mode_still_drops_cancelled() {
    const std::vector<Departure> input = {
        dep("541", 1, "Vällingby", kT0 + 300, true),
        dep("541", 1, "Vällingby", kT0 + 900),
    };
    const auto rows = selectDepartures(input, kT0, 5, kNow, kAllDepartures);
    TEST_ASSERT_EQUAL(1, rows.size());
    TEST_ASSERT_EQUAL(15, rows[0].minutes);
}

static void test_earliest_kept_even_if_listed_later() {
    const std::vector<Departure> input = {
        dep("541", 1, "Vällingby", kT0 + 900),
        dep("541", 1, "Vällingby", kT0 + 120),
    };
    const auto rows = selectDepartures(input, kT0, kManyRows, kNow, kOnePerDirection);
    TEST_ASSERT_EQUAL(1, rows.size());
    TEST_ASSERT_EQUAL(2, rows[0].minutes);
}

static void test_missing_direction_uses_destination() {
    const std::vector<Departure> input = {
        dep("541", 0, "Vällingby", kT0 + 60),
        dep("541", 0, "Jakobsbergs station", kT0 + 120),
        dep("541", 0, "Vällingby", kT0 + 600),
    };
    TEST_ASSERT_EQUAL(2, selectDepartures(input, kT0, kManyRows, kNow, kOnePerDirection).size());
}

static void test_row_limit() {
    std::vector<Departure> input;
    for (int i = 0; i < 8; ++i) {
        input.push_back(dep(std::to_string(500 + i).c_str(), 1, "X", kT0 + 60 * (8 - i)));
    }
    const auto rows = selectDepartures(input, kT0, 5, kNow, kOnePerDirection);
    TEST_ASSERT_EQUAL(5, rows.size());
    TEST_ASSERT_EQUAL_STRING("507", rows[0].line.c_str());  // soonest first
    TEST_ASSERT_EQUAL(0, selectDepartures(input, kT0, 0, kNow, kOnePerDirection).size());
}

static void test_past_and_cancelled_dropped_next_one_shown() {
    const std::vector<Departure> input = {
        dep("541", 1, "Vällingby", kT0 - 1),
        dep("541", 1, "Vällingby", kT0 + 300, true),
        dep("541", 1, "Vällingby", kT0 + 900),
    };
    const auto rows = selectDepartures(input, kT0, kManyRows, kNow, kOnePerDirection);
    TEST_ASSERT_EQUAL(1, rows.size());
    TEST_ASSERT_EQUAL(15, rows[0].minutes);
}

static void test_minutes_round_down_and_now_threshold() {
    const std::vector<Departure> input = {
        dep("1", 1, "A", kT0 + 0),    // leaving this second
        dep("2", 1, "B", kT0 + 59),   // 59 s -> Nu
        dep("3", 1, "C", kT0 + 60),   // exactly 1 min
        dep("4", 1, "D", kT0 + 179),  // 2 min 59 s -> 2
    };
    const auto rows = selectDepartures(input, kT0, kManyRows, kNow, kOnePerDirection);
    TEST_ASSERT_EQUAL(4, rows.size());
    TEST_ASSERT_TRUE(rows[0].isNow);
    TEST_ASSERT_TRUE(rows[1].isNow);
    TEST_ASSERT_EQUAL(0, rows[1].minutes);
    TEST_ASSERT_FALSE(rows[2].isNow);
    TEST_ASSERT_EQUAL(1, rows[2].minutes);
    TEST_ASSERT_EQUAL(2, rows[3].minutes);
}

static void test_recomputed_from_stored_times_as_time_passes() {
    const std::vector<Departure> input = {dep("541", 1, "Vällingby", kT0 + 600)};
    TEST_ASSERT_EQUAL(10,
                      selectDepartures(input, kT0, kManyRows, kNow, kOnePerDirection)[0].minutes);
    TEST_ASSERT_EQUAL(
        4, selectDepartures(input, kT0 + 330, kManyRows, kNow, kOnePerDirection)[0].minutes);
    TEST_ASSERT_EQUAL(0,
                      selectDepartures(input, kT0 + 601, kManyRows, kNow, kOnePerDirection).size());
}

static void test_crossing_midnight() {
    const UtcSeconds now = fromStockholm(CivilTime{2026, 12, 5, 23, 58, 0});
    const auto departureTime = *timeutil::parseTimestamp("2026-12-06T00:05:00");
    const auto rows = selectDepartures({dep("541", 1, "Vällingby", departureTime)}, now, kManyRows,
                                       kNow, kOnePerDirection);
    TEST_ASSERT_EQUAL(7, rows[0].minutes);
}

static void test_dst_nights() {
    // Spring forward 2026-03-29: 01:55 CET -> 03:05 CEST is 10 minutes.
    UtcSeconds now = fromStockholm(CivilTime{2026, 3, 29, 1, 55, 0});
    auto t = *timeutil::parseTimestamp("2026-03-29T03:05:00");
    TEST_ASSERT_EQUAL(
        10,
        selectDepartures({dep("1", 1, "A", t)}, now, kManyRows, kNow, kOnePerDirection)[0].minutes);

    // Fall back 2026-10-25: 01:55 CEST -> first 02:10 (CEST) is 15 minutes.
    now = fromStockholm(CivilTime{2026, 10, 25, 1, 55, 0});
    t = *timeutil::parseTimestamp("2026-10-25T02:10:00");
    TEST_ASSERT_EQUAL(
        15,
        selectDepartures({dep("1", 1, "A", t)}, now, kManyRows, kNow, kOnePerDirection)[0].minutes);
    // 03:00 winter time is 2 h 05 min after 01:55 summer time.
    t = *timeutil::parseTimestamp("2026-10-25T03:00:00");
    TEST_ASSERT_EQUAL(
        125,
        selectDepartures({dep("1", 1, "A", t)}, now, kManyRows, kNow, kOnePerDirection)[0].minutes);
}

static void test_staleness() {
    const int limit = config::sl::kBusDataStaleAfterSeconds;
    TEST_ASSERT_FALSE(bus::isBusDataStale(kT0, kT0 + limit, limit));
    TEST_ASSERT_TRUE(bus::isBusDataStale(kT0, kT0 + limit + 1, limit));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_one_per_line_and_direction);
    RUN_TEST(test_all_departures_mode_shows_next_buses_of_any_line);
    RUN_TEST(test_all_departures_mode_still_drops_cancelled);
    RUN_TEST(test_earliest_kept_even_if_listed_later);
    RUN_TEST(test_missing_direction_uses_destination);
    RUN_TEST(test_row_limit);
    RUN_TEST(test_past_and_cancelled_dropped_next_one_shown);
    RUN_TEST(test_minutes_round_down_and_now_threshold);
    RUN_TEST(test_recomputed_from_stored_times_as_time_passes);
    RUN_TEST(test_crossing_midnight);
    RUN_TEST(test_dst_nights);
    RUN_TEST(test_staleness);
    return UNITY_END();
}
