// Tests for the app cycle with fake hardware: Wi-Fi only around fetches,
// redraw only on change, partial vs. full refreshes, network failures keeping
// old data with an offline marker, first boot without a clock, request URLs.
#include <unity.h>

#include <string>

#include "../support/fixtures.h"
#include "app/app.h"
#include "app/urls.h"
#include "bus/departures_parser.h"
#include "config.h"
#include "ui/view_builder.h"
#include "weather/smhi_parser.h"

using app::Refresh;
using app::WakeEvent;
using timeutil::UtcSeconds;

namespace {

const UtcSeconds kT0 = *timeutil::parseTimestamp("2026-12-05T13:20:00");

struct FakeNetwork : app::INetwork {
    bool available = true;
    bool isConnected = false;
    int connects = 0;
    bool connect() override {
        ++connects;
        isConnected = available;
        return available;
    }
    void disconnect() override { isConnected = false; }
};

struct FakeClock : app::IClock {
    std::optional<UtcSeconds> time = kT0;
    std::optional<UtcSeconds> timeAfterSync = kT0;
    int syncs = 0;
    std::optional<UtcSeconds> now() override { return time; }
    // Like NTP: sets the clock if it was unset, otherwise keeps it running.
    bool sync() override {
        ++syncs;
        if (!time) {
            time = timeAfterSync;
        }
        return time.has_value();
    }
};

struct FakeData : app::IDataSource {
    FakeNetwork* network = nullptr;
    bool fail = false;
    int departureCalls = 0;
    int deviationCalls = 0;
    int forecastCalls = 0;
    std::vector<bus::Departure> departures =
        bus::parseDeparturesJson(readFixture("sl_departures_skalby_2026-12-05.json")).departures;
    std::vector<weather::HourlyForecast> forecast =
        weather::parseForecastJson(readFixture("smhi_snow1g_jarfalla_2026-12-05.json")).steps;

    void requireNetwork() { TEST_ASSERT_TRUE_MESSAGE(network->isConnected, "fetch while offline"); }
    std::optional<std::vector<bus::Departure>> fetchDepartures() override {
        requireNetwork();
        ++departureCalls;
        return fail ? std::nullopt : std::optional(departures);
    }
    std::optional<std::vector<bus::Deviation>> fetchDeviations() override {
        requireNetwork();
        ++deviationCalls;
        return fail ? std::nullopt : std::optional(std::vector<bus::Deviation>{});
    }
    std::optional<std::vector<weather::HourlyForecast>> fetchForecast() override {
        requireNetwork();
        ++forecastCalls;
        return fail ? std::nullopt : std::optional(forecast);
    }
};

struct FakeDisplay : app::IDisplay {
    int fulls = 0;
    int partials = 0;
    void showFull(const ui::Canvas&) override { ++fulls; }
    void showPartial(const ui::Canvas& previous, const ui::Canvas& next) override {
        TEST_ASSERT_FALSE_MESSAGE(previous == next, "partial refresh without a change");
        ++partials;
    }
};

struct Rig {
    FakeNetwork network;
    FakeClock clock;
    FakeData data;
    FakeDisplay display;
    app::App app{network, data, clock, display};
    app::AppState state;
    Rig() { data.network = &network; }
    app::CycleResult run(WakeEvent e) { return app.runCycle(state, e); }
};

}  // namespace

void setUp() {}
void tearDown() {}

static void test_power_on_fetches_bus_and_draws_full() {
    Rig r;
    const auto result = r.run(WakeEvent::powerOn());
    TEST_ASSERT_EQUAL(1, r.data.departureCalls);
    TEST_ASSERT_EQUAL(1, r.data.deviationCalls);
    TEST_ASSERT_EQUAL(0, r.data.forecastCalls);
    TEST_ASSERT_FALSE(r.network.isConnected);  // radio off again
    TEST_ASSERT_TRUE(result.refresh == Refresh::Full);
    TEST_ASSERT_EQUAL(config::timing::kBusRefreshSeconds, result.sleepSeconds);
    TEST_ASSERT_TRUE(r.state.shown->kind == ui::ScreenView::Kind::Bus);
    TEST_ASSERT_EQUAL(5, r.state.shown->bus.rows.size());
}

