// config.h — every tunable value of the Bus & Weather display, in one place.
//
// This header is pure C++ (no Arduino includes) so it is shared by the device
// firmware, the native unit tests and the host preview tool. Change behaviour
// here rather than scattering literals through the code.
#pragma once

#include <cstdint>

namespace config {

// ---------------------------------------------------------------------------
// Hardware: Elecrow CrowPanel ESP32-S3 5.79" e-paper (DIS08792E)
// ---------------------------------------------------------------------------
namespace pins {
// E-paper SPI bus. Both SSD1683 controllers share these lines; GxEPD2's
// GDEY0579T93 driver handles the master/slave split internally.
constexpr int kEpdSck = 12;
constexpr int kEpdMosi = 11;
constexpr int kEpdCs = 45;
constexpr int kEpdDc = 46;
constexpr int kEpdRst = 47;
constexpr int kEpdBusy = 48;
// Switches the panel's power rail. Must be HIGH before talking to the panel;
// driven LOW before deep sleep because the panel keeps its image unpowered.
constexpr int kEpdPower = 7;

// Buttons are active low. All five are RTC GPIOs (ESP32-S3: GPIO0–21), which
// is what allows them to wake the chip from deep sleep via ext1.
constexpr int kButtonExit = 1;
constexpr int kButtonMenu = 2;
constexpr int kRotaryUp = 6;
constexpr int kRotaryDown = 4;
constexpr int kRotaryPress = 5;
}  // namespace pins

namespace display {
constexpr int kWidth = 792;
constexpr int kHeight = 272;
}  // namespace display

// ---------------------------------------------------------------------------
// Timing
// ---------------------------------------------------------------------------
namespace timing {
// How long a bus session lasts after power-up or a button press before the
// device falls back to the (much cheaper) hourly weather mode.
constexpr uint32_t kBusSessionSeconds = 10 * 60;
// Bus departures refresh cadence while a bus session is active.
constexpr uint32_t kBusRefreshSeconds = 30;
// Weather refresh cadence. SMHI updates its forecast roughly hourly, so
// fetching more often would only cost battery.
constexpr uint32_t kWeatherRefreshSeconds = 60 * 60;
}  // namespace timing

}  // namespace config
