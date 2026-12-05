// departure — data model for one bus departure as reported by SL.
#pragma once

#include <string>

#include "timeutil/stockholm_time.h"

namespace bus {

struct Departure {
    std::string line;         // e.g. "541"
    int directionCode = 0;    // SL direction_code (1 or 2); 0 if missing
    std::string destination;  // UTF-8, e.g. "Jakobsbergs station"
    // Real-time `expected` time if SL sent one, otherwise `scheduled`.
    timeutil::UtcSeconds time = 0;
    bool isRealtime = false;  // true when `time` came from `expected`
    bool isCancelled = false;
};

}  // namespace bus
