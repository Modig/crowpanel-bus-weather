// deviations — see header.
#include "bus/deviations.h"

#include <algorithm>
#include <cstring>
#include <iterator>

#include "config.h"

namespace bus {
namespace {

constexpr char kPreferredLanguage[] = "sv";

// Prefers the Swedish variant; falls back to the first one with a header.
const char* pickHeader(JsonArrayConst variants) {
    const char* fallback = nullptr;
    for (JsonVariantConst v : variants) {
        const char* header = v["header"];
        if (header == nullptr || *header == '\0') {
            continue;
        }
        const char* language = v["language"];
        if (language != nullptr && std::strcmp(language, kPreferredLanguage) == 0) {
            return header;
        }
        if (fallback == nullptr) {
            fallback = header;
        }
    }
    return fallback;
}

bool isRelevant(const Deviation& d, const DisturbanceCriteria& criteria) {
    for (const std::string& line : d.lines) {
        if (std::find(criteria.lines.begin(), criteria.lines.end(), line) != criteria.lines.end()) {
            return true;
        }
    }
    for (int area : d.stopAreas) {
        if (std::find(criteria.stopAreas.begin(), criteria.stopAreas.end(), area) !=
            criteria.stopAreas.end()) {
            return true;
        }
    }
    return false;
}

}  // namespace

JsonDocument deviationsFilter() {
    JsonDocument filter;
    JsonObject message = filter.add<JsonObject>();
    message["publish"]["from"] = true;
    message["publish"]["upto"] = true;
    message["priority"]["importance_level"] = true;
    JsonObject variant = message["message_variants"].add<JsonObject>();
    variant["header"] = true;
    variant["language"] = true;
    message["scope"]["lines"].add<JsonObject>()["designation"] = true;
    message["scope"]["stop_areas"].add<JsonObject>()["id"] = true;
    return filter;
}

DeviationsParseResult parseDeviations(JsonVariantConst root) {
    DeviationsParseResult result;
    JsonArrayConst messages = root.as<JsonArrayConst>();
    if (messages.isNull()) {
        return result;
    }
    result.ok = true;

    for (JsonVariantConst m : messages) {
        const char* header = pickHeader(m["message_variants"].as<JsonArrayConst>());
        const auto from = timeutil::parseTimestamp(m["publish"]["from"].as<const char*>());
        if (header == nullptr || !from) {
            ++result.skipped;
            continue;
        }
        Deviation d;
        d.header = header;
        d.importance = m["priority"]["importance_level"] | 0;
        d.publishFrom = *from;
        d.publishUpto = timeutil::parseTimestamp(m["publish"]["upto"].as<const char*>());
        for (JsonVariantConst line : m["scope"]["lines"].as<JsonArrayConst>()) {
            if (const char* designation = line["designation"]) {
                d.lines.emplace_back(designation);
            }
        }
        for (JsonVariantConst area : m["scope"]["stop_areas"].as<JsonArrayConst>()) {
            if (area["id"].is<int>()) {
                d.stopAreas.push_back(area["id"].as<int>());
            }
        }
        result.deviations.push_back(std::move(d));
    }
    return result;
}

bool isActive(const Deviation& d, timeutil::UtcSeconds now) {
    return d.publishFrom <= now && (!d.publishUpto || now < *d.publishUpto);
}

std::optional<Deviation> selectDisturbance(const std::vector<Deviation>& deviations,
                                           timeutil::UtcSeconds now,
                                           const DisturbanceCriteria& criteria) {
    const Deviation* best = nullptr;
    for (const Deviation& d : deviations) {
        if (d.importance < criteria.minImportance || !isActive(d, now) ||
            !isRelevant(d, criteria)) {
            continue;
        }
        if (best == nullptr || d.importance > best->importance ||
            (d.importance == best->importance && d.publishFrom > best->publishFrom)) {
            best = &d;
        }
    }
    if (best == nullptr) {
        return std::nullopt;
    }
    return *best;
}

std::vector<Deviation> filterRelevant(const std::vector<Deviation>& deviations,
                                      const DisturbanceCriteria& criteria) {
    std::vector<Deviation> relevant;
    for (const Deviation& d : deviations) {
        if (d.importance >= criteria.minImportance && isRelevant(d, criteria)) {
            relevant.push_back(d);
        }
    }
    return relevant;
}

DisturbanceCriteria disturbanceCriteriaFromConfig() {
    DisturbanceCriteria c;
    c.minImportance = config::sl::kDeviationMinImportance;
    c.lines.assign(std::begin(config::sl::kWatchedTrainLines),
                   std::end(config::sl::kWatchedTrainLines));
    c.stopAreas.assign(std::begin(config::sl::kWatchedTrainStopAreas),
                       std::end(config::sl::kWatchedTrainStopAreas));
    return c;
}

}  // namespace bus
