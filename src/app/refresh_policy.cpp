// refresh_policy — see header.
#include "app/refresh_policy.h"

namespace app {

Refresh decideRefresh(RefreshState& state, bool viewChanged, bool modeChanged,
                      int maxPartialsBeforeFull) {
    if (state.hasPrevious && !viewChanged && !modeChanged) {
        return Refresh::None;
    }
    if (!state.hasPrevious || modeChanged || state.partialsSinceFull >= maxPartialsBeforeFull) {
        state.hasPrevious = true;
        state.partialsSinceFull = 0;
        return Refresh::Full;
    }
    ++state.partialsSinceFull;
    return Refresh::Partial;
}

}  // namespace app
