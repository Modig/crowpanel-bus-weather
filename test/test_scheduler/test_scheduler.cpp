// Tests for the scheduler state machine: start-up, the 30 s bus cadence, the
// switch to weather after 10 minutes, every input of the controls table in
// both modes, hourly weather wakes and fetch decisions.
#include <unity.h>

#include "app/scheduler.h"
#include "config.h"

using app::Button;
using app::Mode;
using app::Plan;
using app::planCycle;
using app::SchedulerState;
using app::WakeEvent;
using timeutil::UtcSeconds;

void setUp() {}
void tearDown() {}

namespace {
namespace timing = config::timing;
// 2026-12-05 13:20:10 local (12:20:10Z).
const UtcSeconds kT0 = *timeutil::parseTimestamp("2026-12-05T12:20:10Z");

SchedulerState inBusMode(UtcSeconds startedAt) {
    SchedulerState s;
    planCycle(s, WakeEvent::powerOn(), startedAt);
    return s;
}

SchedulerState inWeatherMode(UtcSeconds at) {
    SchedulerState s = inBusMode(at - timing::kBusSessionSeconds);
    planCycle(s, WakeEvent::timer(), at);
    TEST_ASSERT_TRUE(s.mode == Mode::Weather);
    return s;
}

const Button kAllButtons[] = {Button::Exit, Button::Menu, Button::Up, Button::Down, Button::Press};
}  // namespace

static void test_power_on_starts_bus_mode() {
    SchedulerState s;
    s.mode = Mode::Weather;  // whatever was there before
    const Plan p = planCycle(s, WakeEvent::powerOn(), kT0);
    TEST_ASSERT_TRUE(p.mode == Mode::Bus);
    TEST_ASSERT_TRUE(p.modeChanged);  // forces a full refresh
    TEST_ASSERT_TRUE(p.fetchBus);
    TEST_ASSERT_TRUE(p.fetchDeviations);
    TEST_ASSERT_FALSE(p.fetchWeather);
    TEST_ASSERT_EQUAL_INT64(kT0 + timing::kBusSessionSeconds, s.busSessionEnd);
    TEST_ASSERT_EQUAL_INT64(kT0 + timing::kBusRefreshSeconds, p.nextWake);
}

static void test_bus_refreshes_every_30_seconds_then_weather() {
    SchedulerState s = inBusMode(kT0);  // the power-on cycle is bus cycle 1
    UtcSeconds now = kT0 + timing::kBusRefreshSeconds;
    int busCycles = 1;
    for (;;) {
        Plan p = planCycle(s, WakeEvent::timer(), now);
        if (p.mode == Mode::Weather) {
            TEST_ASSERT_TRUE(p.modeChanged);
            break;
        }
        TEST_ASSERT_TRUE(p.fetchBus);
        TEST_ASSERT_FALSE(p.modeChanged);
        TEST_ASSERT_TRUE(p.nextWake - now <= timing::kBusRefreshSeconds);
        now = p.nextWake;
        ++busCycles;
    }
    TEST_ASSERT_EQUAL_INT64(kT0 + timing::kBusSessionSeconds, now);
    TEST_ASSERT_EQUAL(timing::kBusSessionSeconds / timing::kBusRefreshSeconds, busCycles);
}

static void test_last_bus_wake_lands_exactly_on_session_end() {
    SchedulerState s = inBusMode(kT0);
    const Plan p = planCycle(s, WakeEvent::timer(), kT0 + timing::kBusSessionSeconds - 10);
    TEST_ASSERT_EQUAL_INT64(kT0 + timing::kBusSessionSeconds, p.nextWake);
}

static void test_deviations_every_five_minutes_in_bus_mode() {
    SchedulerState s;
    Plan p = planCycle(s, WakeEvent::powerOn(), kT0);
    app::recordFetches(s, p, kT0, {});
    p = planCycle(s, WakeEvent::timer(), kT0 + 30);
    TEST_ASSERT_FALSE(p.fetchDeviations);
    p = planCycle(s, WakeEvent::timer(), kT0 + timing::kDeviationRefreshSeconds);
    TEST_ASSERT_TRUE(p.fetchDeviations);
}

