// scheduler — see header.
#include "app/scheduler.h"

#include <algorithm>

#include "config.h"

namespace app {
namespace {

using timeutil::UtcSeconds;
namespace timing = config::timing;

// Index of the clock hour containing t. Stockholm's UTC offset is a whole
// number of hours, so UTC hours and local hours change at the same instant.
int64_t hourIndex(UtcSeconds t) {
    return t >= 0 ? t / timeutil::kSecondsPerHour
                  : (t - timeutil::kSecondsPerHour + 1) / timeutil::kSecondsPerHour;
}

void startBusSession(SchedulerState& state, UtcSeconds now) {
    state.mode = Mode::Bus;
    state.busSessionEnd = now + timing::kBusSessionSeconds;
}

bool restartsBusMode(Button b) {
    return b == Button::Menu || b == Button::Press;
}

void applyEvent(SchedulerState& state, const WakeEvent& event, UtcSeconds now) {
    switch (event.kind) {
        case WakeEvent::Kind::PowerOn:
            startBusSession(state, now);
            return;
        case WakeEvent::Kind::ButtonPress:
            if (state.mode == Mode::Weather || restartsBusMode(event.button)) {
                startBusSession(state, now);  // any button in weather mode -> bus
            } else {
                state.mode = Mode::Weather;  // EXIT, UP or DOWN in bus mode
            }
            return;
        case WakeEvent::Kind::Timer:
            if (state.mode == Mode::Bus && now >= state.busSessionEnd) {
                state.mode = Mode::Weather;
            }
            return;
    }
}

bool weatherDue(const SchedulerState& state, UtcSeconds now) {
    return !state.lastWeatherFetch || hourIndex(*state.lastWeatherFetch) != hourIndex(now);
}

bool deviationsDue(const SchedulerState& state, UtcSeconds now) {
    return !state.lastDeviationFetch ||
           now - *state.lastDeviationFetch >= timing::kDeviationRefreshSeconds;
}

UtcSeconds nextWeatherWake(UtcSeconds now) {
    return (hourIndex(now) + 1) * timeutil::kSecondsPerHour + timing::kWeatherFetchOffsetSeconds;
}

}  // namespace

Plan planCycle(SchedulerState& state, const WakeEvent& event, UtcSeconds now) {
    const Mode before = state.mode;
    applyEvent(state, event, now);

    Plan plan;
    plan.mode = state.mode;
    plan.modeChanged = event.kind == WakeEvent::Kind::PowerOn || state.mode != before;
    if (state.mode == Mode::Bus) {
        plan.fetchBus = true;
        plan.fetchDeviations = deviationsDue(state, now);
        plan.nextWake = std::min<UtcSeconds>(now + timing::kBusRefreshSeconds, state.busSessionEnd);
    } else {
        plan.fetchWeather = weatherDue(state, now);
        plan.nextWake = nextWeatherWake(now);
    }
    return plan;
}

void recordFetches(SchedulerState& state, const Plan& plan, UtcSeconds now) {
    if (plan.fetchDeviations) {
        state.lastDeviationFetch = now;
    }
    if (plan.fetchWeather) {
        state.lastWeatherFetch = now;
    }
}

}  // namespace app
