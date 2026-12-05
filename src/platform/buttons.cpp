// buttons — see header.
#include "platform/buttons.h"

#include <Arduino.h>

#include "config.h"

namespace platform {

const ButtonPin kButtonPins[5] = {
    {config::pins::kButtonExit, app::Button::Exit},
    {config::pins::kButtonMenu, app::Button::Menu},
    {config::pins::kRotaryUp, app::Button::Up},
    {config::pins::kRotaryDown, app::Button::Down},
    {config::pins::kRotaryPress, app::Button::Press},
};

void initButtons() {
    for (const ButtonPin& b : kButtonPins) {
        pinMode(b.pin, INPUT);  // the board has 4.7 kΩ pull-ups
    }
}

std::optional<app::Button> pressedButton() {
    for (const ButtonPin& b : kButtonPins) {
        if (digitalRead(b.pin) == LOW) {
            return b.button;
        }
    }
    return std::nullopt;
}

bool isPressed(app::Button button) {
    for (const ButtonPin& b : kButtonPins) {
        if (b.button == button) {
            return digitalRead(b.pin) == LOW;
        }
    }
    return false;
}

bool heldFor(app::Button button, uint32_t ms) {
    const uint32_t start = millis();
    while (isPressed(button)) {
        if (millis() - start >= ms) {
            return true;
        }
        delay(config::buttons::kPollIntervalMs);
    }
    return false;
}

}  // namespace platform
