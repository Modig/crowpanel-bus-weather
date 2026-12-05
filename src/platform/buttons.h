// buttons — the five app buttons (active low, external pull-ups) and their
// mapping to app::Button.
#pragma once

#include <cstdint>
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
// If `button` is down now, waits while it stays down; true if it was held for
// the whole `ms`. Returns at once (false) when it isn't pressed.
bool heldFor(app::Button button, uint32_t ms);

}  // namespace platform
