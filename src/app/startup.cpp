// startup — see header.
#include "app/startup.h"

namespace app {

StartupAction decideStartup(bool exitHeldLong, bool hasCredentials) {
    if (exitHeldLong || !hasCredentials) {
        return StartupAction::Provision;
    }
    return StartupAction::RunCycle;
}

}  // namespace app
