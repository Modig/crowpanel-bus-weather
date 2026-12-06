// Tests for canvas primitives, the bus table layout (row count, column
// alignment), formatting helpers and the view builders.
#include <unity.h>

#include <algorithm>

#include "../support/fixtures.h"
#include "../support/pbm.h"
#include "config.h"
#include "ui/fonts/fonts.h"
#include "ui/format.h"
#include "ui/screens/screens.h"
#include "ui/view_builder.h"
#include "weather/smhi_parser.h"

using timeutil::UtcSeconds;

void setUp() {}
void tearDown() {}

namespace {
UtcSeconds at(const char* iso) {
    return *timeutil::parseTimestamp(iso);
}

int blackPixels(const ui::Canvas& c) {
    int n = 0;
    for (int y = 0; y < c.height(); ++y) {
        for (int x = 0; x < c.width(); ++x) {
            n += c.pixel(x, y) == ui::Color::Black;
        }
    }
    return n;
}

bus::Departure dep(const char* line, int dir, const char* dest, UtcSeconds t) {
    bus::Departure d;
    d.line = line;
    d.directionCode = dir;
    d.destination = dest;
    d.time = t;
    return d;
}
}  // namespace

// --- canvas -------------------------------------------------------------

static void test_canvas_pixels_and_clipping() {
    ui::Canvas c(10, 3);
    TEST_ASSERT_EQUAL(2, c.bytesPerRow());
    c.setPixel(0, 0, ui::Color::Black);
    c.setPixel(9, 2, ui::Color::Black);
    c.setPixel(-1, 0, ui::Color::Black);
    c.setPixel(10, 0, ui::Color::Black);
    TEST_ASSERT_EQUAL(0x80, c.buffer()[0]);  // MSB = leftmost pixel
    TEST_ASSERT_EQUAL(0x40, c.buffer()[5]);  // x = 9 -> second byte, bit 6
    TEST_ASSERT_EQUAL(2, blackPixels(c));
    TEST_ASSERT_TRUE(c.pixel(-5, -5) == ui::Color::White);
}

static void test_canvas_shapes() {
    ui::Canvas c(50, 50);
    c.fillRect(0, 0, 10, 5, ui::Color::Black);
    TEST_ASSERT_EQUAL(50, blackPixels(c));
    c.clear();
    c.fillCircle(25, 25, 10, ui::Color::Black);
    const int disc = blackPixels(c);
    TEST_ASSERT_INT_WITHIN(20, 346, disc);  // ~ pi * 10.5^2
    c.fillCircle(25, 25, 7, ui::Color::White);
    TEST_ASSERT_TRUE(blackPixels(c) < disc);
    c.clear();
    c.fillPolygon({{10, 10}, {30, 10}, {30, 30}, {10, 30}}, ui::Color::Black);
    TEST_ASSERT_EQUAL(400, blackPixels(c));
    c.clear();
    c.lowerArc(25, 25, 10, 2, 3, ui::Color::Black);
    for (int y = 0; y < 28; ++y) {
        for (int x = 0; x < 50; ++x) {
            TEST_ASSERT_TRUE(c.pixel(x, y) == ui::Color::White);
        }
    }
    TEST_ASSERT_TRUE(blackPixels(c) > 0);
}

// --- layout ---------------------------------------------------------------

static void test_bus_rows_fit_between_header_and_footer() {
    const ui::BusLayout l = ui::busLayout(config::display::kWidth, config::display::kHeight);
    TEST_ASSERT_EQUAL(5, l.rows);
    TEST_ASSERT_EQUAL(5u, ui::busRowCapacity());
    TEST_ASSERT_TRUE(l.rows * l.rowPitch <= l.bodyBottom - l.bodyTop);
    TEST_ASSERT_TRUE(l.rows >= ui::kMinRows && l.rows <= ui::kMaxRows);
    // A taller panel would fit more, but never more than the maximum.
    TEST_ASSERT_EQUAL(ui::kMaxRows, ui::busLayout(792, 600).rows);
    TEST_ASSERT_EQUAL(ui::kMinRows, ui::busLayout(792, 100).rows);
}

static void test_bus_columns_do_not_overlap() {
    const ui::BusLayout l = ui::busLayout(config::display::kWidth, config::display::kHeight);
    const ui::Font& f = ui::fonts::kDepartureRow;
    TEST_ASSERT_TRUE(l.lineX + f.textWidth("888X") < l.destinationX);
    TEST_ASSERT_TRUE(l.destinationX + l.destinationWidth + f.textWidth("888 min") < l.minutesRight);
    TEST_ASSERT_TRUE(l.destinationWidth > 300);
}

