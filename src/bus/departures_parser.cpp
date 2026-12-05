// departures_parser — see header.
#include "bus/departures_parser.h"

#include <cstring>

namespace bus {
namespace {

// SL departure states meaning the bus will not (or no longer) stop here.
// Everything else (EXPECTED, ATSTOP, BOARDING, NOTEXPECTED, ...) is shown.
constexpr const char* kNotDepartingStates[] = {
    "CANCELLED", "INHIBITED", "NOTCALLED", "DEPARTED",
    "PASSED",    "MISSED",    "REPLACED",  "ASSUMEDDEPARTED",
};
constexpr char kCancelledJourneyState[] = "CANCELLED";

bool isNotDepartingState(const char* state) {
    if (state == nullptr) {
        return false;
    }
    for (const char* s : kNotDepartingStates) {
        if (std::strcmp(state, s) == 0) {
            return true;
        }
    }
    return false;
}

}  // namespace

JsonDocument departuresFilter() {
    JsonDocument filter;
    JsonObject entry = filter["departures"].add<JsonObject>();
    entry["destination"] = true;
    entry["direction_code"] = true;
    entry["state"] = true;
    entry["scheduled"] = true;
    entry["expected"] = true;
    entry["line"]["designation"] = true;
    entry["journey"]["state"] = true;
    return filter;
}

DeparturesParseResult parseDepartures(JsonVariantConst root) {
    DeparturesParseResult result;
    JsonArrayConst list = root["departures"].as<JsonArrayConst>();
    if (list.isNull()) {
        return result;
    }
    result.ok = true;

    for (JsonVariantConst item : list) {
        const char* line = item["line"]["designation"];
        const char* destination = item["destination"];
        const auto expected = timeutil::parseTimestamp(item["expected"].as<const char*>());
        const auto scheduled = timeutil::parseTimestamp(item["scheduled"].as<const char*>());
        if (line == nullptr || destination == nullptr || (!expected && !scheduled)) {
            ++result.skipped;
            continue;
        }

        Departure d;
        d.line = line;
        d.destination = destination;
        d.directionCode = item["direction_code"] | 0;
        d.isRealtime = expected.has_value();
        d.time = expected ? *expected : *scheduled;
        const char* journeyState = item["journey"]["state"];
        d.isCancelled = isNotDepartingState(item["state"]) ||
                        (journeyState != nullptr &&
                         std::strcmp(journeyState, kCancelledJourneyState) == 0);
        result.departures.push_back(std::move(d));
    }
    return result;
}

}  // namespace bus
