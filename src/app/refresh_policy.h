// refresh_policy — decides whether the e-paper needs updating and how.
//
// E-paper keeps its image without power, so the cheapest refresh is none:
// we only redraw when the view actually changed. Partial refreshes are quick
// and calm but leave ghosting, so every Nth refresh (and every mode switch)
// is a full one.
#pragma once

namespace app {

enum class Refresh { None, Partial, Full };

struct RefreshState {
    bool hasPrevious = false;  // false after power-up: screen content unknown
    int partialsSinceFull = 0;
};

// Updates the counter in `state` according to the decision.
Refresh decideRefresh(RefreshState& state, bool viewChanged, bool modeChanged,
                      int maxPartialsBeforeFull);

}  // namespace app
