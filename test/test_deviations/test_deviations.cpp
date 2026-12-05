// Tests for SL deviations: parsing, the active window (the API also returns
// expired messages), the severity threshold and line/stop-area relevance.
#include <unity.h>

#include <string>

#include "../support/fixtures.h"
#include "bus/deviations.h"

using bus::Deviation;
using bus::DisturbanceCriteria;
using bus::parseDeviationsJson;
using bus::selectDisturbance;
using timeutil::UtcSeconds;

void setUp() {}
void tearDown() {}

namespace {
UtcSeconds at(const char* iso) {
    return *timeutil::parseTimestamp(iso);
}

DisturbanceCriteria criteria() {
    return bus::disturbanceCriteriaFromConfig();
}

Deviation make(int importance, const char* from, const char* upto, const char* line) {
    Deviation d;
    d.header = "x";
    d.importance = importance;
    d.publishFrom = at(from);
    if (upto != nullptr) {
        d.publishUpto = at(upto);
    }
    d.lines.emplace_back(line);
    return d;
}
}  // namespace

static void test_real_response_parses() {
    const auto r = parseDeviationsJson(readFixture("sl_deviations_train_2026-12-05.json"));
    TEST_ASSERT_TRUE(r.ok);
    TEST_ASSERT_EQUAL(3, r.deviations.size());
    TEST_ASSERT_EQUAL_STRING("Stängd utgång i Skogås", r.deviations[0].header.c_str());
    TEST_ASSERT_EQUAL(5, r.deviations[0].importance);
    TEST_ASSERT_EQUAL_STRING("43", r.deviations[0].lines[0].c_str());
    TEST_ASSERT_EQUAL(6141, r.deviations[0].stopAreas[0]);
    TEST_ASSERT_EQUAL_INT64(at("2026-12-13T20:00:00+01:00"), *r.deviations[0].publishUpto);
}

static void test_real_response_selection() {
    const auto r = parseDeviationsJson(readFixture("sl_deviations_train_2026-12-05.json"));
    // While the track-fault message (importance 7, line 43) was active.
    auto chosen = selectDisturbance(r.deviations, at("2026-12-05T12:45:00+01:00"), criteria());
    TEST_ASSERT_TRUE(chosen.has_value());
    TEST_ASSERT_EQUAL(7, chosen->importance);
    // At fetch time (13:20) it had expired; the closed exit (5) is below threshold.
    TEST_ASSERT_FALSE(
        selectDisturbance(r.deviations, at("2026-12-05T13:20:00+01:00"), criteria()).has_value());
}

static void test_no_messages() {
    const auto r = parseDeviationsJson(readFixture("sl_deviations_barkarby_2026-12-05.json"));
    TEST_ASSERT_TRUE(r.ok);
    TEST_ASSERT_EQUAL(0, r.deviations.size());
    TEST_ASSERT_FALSE(selectDisturbance(r.deviations, at("2026-12-05T13:20:00Z"), criteria()));
}

static void test_invalid_input() {
    TEST_ASSERT_FALSE(parseDeviationsJson(std::string(R"({"not": "an array"})")).ok);
    TEST_ASSERT_FALSE(parseDeviationsJson(std::string("[{")).ok);
}

static void test_edge_case_parsing() {
    const auto r = parseDeviationsJson(readFixture("sl_deviations_edge_cases.json"));
    TEST_ASSERT_TRUE(r.ok);
    TEST_ASSERT_EQUAL(5, r.deviations.size());
    TEST_ASSERT_EQUAL(2, r.skipped);  // broken date, no variants
    // Swedish variant preferred over the first one.
    TEST_ASSERT_EQUAL_STRING("Inga tåg mellan Barkarby och Jakobsberg på grund av signalfel",
                             r.deviations[0].header.c_str());
    TEST_ASSERT_FALSE(r.deviations[2].publishUpto.has_value());
}

static void test_edge_case_selection() {
    const auto r = parseDeviationsJson(readFixture("sl_deviations_edge_cases.json"));
    const UtcSeconds now = at("2026-12-05T14:00:00+01:00");
    // Line 40 (importance 9) is irrelevant, future and expired ones are inactive,
    // so the 43X message (8) beats the Barkarby stop-area one (6).
    auto chosen = selectDisturbance(r.deviations, now, criteria());
    TEST_ASSERT_TRUE(chosen.has_value());
    TEST_ASSERT_EQUAL(8, chosen->importance);

    // Matching by stop area alone.
    DisturbanceCriteria onlyBarkarby = criteria();
    onlyBarkarby.lines.clear();
    chosen = selectDisturbance(r.deviations, now, onlyBarkarby);
    TEST_ASSERT_TRUE(chosen.has_value());
    TEST_ASSERT_EQUAL(6, chosen->importance);
}

static void test_active_window_boundaries() {
    const Deviation d = make(9, "2026-12-05T10:00:00Z", "2026-12-05T12:00:00Z", "43");
    TEST_ASSERT_FALSE(bus::isActive(d, at("2026-12-05T09:59:59Z")));
    TEST_ASSERT_TRUE(bus::isActive(d, at("2026-12-05T10:00:00Z")));
    TEST_ASSERT_TRUE(bus::isActive(d, at("2026-12-05T11:59:59Z")));
    TEST_ASSERT_FALSE(bus::isActive(d, at("2026-12-05T12:00:00Z")));
    const Deviation open = make(9, "2026-12-05T10:00:00Z", nullptr, "43");
    TEST_ASSERT_TRUE(bus::isActive(open, at("2030-01-01T00:00:00Z")));
}

static void test_threshold() {
    const UtcSeconds now = at("2026-12-05T11:00:00Z");
    const int threshold = criteria().minImportance;
    const std::vector<Deviation> below = {
        make(threshold - 1, "2026-12-05T10:00:00Z", nullptr, "43")};
    const std::vector<Deviation> atThreshold = {
        make(threshold, "2026-12-05T10:00:00Z", nullptr, "43")};
    TEST_ASSERT_FALSE(selectDisturbance(below, now, criteria()).has_value());
    TEST_ASSERT_TRUE(selectDisturbance(atThreshold, now, criteria()).has_value());
}

static void test_tie_goes_to_newest() {
    std::vector<Deviation> list = {make(7, "2026-12-05T09:00:00Z", nullptr, "43"),
                                   make(7, "2026-12-05T10:00:00Z", nullptr, "43X")};
    list[0].header = "old";
    list[1].header = "new";
    auto chosen = selectDisturbance(list, at("2026-12-05T11:00:00Z"), criteria());
    TEST_ASSERT_EQUAL_STRING("new", chosen->header.c_str());
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_real_response_parses);
    RUN_TEST(test_real_response_selection);
    RUN_TEST(test_no_messages);
    RUN_TEST(test_invalid_input);
    RUN_TEST(test_edge_case_parsing);
    RUN_TEST(test_edge_case_selection);
    RUN_TEST(test_active_window_boundaries);
    RUN_TEST(test_threshold);
    RUN_TEST(test_tie_goes_to_newest);
    return UNITY_END();
}
