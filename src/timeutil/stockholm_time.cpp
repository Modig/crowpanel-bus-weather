// stockholm_time — see header. Calendar arithmetic follows Howard Hinnant's
// public-domain "days_from_civil" algorithms, valid for the proleptic Gregorian
// calendar.
#include "timeutil/stockholm_time.h"

#include <cctype>

namespace timeutil {
namespace {

constexpr int64_t kStandardOffset = 1 * kSecondsPerHour;  // CET
constexpr int64_t kSummerOffset = 2 * kSecondsPerHour;    // CEST
// Both switches happen at 01:00 UTC across the EU.
constexpr int64_t kSwitchSecondOfDayUtc = 1 * kSecondsPerHour;
constexpr int kMarch = 3;
constexpr int kOctober = 10;
constexpr int kDaysInMarchAndOctober = 31;
constexpr int kDaysPerWeek = 7;
// 1970-01-01 was a Thursday; with Sunday = 0 that is weekday 4.
constexpr int kEpochWeekday = 4;

int64_t daysFromCivil(int64_t y, int m, int d) {
    y -= m <= 2;
    const int64_t era = (y >= 0 ? y : y - 399) / 400;
    const int64_t yoe = y - era * 400;
    const int64_t doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    const int64_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

int weekdayFromDays(int64_t days) {
    const int64_t w = (days + kEpochWeekday) % kDaysPerWeek;
    return static_cast<int>(w >= 0 ? w : w + kDaysPerWeek);
}

// UTC instant of the summer-time switch in the given month (March/October).
UtcSeconds switchInstant(int year, int month) {
    const int64_t lastDay = daysFromCivil(year, month, kDaysInMarchAndOctober);
    const int64_t lastSunday = lastDay - weekdayFromDays(lastDay);
    return lastSunday * kSecondsPerDay + kSwitchSecondOfDayUtc;
}

int64_t floorDiv(int64_t a, int64_t b) {
    const int64_t q = a / b;
    return (a % b != 0 && (a < 0) != (b < 0)) ? q - 1 : q;
}

// Reads exactly `count` digits; returns false if any is missing.
bool readDigits(const char*& p, int count, int& out) {
    out = 0;
    for (int i = 0; i < count; ++i) {
        if (!std::isdigit(static_cast<unsigned char>(*p))) {
            return false;
        }
        out = out * 10 + (*p - '0');
        ++p;
    }
    return true;
}

bool expect(const char*& p, char c) {
    if (*p != c) {
        return false;
    }
    ++p;
    return true;
}

bool isValid(const CivilTime& t) {
    return t.month >= 1 && t.month <= 12 && t.day >= 1 && t.day <= 31 && t.hour >= 0 &&
           t.hour <= 23 && t.minute >= 0 && t.minute <= 59 && t.second >= 0 && t.second <= 60;
}

}  // namespace

UtcSeconds utcFromCivil(const CivilTime& c) {
    return daysFromCivil(c.year, c.month, c.day) * kSecondsPerDay + c.hour * kSecondsPerHour +
           c.minute * kSecondsPerMinute + c.second;
}

CivilTime civilFromUtc(UtcSeconds utc) {
    const int64_t days = floorDiv(utc, kSecondsPerDay);
    const int64_t secondOfDay = utc - days * kSecondsPerDay;

    const int64_t z = days + 719468;
    const int64_t era = (z >= 0 ? z : z - 146096) / 146097;
    const int64_t doe = z - era * 146097;
    const int64_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const int64_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const int64_t mp = (5 * doy + 2) / 153;
    const int day = static_cast<int>(doy - (153 * mp + 2) / 5 + 1);
    const int month = static_cast<int>(mp < 10 ? mp + 3 : mp - 9);
    const int year = static_cast<int>(yoe + era * 400 + (month <= 2));

    return CivilTime{year,
                     month,
                     day,
                     static_cast<int>(secondOfDay / kSecondsPerHour),
                     static_cast<int>((secondOfDay % kSecondsPerHour) / kSecondsPerMinute),
                     static_cast<int>(secondOfDay % kSecondsPerMinute)};
}

bool isStockholmSummerTime(UtcSeconds utc) {
    const int year = civilFromUtc(utc).year;
    return utc >= switchInstant(year, kMarch) && utc < switchInstant(year, kOctober);
}

CivilTime toStockholm(UtcSeconds utc) {
    return civilFromUtc(utc + (isStockholmSummerTime(utc) ? kSummerOffset : kStandardOffset));
}

UtcSeconds fromStockholm(const CivilTime& local) {
    const UtcSeconds wall = utcFromCivil(local);
    const UtcSeconds asSummer = wall - kSummerOffset;
    const UtcSeconds asStandard = wall - kStandardOffset;
    if (isStockholmSummerTime(asSummer)) {
        return asSummer;  // also covers the first of two October occurrences
    }
    // Either a normal winter time or a wall time inside the March gap; both
    // are interpreted as standard time.
    return asStandard;
}

std::optional<UtcSeconds> parseTimestamp(const char* text) {
    if (text == nullptr) {
        return std::nullopt;
    }
    const char* p = text;
    CivilTime t{};
    if (!readDigits(p, 4, t.year) || !expect(p, '-') || !readDigits(p, 2, t.month) ||
        !expect(p, '-') || !readDigits(p, 2, t.day) || !expect(p, 'T') ||
        !readDigits(p, 2, t.hour) || !expect(p, ':') || !readDigits(p, 2, t.minute) ||
        !expect(p, ':') || !readDigits(p, 2, t.second) || !isValid(t)) {
        return std::nullopt;
    }
    if (*p == '.') {  // fractional seconds: ignored, we only need whole seconds
        ++p;
        while (std::isdigit(static_cast<unsigned char>(*p))) {
            ++p;
        }
    }
    if (*p == '\0') {
        return fromStockholm(t);
    }
    if (*p == 'Z' && p[1] == '\0') {
        return utcFromCivil(t);
    }
    if (*p == '+' || *p == '-') {
        const int sign = (*p == '+') ? 1 : -1;
        ++p;
        int offH = 0;
        int offM = 0;
        if (!readDigits(p, 2, offH) || !expect(p, ':') || !readDigits(p, 2, offM) ||
            *p != '\0') {
            return std::nullopt;
        }
        return utcFromCivil(t) - sign * (offH * kSecondsPerHour + offM * kSecondsPerMinute);
    }
    return std::nullopt;
}

}  // namespace timeutil
