// polling_sleeper — ISleeper that stays awake and polls the buttons until the
// next scheduled wake. Simple and easy to debug (serial stays alive); M7
// replaces it with deep sleep.
#pragma once

#include "app/interfaces.h"

namespace platform {

class PollingSleeper : public app::ISleeper {
  public:
    PollingSleeper();
    app::WakeEvent sleepFor(uint32_t seconds) override;
};

}  // namespace platform
