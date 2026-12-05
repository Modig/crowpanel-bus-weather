// wifi_network — see header.
#include "platform/wifi_network.h"

#include <WiFi.h>

#include <cstring>

#include "app/log.h"
#include "config.h"

#if __has_include("secrets.h")
#include "secrets.h"
#define HAVE_SECRETS_H 1
#else
#define HAVE_SECRETS_H 0
#endif

namespace platform {
namespace {
constexpr char kTag[] = "wifi";
constexpr uint32_t kStatusPollMs = 50;
}  // namespace

WifiNetwork::WifiNetwork() {
#if HAVE_SECRETS_H
    std::strncpy(ssid_, SECRET_WIFI_SSID, sizeof(ssid_) - 1);
    std::strncpy(password_, SECRET_WIFI_PASSWORD, sizeof(password_) - 1);
#endif
}

bool WifiNetwork::hasCredentials() const {
    return ssid_[0] != '\0';
}

bool WifiNetwork::connect() {
    if (!hasCredentials()) {
        LOG_WARN(kTag, "no credentials configured");
        return false;
    }
    const uint32_t start = millis();
    WiFi.persistent(false);  // don't wear flash by re-saving credentials
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid_, password_);
    while (WiFi.status() != WL_CONNECTED) {
        if (millis() - start > config::network::kWifiConnectTimeoutMs) {
            LOG_WARN(kTag, "connect timed out after %u ms",
                     static_cast<unsigned>(config::network::kWifiConnectTimeoutMs));
            disconnect();
            return false;
        }
        delay(kStatusPollMs);
    }
    LOG_INFO(kTag, "connected in %u ms, RSSI %d dBm", static_cast<unsigned>(millis() - start),
             WiFi.RSSI());
    return true;
}

void WifiNetwork::disconnect() {
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    LOG_DEBUG(kTag, "radio off");
}

}  // namespace platform
