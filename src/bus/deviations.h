// deviations — SL Deviations API messages: parsing, and picking the one
// commuter-train disturbance (if any) worth showing in the bus screen footer.
#pragma once

#include <ArduinoJson.h>

#include <optional>
#include <string>
#include <vector>

#include "timeutil/stockholm_time.h"

namespace bus {

struct Deviation {
    std::string header;  // short Swedish summary, UTF-8
    int importance = 0;  // priority.importance_level, higher = more important
    timeutil::UtcSeconds publishFrom = 0;
    std::optional<timeutil::UtcSeconds> publishUpto;  // none = open-ended
    std::vector<std::string> lines;                   // scope.lines[].designation
    std::vector<int> stopAreas;                       // scope.stop_areas[].id
};

struct DeviationsParseResult {
    bool ok = false;  // false: invalid JSON or the root is not an array
    std::vector<Deviation> deviations;
    int skipped = 0;  // messages without a header or a valid publish.from
};

// Which messages count as "our" disturbance.
struct DisturbanceCriteria {
    int minImportance = 0;
    std::vector<std::string> lines;  // match any of these line designations...
    std::vector<int> stopAreas;      // ...or any of these stop area IDs
};

JsonDocument deviationsFilter();
DeviationsParseResult parseDeviations(JsonVariantConst root);

template <typename TInput>
DeviationsParseResult parseDeviationsJson(TInput&& input) {
    JsonDocument doc;
    const DeserializationError error = deserializeJson(
        doc, std::forward<TInput>(input), DeserializationOption::Filter(deviationsFilter()));
    if (error) {
        return {};
    }
    return parseDeviations(doc.as<JsonVariantConst>());
}

// The API also returns recently expired messages, so "active" is checked here:
// publishFrom <= now < publishUpto.
bool isActive(const Deviation& deviation, timeutil::UtcSeconds now);

// The most important active, relevant message at or above the threshold.
// Ties go to the most recently published one.
std::optional<Deviation> selectDisturbance(const std::vector<Deviation>& deviations,
                                           timeutil::UtcSeconds now,
                                           const DisturbanceCriteria& criteria);

// Messages that could ever be shown (relevant and important enough), in any
// time window. Applied right after fetching so only a few need storing.
std::vector<Deviation> filterRelevant(const std::vector<Deviation>& deviations,
                                      const DisturbanceCriteria& criteria);

// Criteria built from config.h (watched lines, stop areas, threshold).
DisturbanceCriteria disturbanceCriteriaFromConfig();

}  // namespace bus
