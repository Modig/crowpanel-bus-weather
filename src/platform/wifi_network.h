// wifi_network — INetwork on the ESP32 Wi-Fi radio. The radio is fully
// powered down between fetches.
#pragma once

#include "app/interfaces.h"
#include "app/persistence.h"

namespace platform {

class WifiNetwork : public app::INetwork {
  public:
    // Credentials: NVS (written by the provisioning portal, M8) or, during
    // development, include/secrets.h. hasCredentials() is false if neither.
    WifiNetwork();
    bool hasCredentials() const;
    // Where to remember the access point between deep sleeps (RTC memory).
    void setCache(app::WifiCache* cache) { cache_ = cache; }
    bool connect() override;
    void disconnect() override;

  private:
    bool waitForConnection(uint32_t start, uint32_t timeoutMs);

    // 802.11 limits: SSID up to 32 bytes, WPA2 passphrase up to 64, plus NUL.
    static constexpr int kMaxSsid = 32;
    static constexpr int kMaxPassword = 64;
    char ssid_[kMaxSsid + 1] = {};
    char password_[kMaxPassword + 1] = {};
    app::WifiCache* cache_ = nullptr;
};

}  // namespace platform
