// buttons — the five app buttons (active low, external pull-ups) and their
// mapping to app::Button.
#pragma once

#include <optional>

#include "app/scheduler.h"

namespace platform {

struct ButtonPin {
    int pin;
    app::Button button;
};

// MENU, EXIT and the rotary switch. BOOT (GPIO0) is deliberately excluded.
extern const ButtonPin kButtonPins[5];

void initButtons();
// The first button currently held down, if any (no debouncing).
std::optional<app::Button> pressedButton();
bool isPressed(app::Button button);

}  // namespace platform
