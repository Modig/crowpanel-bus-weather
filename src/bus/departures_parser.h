// departures_parser — turns an SL Transport API /sites/{id}/departures response
// into Departure records.
//
// Parsing is two-step so it works with any input source: an ArduinoJson filter
// throws away every field we don't use *while* reading (keeping memory low on
// the device, where the input is a network stream), then parseDepartures()
// walks the small filtered document.
#pragma once

#include <ArduinoJson.h>

#include <vector>

#include "bus/departure.h"

namespace bus {

struct DeparturesParseResult {
    bool ok = false;  // false: invalid JSON or no "departures" array
    std::vector<Departure> departures;
    int skipped = 0;  // entries dropped because required fields were missing
};

// Filter describing the fields parseDepartures() reads.
JsonDocument departuresFilter();

DeparturesParseResult parseDepartures(JsonVariantConst root);

// Convenience: deserialize (with the filter) and parse. TInput is anything
// ArduinoJson can read: const char*, std::string, std::istream, Arduino Stream.
template <typename TInput>
DeparturesParseResult parseDeparturesJson(TInput&& input) {
    JsonDocument doc;
    const DeserializationError error = deserializeJson(
        doc, std::forward<TInput>(input), DeserializationOption::Filter(departuresFilter()));
    if (error) {
        return {};
    }
    return parseDepartures(doc.as<JsonVariantConst>());
}

}  // namespace bus
