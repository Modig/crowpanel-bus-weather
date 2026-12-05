// system_clock — IClock on the ESP32 system time, set via NTP. The ESP32
// keeps this time running through deep sleep (RTC timer), so NTP is only
// needed occasionally.
#pragma once

#include "app/interfaces.h"

namespace platform {

class SystemClock : public app::IClock {
  public:
    std::optional<timeutil::UtcSeconds> now() override;
    bool sync() override;
};

}  // namespace platform
