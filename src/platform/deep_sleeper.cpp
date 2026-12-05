// deep_sleeper — see header.
#include "platform/deep_sleeper.h"

#include <Arduino.h>
#include <driver/gpio.h>
#include <esp_sleep.h>

#include "app/log.h"
#include "app/wake_source.h"
#include "config.h"
#include "platform/buttons.h"

namespace platform {
namespace {
constexpr char kTag[] = "sleep";
constexpr uint64_t kMicrosPerSecond = 1000000;
constexpr uint32_t kMinimumSleepSeconds = 1;

}  // namespace

app::WakeEvent wakeEventFromReset() {
    switch (esp_sleep_get_wakeup_cause()) {
        case ESP_SLEEP_WAKEUP_TIMER:
            return app::WakeEvent::timer();
        case ESP_SLEEP_WAKEUP_EXT1:
            if (const auto button = app::buttonFromWakeMask(esp_sleep_get_ext1_wakeup_status())) {
                LOG_INFO(kTag, "woken by button %d", static_cast<int>(*button));
                return app::WakeEvent::pressed(*button);
            }
            return app::WakeEvent::timer();
        default:
            return app::WakeEvent::powerOn();  // power-up, reset button, flashing
    }
}

namespace {

void waitForButtonRelease() {
    // A button still held (e.g. the one that woke us) would wake the chip
    // again at once; give the user a moment to let go.
    const uint32_t start = millis();
    while (pressedButton() && millis() - start < config::power::kButtonReleaseWaitMs) {
        delay(config::buttons::kPollIntervalMs);
    }
}

[[noreturn]] void sleepNow() {
    // The buttons have external pull-ups, so the RTC peripherals (and their
    // internal pull-ups) can stay powered down during sleep.
    esp_sleep_enable_ext1_wakeup(app::buttonWakeMask(), ESP_EXT1_WAKEUP_ANY_LOW);
    // Keep held pins (the panel power switch, GPIO7 = low) in their state.
    gpio_deep_sleep_hold_en();
    Serial.flush();
    esp_deep_sleep_start();
}

}  // namespace

void deepSleep(uint32_t seconds) {
    waitForButtonRelease();
    if (seconds < kMinimumSleepSeconds) {
        seconds = kMinimumSleepSeconds;
    }
    esp_sleep_enable_timer_wakeup(static_cast<uint64_t>(seconds) * kMicrosPerSecond);
    LOG_INFO(kTag, "deep sleep for %u s", static_cast<unsigned>(seconds));
    sleepNow();
}

void deepSleepUntilButton() {
    waitForButtonRelease();
    LOG_INFO(kTag, "deep sleep until a button is pressed");
    sleepNow();
}

}  // namespace platform