static void test_unchanged_screen_is_not_redrawn() {
    Rig r;
    // Some departures leave at hh:mm:00, so stay clear of minute boundaries.
    r.clock.time = kT0 + 10;
    r.run(WakeEvent::powerOn());
    r.clock.time = kT0 + 15;  // same minutes for every row, same data
    const auto result = r.run(WakeEvent::timer());
    TEST_ASSERT_TRUE(result.refresh == Refresh::None);
    TEST_ASSERT_EQUAL(1, r.display.fulls);
    TEST_ASSERT_EQUAL(0, r.display.partials);
}

static void test_changed_bus_screen_uses_partial_then_periodic_full() {
    Rig r;
    r.run(WakeEvent::powerOn());
    int partials = 0;
    int fulls = 0;
    // Minutes tick down every cycle, so every 60 s cycle changes the view.
    for (int i = 1; i <= config::refresh::kPartialRefreshesBeforeFull + 1; ++i) {
        r.clock.time = kT0 + 60 * i;
        r.state.scheduler.busSessionEnd = *r.clock.time + 600;  // stay in bus mode
        const auto result = r.run(WakeEvent::timer());
        partials += result.refresh == Refresh::Partial;
        fulls += result.refresh == Refresh::Full;
    }
    TEST_ASSERT_EQUAL(config::refresh::kPartialRefreshesBeforeFull, partials);
    TEST_ASSERT_EQUAL(1, fulls);
}

static void test_mode_switch_is_a_full_refresh() {
    Rig r;
    r.run(WakeEvent::powerOn());
    r.clock.time = kT0 + 10;
    const auto result = r.run(WakeEvent::pressed(app::Button::Exit));
    TEST_ASSERT_TRUE(result.refresh == Refresh::Full);
    TEST_ASSERT_TRUE(r.state.shown->kind == ui::ScreenView::Kind::Weather);
    TEST_ASSERT_EQUAL(1, r.data.forecastCalls);
}

static void test_network_failure_keeps_old_data_and_marks_offline() {
    Rig r;
    r.run(WakeEvent::powerOn());
    r.network.available = false;
    r.clock.time = kT0 + 60;
    r.run(WakeEvent::timer());
    const ui::BusView& view = r.state.shown->bus;
    TEST_ASSERT_TRUE(view.offline);
    TEST_ASSERT_EQUAL(5, view.rows.size());  // old departures still shown
    TEST_ASSERT_NOT_EQUAL(std::string::npos, view.status.find("Offline"));
    TEST_ASSERT_EQUAL(1, r.data.departureCalls);  // nothing fetched while offline

    // Back online: marker gone.
    r.network.available = true;
    r.clock.time = kT0 + 90;
    r.run(WakeEvent::timer());
    TEST_ASSERT_FALSE(r.state.shown->bus.offline);
}

static void test_api_failure_keeps_old_data_and_marks_offline() {
    Rig r;
    r.run(WakeEvent::powerOn());
    r.data.fail = true;
    r.clock.time = kT0 + 60;
    r.run(WakeEvent::timer());
    TEST_ASSERT_TRUE(r.state.shown->bus.offline);
    TEST_ASSERT_EQUAL(5, r.state.shown->bus.rows.size());
    TEST_ASSERT_EQUAL_INT64(kT0, *r.state.bus.fetchedAt);
}

static void test_weather_failure_shows_offline_weather() {
    Rig r;
    r.clock.time = *timeutil::parseTimestamp("2026-12-05T12:22:00Z");
    r.run(WakeEvent::powerOn());
    r.run(WakeEvent::pressed(app::Button::Exit));
    TEST_ASSERT_TRUE(r.state.shown->weather.hasData);
    r.data.fail = true;
    r.clock.time = *timeutil::parseTimestamp("2026-12-05T13:02:00Z");
    r.run(WakeEvent::timer());
    TEST_ASSERT_TRUE(r.state.shown->weather.offline);
    TEST_ASSERT_TRUE(r.state.shown->weather.hasData);  // last forecast still used
}

static void test_no_clock_without_wifi_shows_offline_and_retries() {
    Rig r;
    r.clock.time.reset();
    r.network.available = false;
    const auto result = r.run(WakeEvent::powerOn());
    TEST_ASSERT_EQUAL(config::timing::kNoClockRetrySeconds, result.sleepSeconds);
    TEST_ASSERT_TRUE(r.state.shown->bus.offline);
    TEST_ASSERT_TRUE(result.refresh == Refresh::Full);
    TEST_ASSERT_EQUAL(0, r.data.departureCalls);
}

