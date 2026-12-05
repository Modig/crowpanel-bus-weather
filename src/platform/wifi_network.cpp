// wifi_network — see header.
#include "platform/wifi_network.h"

#include <WiFi.h>

#include <cstring>

#include "app/log.h"
#include "config.h"
#include "platform/credential_store.h"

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
    if (loadCredentials(ssid_, sizeof(ssid_), password_, sizeof(password_))) {
        LOG_DEBUG(kTag, "using credentials from NVS");
        return;
    }
#if HAVE_SECRETS_H
    // Development fallback, only when nothing has been provisioned.
    std::strncpy(ssid_, SECRET_WIFI_SSID, sizeof(ssid_) - 1);
    std::strncpy(password_, SECRET_WIFI_PASSWORD, sizeof(password_) - 1);
    LOG_DEBUG(kTag, "using credentials from secrets.h");
#endif
}

bool WifiNetwork::hasCredentials() const {
    return ssid_[0] != '\0';
}

bool WifiNetwork::waitForConnection(uint32_t start, uint32_t timeoutMs) {
    while (WiFi.status() != WL_CONNECTED) {
        if (millis() - start > timeoutMs) {
            return false;
        }
        delay(kStatusPollMs);
    }
    return true;
}

bool WifiNetwork::connect() {
    if (!hasCredentials()) {
        LOG_WARN(kTag, "no credentials configured");
        return false;
    }
    setCpuFrequencyMhz(config::power::kCpuMhzNetwork);
    const uint32_t start = millis();
    WiFi.persistent(false);  // don't wear flash by re-saving credentials
    WiFi.mode(WIFI_STA);

    bool connected = false;
    if (cache_ != nullptr && cache_->valid) {
        // Known access point and channel: no scan needed.
        WiFi.begin(ssid_, password_, cache_->channel, cache_->bssid, true);
        connected = waitForConnection(start, config::network::kWifiFastConnectTimeoutMs);
        if (!connected) {
            LOG_INFO(kTag, "cached access point failed, scanning");
            cache_->valid = false;
            WiFi.disconnect();
        }
    }
    if (!connected) {
        WiFi.begin(ssid_, password_);
        connected = waitForConnection(start, config::network::kWifiConnectTimeoutMs);
    }
    if (!connected) {
        LOG_WARN(kTag, "connect timed out after %u ms",
                 static_cast<unsigned>(config::network::kWifiConnectTimeoutMs));
        disconnect();
        return false;
    }

    if (cache_ != nullptr) {
        std::memcpy(cache_->bssid, WiFi.BSSID(), sizeof(cache_->bssid));
        cache_->channel = WiFi.channel();
        cache_->valid = true;
    }
    LOG_INFO(kTag, "connected in %u ms, RSSI %d dBm, channel %d",
             static_cast<unsigned>(millis() - start), WiFi.RSSI(), WiFi.channel());
    return true;
}

void WifiNetwork::disconnect() {
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    setCpuFrequencyMhz(config::power::kCpuMhzIdle);
    LOG_DEBUG(kTag, "radio off");
}

}  // namespace platform
