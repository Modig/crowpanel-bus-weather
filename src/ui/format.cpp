// format — see header.
#include "ui/format.h"

#include <cmath>
#include <cstdio>

#include "config.h"

namespace ui {
namespace {
constexpr int kTenths = 10;
constexpr int kMinutesPerHour = 60;

std::string twoDigits(int value) {
    char buffer[4];
    std::snprintf(buffer, sizeof(buffer), "%02d", value);
    return buffer;
}
}  // namespace

std::string formatClock(timeutil::UtcSeconds utc) {
    const timeutil::CivilTime local = timeutil::toStockholm(utc);
    return twoDigits(local.hour) + ":" + twoDigits(local.minute);
}

std::string formatHour(int hour) {
    return twoDigits(hour) + ":00";
}

std::string formatMinutes(const bus::DepartureRow& row) {
    if (row.isNow) {
        return config::text::kNow;
    }
    return std::to_string(row.minutes) + " " + config::text::kMinutes;
}

std::string formatTemperature(int celsius) {
    return std::to_string(celsius) + config::text::kDegree;
}

std::string formatOneDecimal(float value) {
    // Integer arithmetic after rounding avoids locale-dependent printf output.
    const long tenths = std::lround(value * kTenths);
    const long whole = std::labs(tenths) / kTenths;
    const long fraction = std::labs(tenths) % kTenths;
    const std::string sign = tenths < 0 ? "-" : "";
    return sign + std::to_string(whole) + config::text::kDecimalSeparator +
           std::to_string(fraction);
}

std::string formatWhole(float value) {
    return std::to_string(std::lround(value));
}

std::string formatAge(int64_t seconds) {
    const int64_t minutes = seconds / timeutil::kSecondsPerMinute;
    if (minutes < kMinutesPerHour) {
        return std::to_string(minutes) + " " + config::text::kMinutes;
    }
    return std::to_string(minutes / kMinutesPerHour) + " " + config::text::kHoursShort;
}

std::string formatStatus(timeutil::UtcSeconds fetchedAt, timeutil::UtcSeconds now, bool offline) {
    const std::string updated =
        std::string(config::text::kUpdatedPrefix) + " " + formatClock(fetchedAt);
    if (!offline) {
        return updated;
    }
    return std::string(config::text::kOffline) + config::text::kStatusSeparator + updated + " (" +
           formatAge(now - fetchedAt) + " " + config::text::kAgoSuffix + ")";
}

}  // namespace ui