static void test_first_boot_sets_clock_then_fetches_on_same_connection() {
    Rig r;
    r.clock.time.reset();
    r.run(WakeEvent::powerOn());
    TEST_ASSERT_EQUAL(1, r.network.connects);
    TEST_ASSERT_EQUAL(1, r.clock.syncs);
    TEST_ASSERT_EQUAL(1, r.data.departureCalls);
    TEST_ASSERT_FALSE(r.network.isConnected);
}

static void test_clock_resynced_only_occasionally() {
    Rig r;
    r.run(WakeEvent::powerOn());
    const int syncsAfterBoot = r.clock.syncs;
    r.clock.time = kT0 + 30;
    r.run(WakeEvent::timer());
    TEST_ASSERT_EQUAL(syncsAfterBoot, r.clock.syncs);
    r.clock.time = kT0 + config::timing::kTimeSyncIntervalSeconds;
    r.state.scheduler.busSessionEnd = *r.clock.time + 600;
    r.run(WakeEvent::timer());
    TEST_ASSERT_EQUAL(syncsAfterBoot + 1, r.clock.syncs);
}

static void test_weather_mode_without_fetch_stays_offline_radio() {
    Rig r;
    r.clock.time = *timeutil::parseTimestamp("2026-12-05T12:22:00Z");
    r.run(WakeEvent::powerOn());
    r.run(WakeEvent::pressed(app::Button::Exit));
    const int connects = r.network.connects;
    r.run(WakeEvent::pressed(app::Button::Menu));
    r.run(WakeEvent::pressed(app::Button::Exit));         // same hour: no weather fetch
    TEST_ASSERT_EQUAL(connects + 1, r.network.connects);  // only the bus fetch
}

static void test_message_then_bus_screen_is_full_refresh() {
    Rig r;
    r.app.showMessage(r.state, ui::buildProvisioningView());
    TEST_ASSERT_EQUAL(1, r.display.fulls);
    TEST_ASSERT_TRUE(r.state.shown->kind == ui::ScreenView::Kind::Message);
    r.state.scheduler.busSessionEnd = kT0 + 600;  // already in a bus session
    const auto result = r.run(WakeEvent::timer());
    TEST_ASSERT_TRUE(result.refresh == Refresh::Full);
    TEST_ASSERT_TRUE(r.state.shown->kind == ui::ScreenView::Kind::Bus);
}

static void test_urls() {
    TEST_ASSERT_EQUAL_STRING(
        "https://transport.integration.sl.se/v1/sites/5856/departures?transport=BUS&forecast=60",
        app::departuresUrl().c_str());
    TEST_ASSERT_EQUAL_STRING(
        "https://deviations.integration.sl.se/v1/messages?transport_mode=TRAIN",
        app::deviationsUrl().c_str());
    const std::string forecast = app::forecastUrl();
    TEST_ASSERT_EQUAL(0, forecast.find("https://opendata-download-metfcst.smhi.se/api/category/"
                                       "snow1g/version/1/geotype/point/lon/17.8300/lat/59.4200/"
                                       "data.json?timeseries=16&parameters=air_temperature,"));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_power_on_fetches_bus_and_draws_full);
    RUN_TEST(test_unchanged_screen_is_not_redrawn);
    RUN_TEST(test_changed_bus_screen_uses_partial_then_periodic_full);
    RUN_TEST(test_mode_switch_is_a_full_refresh);
    RUN_TEST(test_network_failure_keeps_old_data_and_marks_offline);
    RUN_TEST(test_api_failure_keeps_old_data_and_marks_offline);
    RUN_TEST(test_weather_failure_shows_offline_weather);
    RUN_TEST(test_no_clock_without_wifi_shows_offline_and_retries);
    RUN_TEST(test_first_boot_sets_clock_then_fetches_on_same_connection);
    RUN_TEST(test_clock_resynced_only_occasionally);
    RUN_TEST(test_weather_mode_without_fetch_stays_offline_radio);
    RUN_TEST(test_message_then_bus_screen_is_full_refresh);
    RUN_TEST(test_urls);
    return UNITY_END();
}