static void test_bus_mode_menu_and_press_restart_session() {
    for (Button b : {Button::Menu, Button::Press}) {
        SchedulerState s = inBusMode(kT0);
        const UtcSeconds later = kT0 + 7 * 60;
        const Plan p = planCycle(s, WakeEvent::pressed(b), later);
        TEST_ASSERT_TRUE(p.mode == Mode::Bus);
        TEST_ASSERT_FALSE(p.modeChanged);
        TEST_ASSERT_TRUE(p.fetchBus);
        TEST_ASSERT_EQUAL_INT64(later + timing::kBusSessionSeconds, s.busSessionEnd);
    }
}

static void test_bus_mode_exit_up_down_switch_to_weather() {
    for (Button b : {Button::Exit, Button::Up, Button::Down}) {
        SchedulerState s = inBusMode(kT0);
        const Plan p = planCycle(s, WakeEvent::pressed(b), kT0 + 60);
        TEST_ASSERT_TRUE(p.mode == Mode::Weather);
        TEST_ASSERT_TRUE(p.modeChanged);
        TEST_ASSERT_FALSE(p.fetchBus);
        TEST_ASSERT_TRUE(p.fetchWeather);  // never fetched yet
    }
}

static void test_weather_mode_any_button_starts_bus_session() {
    for (Button b : kAllButtons) {
        const UtcSeconds now = kT0 + 3 * 3600;
        SchedulerState s = inWeatherMode(now - 60);
        const Plan p = planCycle(s, WakeEvent::pressed(b), now);
        TEST_ASSERT_TRUE(p.mode == Mode::Bus);
        TEST_ASSERT_TRUE(p.modeChanged);
        TEST_ASSERT_TRUE(p.fetchBus);
        TEST_ASSERT_EQUAL_INT64(now + timing::kBusSessionSeconds, s.busSessionEnd);
        TEST_ASSERT_EQUAL_INT64(now + timing::kBusRefreshSeconds, p.nextWake);
    }
}

static void test_weather_wakes_just_after_each_hour() {
    SchedulerState s = inWeatherMode(kT0);  // 12:20:10Z
    Plan p = planCycle(s, WakeEvent::timer(), kT0);
    const UtcSeconds expected =
        *timeutil::parseTimestamp("2026-12-05T13:00:00Z") + timing::kWeatherFetchOffsetSeconds;
    TEST_ASSERT_EQUAL_INT64(expected, p.nextWake);
    p = planCycle(s, WakeEvent::timer(), expected);
    TEST_ASSERT_TRUE(p.mode == Mode::Weather);
    TEST_ASSERT_EQUAL_INT64(expected + 3600, p.nextWake);
}

static void test_weather_fetched_once_per_clock_hour() {
    SchedulerState s = inWeatherMode(kT0);
    Plan p = planCycle(s, WakeEvent::timer(), kT0);
    TEST_ASSERT_TRUE(p.fetchWeather);
    app::recordFetches(s, p, kT0, {});

    // Back to weather later in the same hour: the stored forecast is reused.
    planCycle(s, WakeEvent::pressed(Button::Menu), kT0 + 60);
    p = planCycle(s, WakeEvent::pressed(Button::Exit), kT0 + 120);
    TEST_ASSERT_TRUE(p.mode == Mode::Weather);
    TEST_ASSERT_FALSE(p.fetchWeather);

    // The next hour needs a new forecast.
    p = planCycle(s, WakeEvent::timer(), *timeutil::parseTimestamp("2026-12-05T13:02:00Z"));
    TEST_ASSERT_TRUE(p.fetchWeather);
}

static void test_weather_mode_has_no_bus_fetches() {
    SchedulerState s = inWeatherMode(kT0);
    const Plan p = planCycle(s, WakeEvent::timer(), kT0 + 3600);
    TEST_ASSERT_FALSE(p.fetchBus);
    TEST_ASSERT_FALSE(p.fetchDeviations);
    TEST_ASSERT_FALSE(p.modeChanged);
}

