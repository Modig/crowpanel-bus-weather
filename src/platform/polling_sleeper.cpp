// polling_sleeper — see header.
#include "platform/polling_sleeper.h"

#include <Arduino.h>

#include "app/log.h"
#include "config.h"
#include "platform/buttons.h"

namespace platform {
namespace {
constexpr uint32_t kMillisPerSecond = 1000;
}

PollingSleeper::PollingSleeper() {
    initButtons();
}

app::WakeEvent PollingSleeper::sleepFor(uint32_t seconds) {
    // A button still held from the previous press must be released first,
    // otherwise one press would count again on every cycle.
    while (pressedButton()) {
        delay(config::buttons::kPollIntervalMs);
    }
    const uint32_t start = millis();
    while (millis() - start < seconds * kMillisPerSecond) {
        if (const auto button = pressedButton()) {
            delay(config::buttons::kDebounceMs);
            if (isPressed(*button)) {
                LOG_INFO("buttons", "pressed %d", static_cast<int>(*button));
                return app::WakeEvent::pressed(*button);
            }
        }
        delay(config::buttons::kPollIntervalMs);
    }
    return app::WakeEvent::timer();
}

}  // namespace platform
