// startup — what to do right after waking: the normal cycle, or the Wi-Fi
// setup portal.
#pragma once

namespace app {

enum class StartupAction {
    RunCycle,   // normal: fetch, draw, sleep
    Provision,  // open the Wi-Fi setup portal
};

// The portal opens when EXIT was held long enough at start-up, or when there
// are no Wi-Fi credentials at all (first boot).
StartupAction decideStartup(bool exitHeldLong, bool hasCredentials);

}  // namespace app
