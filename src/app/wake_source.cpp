// wake_source — see header.
#include "app/wake_source.h"

#include "config.h"

namespace app {
namespace {

struct ButtonGpio {
    Button button;
    int gpio;
};

constexpr ButtonGpio kButtons[] = {
    {Button::Exit, config::pins::kButtonExit},   {Button::Menu, config::pins::kButtonMenu},
    {Button::Up, config::pins::kRotaryUp},       {Button::Down, config::pins::kRotaryDown},
    {Button::Press, config::pins::kRotaryPress},
};

constexpr uint64_t bit(int gpio) {
    return uint64_t{1} << gpio;
}

}  // namespace

uint64_t buttonWakeMask() {
    uint64_t mask = 0;
    for (const ButtonGpio& b : kButtons) {
        mask |= bit(b.gpio);
    }
    return mask;
}

std::optional<Button> buttonFromWakeMask(uint64_t mask) {
    for (const ButtonGpio& b : kButtons) {
        if (mask & bit(b.gpio)) {
            return b.button;
        }
    }
    return std::nullopt;
}

}  // namespace app
