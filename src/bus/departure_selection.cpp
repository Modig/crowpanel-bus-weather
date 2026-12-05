// departure_selection — see header.
#include "bus/departure_selection.h"

#include <algorithm>
#include <map>
#include <tuple>

namespace bus {
namespace {

// Identifies "the same line in the same direction". SL's direction_code is the
// reliable signal; if it is missing, the destination name stands in for it.
std::string directionKey(const Departure& d) {
    const std::string direction =
        d.directionCode != 0 ? std::to_string(d.directionCode) : "dest:" + d.destination;
    return d.line + '|' + direction;
}

}  // namespace

std::vector<DepartureRow> selectDepartures(const std::vector<Departure>& departures,
                                           timeutil::UtcSeconds now, std::size_t maxRows,
                                           int nowThresholdSeconds, bool onePerLineAndDirection) {
    std::vector<const Departure*> chosen;
    std::map<std::string, std::size_t> indexByDirection;  // only used when de-duplicating
    for (const Departure& d : departures) {
        if (d.isCancelled || d.time < now) {
            continue;
        }
        if (!onePerLineAndDirection) {
            chosen.push_back(&d);
            continue;
        }
        auto [it, inserted] = indexByDirection.emplace(directionKey(d), chosen.size());
        if (inserted) {
            chosen.push_back(&d);
        } else if (d.time < chosen[it->second]->time) {
            chosen[it->second] = &d;
        }
    }

    // Ties broken by line and destination so the order is stable between
    // refreshes (an unchanged screen must not trigger a redraw).
    std::sort(chosen.begin(), chosen.end(), [](const Departure* a, const Departure* b) {
        return std::tie(a->time, a->line, a->destination) <
               std::tie(b->time, b->line, b->destination);
    });
    if (chosen.size() > maxRows) {
        chosen.resize(maxRows);
    }

    std::vector<DepartureRow> rows;
    rows.reserve(chosen.size());
    for (const Departure* d : chosen) {
        const timeutil::UtcSeconds secondsLeft = d->time - now;
        DepartureRow row;
        row.line = d->line;
        row.destination = d->destination;
        row.minutes = static_cast<int>(secondsLeft / timeutil::kSecondsPerMinute);
        row.isNow = secondsLeft < nowThresholdSeconds;
        rows.push_back(std::move(row));
    }
    return rows;
}

bool isBusDataStale(timeutil::UtcSeconds fetchedAt, timeutil::UtcSeconds now,
                    int staleAfterSeconds) {
    return now - fetchedAt > staleAfterSeconds;
}

}  // namespace bus
