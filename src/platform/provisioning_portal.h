// provisioning_portal — the Wi-Fi setup portal (WiFiManager): an open access
// point "BusDisplay-Setup" with a captive web page at 192.168.4.1 where the
// user picks a network and enters the password.
#pragma once

namespace platform {

// Blocks until the user has saved working credentials (stored in NVS,
// returns true) or the portal timed out (returns false). The radio is off
// again afterwards.
bool runProvisioningPortal();

}  // namespace platform
