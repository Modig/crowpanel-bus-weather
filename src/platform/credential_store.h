// credential_store — Wi-Fi SSID and password in NVS (flash), written by the
// provisioning portal. Survives power loss and firmware updates.
#pragma once

#include <cstddef>

namespace platform {

// Copies the stored credentials into the buffers; false if none are stored.
bool loadCredentials(char* ssid, std::size_t ssidSize, char* password, std::size_t passwordSize);
void saveCredentials(const char* ssid, const char* password);

}  // namespace platform