static void test_bus_columns_are_aligned() {
    // Destinations start at the same x on every row, minutes end at the same x.
    ui::BusView view;
    view.title = "T";
    view.rows = {{"1", "Abc", "5 min"}, {"541", "Vällingby", "12 min"}, {"178X", "Ö", "Nu"}};
    ui::Canvas c(config::display::kWidth, config::display::kHeight);
    ui::drawBusScreen(c, view);
    const ui::BusLayout l = ui::busLayout(c.width(), c.height());
    int bandTop = l.bodyTop + (l.bodyBottom - l.bodyTop - l.rows * l.rowPitch) / 2;
    for (int row = 0; row < 3; ++row, bandTop += l.rowPitch) {
        int leftmostDestination = c.width();
        int rightmostMinutes = 0;
        for (int y = bandTop; y < bandTop + l.rowPitch; ++y) {
            for (int x = l.destinationX - 5; x < l.destinationX + 40; ++x) {
                if (c.pixel(x, y) == ui::Color::Black) {
                    leftmostDestination = std::min(leftmostDestination, x);
                }
            }
            for (int x = l.minutesRight - 60; x < c.width(); ++x) {
                if (c.pixel(x, y) == ui::Color::Black) {
                    rightmostMinutes = std::max(rightmostMinutes, x);
                }
            }
        }
        TEST_ASSERT_INT_WITHIN(3, l.destinationX, leftmostDestination);
        TEST_ASSERT_INT_WITHIN(4, l.minutesRight - 1, rightmostMinutes);
    }
}

// --- formatting -------------------------------------------------------------

static void test_format_helpers() {
    TEST_ASSERT_EQUAL_STRING("13:05", ui::formatClock(at("2026-12-05T12:05:00Z")).c_str());
    TEST_ASSERT_EQUAL_STRING("14:05", ui::formatClock(at("2026-07-05T12:05:00Z")).c_str());
    TEST_ASSERT_EQUAL_STRING("07:00", ui::formatHour(7).c_str());
    TEST_ASSERT_EQUAL_STRING("-3°", ui::formatTemperature(-3).c_str());
    TEST_ASSERT_EQUAL_STRING("1,3", ui::formatOneDecimal(1.25f).c_str());
    TEST_ASSERT_EQUAL_STRING("0,0", ui::formatOneDecimal(0.0f).c_str());
    TEST_ASSERT_EQUAL_STRING("-0,4", ui::formatOneDecimal(-0.4f).c_str());
    TEST_ASSERT_EQUAL_STRING("4", ui::formatWhole(3.6f).c_str());
    TEST_ASSERT_EQUAL_STRING("12 min", ui::formatAge(12 * 60 + 59).c_str());
    TEST_ASSERT_EQUAL_STRING("2 h", ui::formatAge(2 * 3600 + 120).c_str());

    bus::DepartureRow row;
    row.minutes = 5;
    TEST_ASSERT_EQUAL_STRING("5 min", ui::formatMinutes(row).c_str());
    row.isNow = true;
    TEST_ASSERT_EQUAL_STRING("Nu", ui::formatMinutes(row).c_str());
}

static void test_status_line() {
    const UtcSeconds fetched = at("2026-12-05T12:10:00Z");
    TEST_ASSERT_EQUAL_STRING("Uppdaterad 13:10",
                             ui::formatStatus(fetched, fetched + 30, false).c_str());
    TEST_ASSERT_EQUAL_STRING("Offline · Uppdaterad 13:10 (12 min sedan)",
                             ui::formatStatus(fetched, fetched + 12 * 60, true).c_str());
}

// --- view builders -----------------------------------------------------------

static void test_bus_view_recomputes_minutes_and_marks_stale() {
    const UtcSeconds fetched = at("2026-12-05T13:00:00");
    ui::BusInput input{{dep("541", 1, "Vällingby", fetched + 600)}, fetched, false, ""};

    ui::BusView fresh = ui::buildBusView(input, fetched + 30, 5);
    TEST_ASSERT_FALSE(fresh.offline);
    TEST_ASSERT_EQUAL_STRING("9 min", fresh.rows[0].minutes.c_str());

    // Successful but old data (device slept through refreshes): stale -> offline.
    ui::BusView old = ui::buildBusView(input, fetched + 7 * 60, 5);
    TEST_ASSERT_TRUE(old.offline);
    TEST_ASSERT_EQUAL_STRING("3 min", old.rows[0].minutes.c_str());

    input.lastFetchFailed = true;
    TEST_ASSERT_TRUE(ui::buildBusView(input, fetched + 30, 5).offline);
}

static void test_bus_view_never_fetched() {
    ui::BusInput input;
    const ui::BusView view = ui::buildBusView(input, at("2026-12-05T13:00:00"), 5);
    TEST_ASSERT_TRUE(view.rows.empty());
    TEST_ASSERT_EQUAL_STRING("", view.status.c_str());
    input.lastFetchFailed = true;
    TEST_ASSERT_EQUAL_STRING("Offline", ui::buildBusView(input, 0, 5).status.c_str());
}

