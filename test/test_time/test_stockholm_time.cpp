// Tests for timeutil: calendar math, the Stockholm DST rule (including the
// skipped and repeated hours) and ISO-8601 timestamp parsing.
#include <unity.h>

#include "timeutil/stockholm_time.h"

using namespace timeutil;

void setUp() {}
void tearDown() {}

static UtcSeconds utc(int y, int mo, int d, int h, int mi, int s = 0) {
    return utcFromCivil(CivilTime{y, mo, d, h, mi, s});
}

static void assertCivil(const CivilTime& c, int y, int mo, int d, int h, int mi, int s) {
    TEST_ASSERT_EQUAL(y, c.year);
    TEST_ASSERT_EQUAL(mo, c.month);
    TEST_ASSERT_EQUAL(d, c.day);
    TEST_ASSERT_EQUAL(h, c.hour);
    TEST_ASSERT_EQUAL(mi, c.minute);
    TEST_ASSERT_EQUAL(s, c.second);
}

static void test_epoch_and_known_instant() {
    TEST_ASSERT_EQUAL_INT64(0, utc(1970, 1, 1, 0, 0));
    // date -u -d 2026-12-05T12:16:11Z +%s
    TEST_ASSERT_EQUAL_INT64(1796472971, utc(2026, 12, 5, 12, 16, 11));
}

static void test_civil_round_trip_across_leap_day() {
    for (UtcSeconds t = utc(2028, 2, 27, 0, 0); t < utc(2028, 3, 2, 0, 0); t += 3 * 3600 + 17) {
        TEST_ASSERT_EQUAL_INT64(t, utcFromCivil(civilFromUtc(t)));
    }
    assertCivil(civilFromUtc(utc(2028, 2, 29, 23, 59, 59) + 1), 2028, 3, 1, 0, 0, 0);
}

static void test_summer_time_boundaries_2026() {
    // Last Sunday of March 2026 is the 29th, of October the 25th.
    TEST_ASSERT_FALSE(isStockholmSummerTime(utc(2026, 3, 29, 0, 59, 59)));
    TEST_ASSERT_TRUE(isStockholmSummerTime(utc(2026, 3, 29, 1, 0, 0)));
    TEST_ASSERT_TRUE(isStockholmSummerTime(utc(2026, 10, 25, 0, 59, 59)));
    TEST_ASSERT_FALSE(isStockholmSummerTime(utc(2026, 10, 25, 1, 0, 0)));
}

static void test_to_stockholm_winter_and_summer() {
    assertCivil(toStockholm(utc(2026, 12, 5, 12, 0)), 2026, 12, 5, 13, 0, 0);
    assertCivil(toStockholm(utc(2026, 7, 1, 12, 0)), 2026, 7, 1, 14, 0, 0);
    // New Year in Stockholm happens at 23:00 UTC.
    assertCivil(toStockholm(utc(2026, 12, 31, 23, 30)), 2027, 1, 1, 0, 30, 0);
}

static void test_to_stockholm_across_switches() {
    assertCivil(toStockholm(utc(2026, 3, 29, 0, 59)), 2026, 3, 29, 1, 59, 0);
    assertCivil(toStockholm(utc(2026, 3, 29, 1, 0)), 2026, 3, 29, 3, 0, 0);
    assertCivil(toStockholm(utc(2026, 10, 25, 0, 30)), 2026, 10, 25, 2, 30, 0);
    assertCivil(toStockholm(utc(2026, 10, 25, 1, 30)), 2026, 10, 25, 2, 30, 0);
}

static void test_from_stockholm_normal() {
    TEST_ASSERT_EQUAL_INT64(utc(2026, 12, 5, 12, 29, 23),
                            fromStockholm(CivilTime{2026, 12, 5, 13, 29, 23}));
    TEST_ASSERT_EQUAL_INT64(utc(2026, 7, 1, 6, 0), fromStockholm(CivilTime{2026, 7, 1, 8, 0, 0}));
}

static void test_from_stockholm_repeated_hour_picks_first() {
    TEST_ASSERT_EQUAL_INT64(utc(2026, 10, 25, 0, 30),
                            fromStockholm(CivilTime{2026, 10, 25, 2, 30, 0}));
    // 03:00 exists only once (winter time).
    TEST_ASSERT_EQUAL_INT64(utc(2026, 10, 25, 2, 0),
                            fromStockholm(CivilTime{2026, 10, 25, 3, 0, 0}));
}

static void test_from_stockholm_skipped_hour_is_standard_time() {
    TEST_ASSERT_EQUAL_INT64(utc(2026, 3, 29, 1, 30),
                            fromStockholm(CivilTime{2026, 3, 29, 2, 30, 0}));
    TEST_ASSERT_EQUAL_INT64(utc(2026, 3, 29, 1, 0),
                            fromStockholm(CivilTime{2026, 3, 29, 3, 0, 0}));
}

static void test_parse_local_without_offset() {
    auto t = parseTimestamp("2026-12-05T13:29:23");
    TEST_ASSERT_TRUE(t.has_value());
    TEST_ASSERT_EQUAL_INT64(utc(2026, 12, 5, 12, 29, 23), *t);
}

static void test_parse_utc_and_offsets() {
    TEST_ASSERT_EQUAL_INT64(utc(2026, 12, 5, 13, 0), *parseTimestamp("2026-12-05T13:00:00Z"));
    TEST_ASSERT_EQUAL_INT64(utc(2026, 12, 5, 11, 1, 14),
                            *parseTimestamp("2026-12-05T12:01:14.953+01:00"));
    TEST_ASSERT_EQUAL_INT64(utc(2026, 12, 5, 15, 30), *parseTimestamp("2026-12-05T12:30:00-03:00"));
}

static void test_parse_rejects_garbage() {
    TEST_ASSERT_FALSE(parseTimestamp(nullptr).has_value());
    TEST_ASSERT_FALSE(parseTimestamp("").has_value());
    TEST_ASSERT_FALSE(parseTimestamp("13:56").has_value());
    TEST_ASSERT_FALSE(parseTimestamp("2026-13-05T13:00:00").has_value());
    TEST_ASSERT_FALSE(parseTimestamp("2026-12-05 13:00:00").has_value());
    TEST_ASSERT_FALSE(parseTimestamp("2026-12-05T13:00:00Zjunk").has_value());
    TEST_ASSERT_FALSE(parseTimestamp("2026-12-05T13:00:00+0100").has_value());
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_epoch_and_known_instant);
    RUN_TEST(test_civil_round_trip_across_leap_day);
    RUN_TEST(test_summer_time_boundaries_2026);
    RUN_TEST(test_to_stockholm_winter_and_summer);
    RUN_TEST(test_to_stockholm_across_switches);
    RUN_TEST(test_from_stockholm_normal);
    RUN_TEST(test_from_stockholm_repeated_hour_picks_first);
    RUN_TEST(test_from_stockholm_skipped_hour_is_standard_time);
    RUN_TEST(test_parse_local_without_offset);
    RUN_TEST(test_parse_utc_and_offsets);
    RUN_TEST(test_parse_rejects_garbage);
    return UNITY_END();
}