static void test_failed_weather_retried_after_backoff_not_before() {
    SchedulerState s = inWeatherMode(kT0);
    Plan p = planCycle(s, WakeEvent::timer(), kT0);
    app::FetchOutcome failed;
    failed.weather = false;
    app::recordFetches(s, p, kT0, failed);
    TEST_ASSERT_EQUAL(1, s.consecutiveFailures);

    // The next wake is the retry, well before the next full hour.
    p = planCycle(s, WakeEvent::timer(), kT0 + 10);
    TEST_ASSERT_FALSE(p.fetchWeather);
    TEST_ASSERT_EQUAL_INT64(kT0 + app::retryDelaySeconds(1), p.nextWake);

    p = planCycle(s, WakeEvent::timer(), p.nextWake);
    TEST_ASSERT_TRUE(p.fetchWeather);
    app::recordFetches(s, p, kT0 + app::retryDelaySeconds(1), {});
    TEST_ASSERT_EQUAL(0, s.consecutiveFailures);
    TEST_ASSERT_FALSE(s.retryAt.has_value());
}

static void test_backoff_grows_and_caps() {
    const int steps =
        sizeof(timing::kRetryBackoffSeconds) / sizeof(timing::kRetryBackoffSeconds[0]);
    for (int i = 1; i <= steps; ++i) {
        TEST_ASSERT_EQUAL(timing::kRetryBackoffSeconds[i - 1], app::retryDelaySeconds(i));
        if (i > 1) {
            TEST_ASSERT_TRUE(app::retryDelaySeconds(i) > app::retryDelaySeconds(i - 1));
        }
    }
    TEST_ASSERT_EQUAL(timing::kRetryBackoffSeconds[steps - 1], app::retryDelaySeconds(steps + 5));
}

static void test_bus_mode_keeps_waking_but_skips_fetch_during_backoff() {
    SchedulerState s = inBusMode(kT0);
    app::FetchOutcome failed;
    failed.bus = false;
    UtcSeconds now = kT0;
    // Three failures in a row: 30 s, 60 s, 120 s backoff.
    for (int i = 0; i < 3; ++i) {
        Plan p = planCycle(s, WakeEvent::timer(), now);
        if (p.fetchBus) {
            app::recordFetches(s, p, now, failed);
        }
        now = s.retryAt.value_or(now + timing::kBusRefreshSeconds);
    }
    TEST_ASSERT_EQUAL(3, s.consecutiveFailures);
    const UtcSeconds retry = *s.retryAt;
    // Wakes every 30 s still happen (the countdown updates) but don't fetch.
    Plan p = planCycle(s, WakeEvent::timer(), retry - 60);
    TEST_ASSERT_TRUE(p.mode == Mode::Bus);
    TEST_ASSERT_FALSE(p.fetchBus);
    TEST_ASSERT_FALSE(p.needsNetwork());
    TEST_ASSERT_EQUAL_INT64(retry - 60 + timing::kBusRefreshSeconds, p.nextWake);
    TEST_ASSERT_TRUE(planCycle(s, WakeEvent::timer(), retry).fetchBus);
}

static void test_button_press_retries_despite_backoff() {
    SchedulerState s = inBusMode(kT0);
    Plan p = planCycle(s, WakeEvent::timer(), kT0);
    app::FetchOutcome failed;
    failed.bus = false;
    app::recordFetches(s, p, kT0, failed);
    TEST_ASSERT_FALSE(planCycle(s, WakeEvent::timer(), kT0 + 5).fetchBus);
    TEST_ASSERT_TRUE(planCycle(s, WakeEvent::pressed(Button::Menu), kT0 + 6).fetchBus);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_power_on_starts_bus_mode);
    RUN_TEST(test_bus_refreshes_every_30_seconds_then_weather);
    RUN_TEST(test_last_bus_wake_lands_exactly_on_session_end);
    RUN_TEST(test_deviations_every_five_minutes_in_bus_mode);
    RUN_TEST(test_bus_mode_menu_and_press_restart_session);
    RUN_TEST(test_bus_mode_exit_up_down_switch_to_weather);
    RUN_TEST(test_weather_mode_any_button_starts_bus_session);
    RUN_TEST(test_weather_wakes_just_after_each_hour);
    RUN_TEST(test_weather_fetched_once_per_clock_hour);
    RUN_TEST(test_weather_mode_has_no_bus_fetches);
    RUN_TEST(test_failed_weather_retried_after_backoff_not_before);
    RUN_TEST(test_backoff_grows_and_caps);
    RUN_TEST(test_bus_mode_keeps_waking_but_skips_fetch_during_backoff);
    RUN_TEST(test_button_press_retries_despite_backoff);
    return UNITY_END();
}
