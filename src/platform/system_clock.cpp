// system_clock — see header.
#include "platform/system_clock.h"

#include <Arduino.h>
#include <esp_sntp.h>

#include <ctime>

#include "app/log.h"
#include "config.h"

namespace platform {
namespace {
constexpr char kTag[] = "clock";
// Anything before this means "never set" (the ESP32 starts at 1970).
constexpr time_t kEarliestValidTime = 1767225600;  // 2026-01-01T00:00:00Z
constexpr uint32_t kSyncPollMs = 50;
}  // namespace

std::optional<timeutil::UtcSeconds> SystemClock::now() {
    const time_t t = time(nullptr);
    if (t < kEarliestValidTime) {
        return std::nullopt;
    }
    return static_cast<timeutil::UtcSeconds>(t);
}

bool SystemClock::sync() {
    // UTC only: all time-zone handling is done by timeutil.
    configTime(0, 0, config::network::kNtpServer1, config::network::kNtpServer2);
    const uint32_t start = millis();
    while (sntp_get_sync_status() != SNTP_SYNC_STATUS_COMPLETED) {
        if (millis() - start > config::network::kNtpTimeoutMs) {
            LOG_WARN(kTag, "NTP timed out");
            return false;
        }
        delay(kSyncPollMs);
    }
    LOG_INFO(kTag, "NTP synced in %u ms", static_cast<unsigned>(millis() - start));
    return now().has_value();
}

}  // namespace platform
