// wake_source — mapping between the button GPIOs and the deep-sleep wake-up
// bitmask (bit n = GPIO n), in pure code so it can be tested on the host.
#pragma once

#include <cstdint>
#include <optional>

#include "app/scheduler.h"

namespace app {

// GPIO mask of all five app buttons: the ext1 wake-up sources.
uint64_t buttonWakeMask();

// Which button woke the chip, given the ext1 wake-up status. If several bits
// are set the first in EXIT, MENU, UP, DOWN, PRESS order wins.
std::optional<Button> buttonFromWakeMask(uint64_t mask);

}  // namespace app
