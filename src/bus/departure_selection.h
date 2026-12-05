// departure_selection — decides which departures appear on the bus screen:
// the next departures soonest first (optionally only the next one per line
// and direction), as minutes from now.
#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "bus/departure.h"

namespace bus {

struct DepartureRow {
    std::string line;
    std::string destination;
    int minutes = 0;     // whole minutes until departure, rounded down
    bool isNow = false;  // under the "Nu" threshold
};

// Drops cancelled and already-departed entries, sorts by time and returns at
// most maxRows rows. With onePerLineAndDirection only the earliest departure
// of each (line, direction) is kept. Rounding down means a countdown never
// promises more time than there is.
std::vector<DepartureRow> selectDepartures(const std::vector<Departure>& departures,
                                           timeutil::UtcSeconds now, std::size_t maxRows,
                                           int nowThresholdSeconds, bool onePerLineAndDirection);

// True when data fetched at `fetchedAt` is too old to be trusted as complete.
bool isBusDataStale(timeutil::UtcSeconds fetchedAt, timeutil::UtcSeconds now,
                    int staleAfterSeconds);

}  // namespace bus
