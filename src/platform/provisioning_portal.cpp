// provisioning_portal — see header.
#include "platform/provisioning_portal.h"

#include <WiFi.h>
#include <WiFiManager.h>

#include "app/log.h"
#include "config.h"
#include "platform/credential_store.h"

namespace platform {
namespace {
constexpr char kTag[] = "wifi";
}

bool runProvisioningPortal() {
    setCpuFrequencyMhz(config::power::kCpuMhzNetwork);
    WiFi.mode(WIFI_STA);
    WiFiManager manager;
    manager.setDebugOutput(false);
    manager.setConfigPortalTimeout(config::provisioning::kPortalTimeoutSeconds);
    LOG_INFO(kTag, "setup portal open: join \"%s\", browse to 192.168.4.1",
             config::provisioning::kAccessPointName);

    const bool connected = manager.startConfigPortal(config::provisioning::kAccessPointName);
    if (connected) {
        // WiFiManager only returns true after connecting with the new
        // credentials, so these are known to work.
        saveCredentials(WiFi.SSID().c_str(), WiFi.psk().c_str());
        LOG_INFO(kTag, "credentials for \"%s\" saved", WiFi.SSID().c_str());
    } else {
        LOG_WARN(kTag, "setup portal timed out");
    }
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    setCpuFrequencyMhz(config::power::kCpuMhzIdle);
    return connected;
}

}  // namespace platform