static void test_view_equality_detects_changes() {
    const UtcSeconds fetched = at("2026-12-05T13:00:00");
    const ui::BusInput input{{dep("541", 1, "Vällingby", fetched + 600)}, fetched, false, ""};
    const ui::BusView a = ui::buildBusView(input, fetched + 5, 5);
    const ui::BusView b = ui::buildBusView(input, fetched + 10, 5);  // same minute
    const ui::BusView c = ui::buildBusView(input, fetched + 70, 5);  // one minute later
    TEST_ASSERT_TRUE(a == b);
    TEST_ASSERT_TRUE(a != c);
}

static void test_weather_view_details_and_night() {
    weather::HourlyForecast s;
    s.time = at("2026-12-05T22:00:00Z");
    s.intervalStart = s.time - 3600;
    s.temperatureC = -0.3f;
    s.symbolCode = 1;
    s.windSpeedMs = 3.4f;
    s.windGustMs = 7.6f;
    s.windFromDegrees = 244;
    s.cloudOktas = 2;
    s.precipitationMm = 0.0f;
    s.precipitationType = 0;
    s.thunderProbability = 1;
    const ui::WeatherInput input{{s}, at("2026-12-05T21:02:00Z"), false};
    const ui::WeatherView view = ui::buildWeatherView(input, at("2026-12-05T21:10:00Z"));
    TEST_ASSERT_TRUE(view.hasData);
    TEST_ASSERT_EQUAL(static_cast<int>(weather::WeatherIcon::Moon), static_cast<int>(view.icon));
    TEST_ASSERT_EQUAL_STRING("0°", view.temperature.c_str());
    TEST_ASSERT_EQUAL(3, view.details.size());  // no thunder line at 1 %
    TEST_ASSERT_EQUAL_STRING("Vind SV 3 m/s (byar 8)", view.details[0].c_str());
    TEST_ASSERT_EQUAL_STRING("Molnighet 25 %", view.details[1].c_str());
    TEST_ASSERT_EQUAL_STRING("Uppehåll", view.details[2].c_str());
    TEST_ASSERT_TRUE(view.hours.empty());
}

static void test_weather_view_without_data() {
    const ui::WeatherView view = ui::buildWeatherView({}, at("2026-12-05T21:10:00Z"));
    TEST_ASSERT_FALSE(view.hasData);
    TEST_ASSERT_EQUAL_STRING("Järfälla", view.title.c_str());
}

static void test_weather_strip_shows_plus_3_6_12_hours() {
    const auto steps =
        weather::parseForecastJson(readFixture("smhi_snow1g_jarfalla_2026-12-06.json")).steps;
    const ui::WeatherInput input{steps, at("2026-12-06T11:11:06Z"), false};
    // 12:12 local: large = 12:00 hour, strip = 15:00, 18:00 and 00:00.
    const ui::WeatherView view = ui::buildWeatherView(input, at("2026-12-06T11:12:00Z"));
    TEST_ASSERT_EQUAL_STRING("4°", view.temperature.c_str());
    TEST_ASSERT_EQUAL(3, view.hours.size());
    TEST_ASSERT_EQUAL_STRING("15:00", view.hours[0].hour.c_str());
    TEST_ASSERT_EQUAL_STRING("18:00", view.hours[1].hour.c_str());
    TEST_ASSERT_EQUAL_STRING("00:00", view.hours[2].hour.c_str());
    TEST_ASSERT_EQUAL_STRING("2°", view.hours[0].temperature.c_str());
    TEST_ASSERT_EQUAL_STRING("1°", view.hours[2].temperature.c_str());
    TEST_ASSERT_EQUAL(static_cast<int>(weather::WeatherIcon::Moon),
                      static_cast<int>(view.hours[1].icon));  // after sunset
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_canvas_pixels_and_clipping);
    RUN_TEST(test_canvas_shapes);
    RUN_TEST(test_bus_rows_fit_between_header_and_footer);
    RUN_TEST(test_bus_columns_do_not_overlap);
    RUN_TEST(test_bus_columns_are_aligned);
    RUN_TEST(test_format_helpers);
    RUN_TEST(test_status_line);
    RUN_TEST(test_bus_view_recomputes_minutes_and_marks_stale);
    RUN_TEST(test_bus_view_never_fetched);
    RUN_TEST(test_view_equality_detects_changes);
    RUN_TEST(test_weather_view_details_and_night);
    RUN_TEST(test_weather_view_without_data);
    RUN_TEST(test_weather_strip_shows_plus_3_6_12_hours);
    return UNITY_END();
}
