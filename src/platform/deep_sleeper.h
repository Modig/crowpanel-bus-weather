// deep_sleeper — deep sleep between wake-ups. Only RTC memory (our
// PersistentState) survives; waking restarts the program from setup().
// Wake sources: the timer (next scheduled update) and any of the five
// buttons going low (ext1).
#pragma once

#include <cstdint>

#include "app/scheduler.h"

namespace platform {

// Why this boot happened: power-up/reset, timer, or a button.
app::WakeEvent wakeEventFromReset();

// Enters deep sleep for `seconds` (or until a button is pressed). Never returns.
[[noreturn]] void deepSleep(uint32_t seconds);

// Deep sleep with no timer: only a button press wakes the device. Used when
// there is nothing to update (no Wi-Fi configured).
[[noreturn]] void deepSleepUntilButton();

}  // namespace platform
