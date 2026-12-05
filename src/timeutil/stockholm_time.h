// stockholm_time — UTC instants, calendar conversion and the Europe/Stockholm
// time zone, without relying on the C library's TZ database.
//
// Why not localtime()/TZ? The same code must give identical results on the
// ESP32 and on the host (where the test machine's own time zone would leak in),
// and SL sends local times without an offset, so we need local→UTC conversion
// with explicit, tested handling of the DST gaps and overlaps.
#pragma once

#include <cstdint>
#include <optional>

namespace timeutil {

// Seconds since 1970-01-01T00:00:00Z.
using UtcSeconds = int64_t;

struct CivilTime {
    int year;
    int month;  // 1–12
    int day;    // 1–31
    int hour;
    int minute;
    int second;
};

constexpr int64_t kSecondsPerMinute = 60;
constexpr int64_t kSecondsPerHour = 60 * kSecondsPerMinute;
constexpr int64_t kSecondsPerDay = 24 * kSecondsPerHour;

// Calendar <-> UTC, treating the civil time as UTC.
UtcSeconds utcFromCivil(const CivilTime& civil);
CivilTime civilFromUtc(UtcSeconds utc);

// Central European rules: summer time (UTC+2) from the last Sunday of March
// 01:00 UTC to the last Sunday of October 01:00 UTC, otherwise UTC+1.
bool isStockholmSummerTime(UtcSeconds utc);
CivilTime toStockholm(UtcSeconds utc);

// Local Stockholm wall-clock time -> UTC.
// - Repeated hour in October (e.g. 02:30 occurs twice): the first (summer
//   time) occurrence is returned.
// - Skipped hour in March (02:00–02:59 does not exist): interpreted as
//   standard time, i.e. one hour later than the wall clock suggests.
UtcSeconds fromStockholm(const CivilTime& local);

// Parses "YYYY-MM-DDTHH:MM:SS" with optional fractional seconds and an optional
// "Z" or "±HH:MM" suffix. Without a suffix the time is taken as Stockholm local
// time (that is how the SL Transport API sends departure times).
std::optional<UtcSeconds> parseTimestamp(const char* text);

}  // namespace timeutil
