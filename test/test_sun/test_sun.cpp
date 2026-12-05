// Tests for the day/night calculation at Järfälla. Reference times (local)
// from published Stockholm sunrise/sunset tables; each check stays at least
// 20 minutes away from the event so formula precision doesn't matter.
#include <unity.h>

#include "config.h"
#include "weather/sun.h"

using timeutil::CivilTime;
using timeutil::fromStockholm;

void setUp() {}
void tearDown() {}

namespace {
bool nightAt(int y, int mo, int d, int h, int mi) {
    return weather::isNight(fromStockholm(CivilTime{y, mo, d, h, mi, 0}), config::smhi::kLatitude,
                            config::smhi::kLongitude);
}
}  // namespace

static void test_december_day() {
    // 2026-12-05: sunrise ~08:35, sunset ~14:50.
    TEST_ASSERT_TRUE(nightAt(2026, 12, 5, 8, 0));
    TEST_ASSERT_FALSE(nightAt(2026, 12, 5, 9, 15));
    TEST_ASSERT_FALSE(nightAt(2026, 12, 5, 12, 0));
    TEST_ASSERT_FALSE(nightAt(2026, 12, 5, 14, 20));
    TEST_ASSERT_TRUE(nightAt(2026, 12, 5, 15, 30));
    TEST_ASSERT_TRUE(nightAt(2026, 12, 5, 23, 0));
}

static void test_midsummer() {
    // 2026-06-21: sunrise ~03:30, sunset ~22:08.
    TEST_ASSERT_TRUE(nightAt(2026, 6, 21, 0, 30));
    TEST_ASSERT_FALSE(nightAt(2026, 6, 21, 4, 0));
    TEST_ASSERT_FALSE(nightAt(2026, 6, 21, 21, 40));
    TEST_ASSERT_TRUE(nightAt(2026, 6, 21, 22, 45));
}

static void test_noon_elevation_is_plausible() {
    // Max elevation at 59.4°N: ~54° at midsummer, ~7° at midwinter.
    const double summer = weather::solarElevationDegrees(
        fromStockholm(CivilTime{2026, 6, 21, 13, 10, 0}), 59.42, 17.83);
    const double winter = weather::solarElevationDegrees(
        fromStockholm(CivilTime{2026, 12, 21, 11, 50, 0}), 59.42, 17.83);
    TEST_ASSERT_FLOAT_WITHIN(1.5, 54.0, summer);
    TEST_ASSERT_FLOAT_WITHIN(1.5, 7.2, winter);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_december_day);
    RUN_TEST(test_midsummer);
    RUN_TEST(test_noon_elevation_is_plausible);
    return UNITY_END();
}
