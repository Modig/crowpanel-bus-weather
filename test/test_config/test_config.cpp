// Sanity checks on config.h: catches edits that would make the schedule
// nonsensical (e.g. a refresh interval longer than the session it belongs to).
#include <unity.h>

#include "config.h"

void setUp() {}
void tearDown() {}

static void test_bus_refresh_fits_in_session() {
    TEST_ASSERT_TRUE(config::timing::kBusRefreshSeconds > 0);
    TEST_ASSERT_TRUE(config::timing::kBusRefreshSeconds < config::timing::kBusSessionSeconds);
}

static void test_buttons_are_rtc_capable() {
    // ESP32-S3 can only wake from deep sleep on GPIO0–21.
    const int buttons[] = {config::pins::kButtonExit, config::pins::kButtonMenu,
                           config::pins::kRotaryUp, config::pins::kRotaryDown,
                           config::pins::kRotaryPress};
    for (int pin : buttons) {
        TEST_ASSERT_TRUE(pin >= 0 && pin <= 21);
    }
}

static void test_forecast_fetch_covers_strip() {
    int previous = 0;
    for (int offset : config::smhi::kStripOffsetsHours) {
        TEST_ASSERT_TRUE(offset > previous);  // strip reads left to right in time
        previous = offset;
    }
    // Current hour + last offset, + SMHI's leading past hour, + one spare.
    TEST_ASSERT_TRUE(config::smhi::kTimeseriesCount >= previous + 3);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_bus_refresh_fits_in_session);
    RUN_TEST(test_buttons_are_rtc_capable);
    RUN_TEST(test_forecast_fetch_covers_strip);
    return UNITY_END();
}
