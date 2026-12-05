// credential_store — see header.
#include "platform/credential_store.h"

#include <Preferences.h>

namespace platform {
namespace {
constexpr char kNamespace[] = "wifi";
constexpr char kSsidKey[] = "ssid";
constexpr char kPasswordKey[] = "pass";
constexpr bool kReadOnly = true;
}  // namespace

bool loadCredentials(char* ssid, std::size_t ssidSize, char* password, std::size_t passwordSize) {
    Preferences prefs;
    if (!prefs.begin(kNamespace, kReadOnly)) {
        return false;  // namespace doesn't exist yet: never provisioned
    }
    const std::size_t ssidLength = prefs.getString(kSsidKey, ssid, ssidSize);
    prefs.getString(kPasswordKey, password, passwordSize);
    prefs.end();
    return ssidLength > 0 && ssid[0] != '\0';
}

void saveCredentials(const char* ssid, const char* password) {
    Preferences prefs;
    prefs.begin(kNamespace, !kReadOnly);
    prefs.putString(kSsidKey, ssid);
    prefs.putString(kPasswordKey, password);
    prefs.end();
}

}  // namespace platform
