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

bool networkAllowed(const SchedulerState& state, UtcSeconds now) {
    return !state.retryAt || now >= *state.retryAt;
}

}  // namespace

uint32_t retryDelaySeconds(int failures) {
    constexpr int kSteps =
        sizeof(timing::kRetryBackoffSeconds) / sizeof(timing::kRetryBackoffSeconds[0]);
    const int index = std::clamp(failures - 1, 0, kSteps - 1);
    return timing::kRetryBackoffSeconds[index];
}

Plan planCycle(SchedulerState& state, const WakeEvent& event, UtcSeconds now) {
    const Mode before = state.mode;
    applyEvent(state, event, now);
    // A button press always tries: the user wants fresh data now, and presses
    // are too rare to drain the battery. Timer wakes respect the backoff.
    const bool allowed = event.kind == WakeEvent::Kind::ButtonPress || networkAllowed(state, now);

    Plan plan;
    plan.mode = state.mode;
    plan.modeChanged = event.kind == WakeEvent::Kind::PowerOn || state.mode != before;
    if (state.mode == Mode::Bus) {
        // Even without a fetch the screen updates: minutes are recomputed
        // from the stored departure times on every wake.
        plan.fetchBus = allowed;
        plan.fetchDeviations = allowed && deviationsDue(state, now);
        plan.nextWake = std::min<UtcSeconds>(now + timing::kBusRefreshSeconds, state.busSessionEnd);
    } else {
        const bool due = weatherDue(state, now);
        plan.fetchWeather = allowed && due;
        plan.nextWake = nextWeatherWake(now);
        if (due && !allowed) {
            plan.nextWake = std::min(plan.nextWake, *state.retryAt);  // retry before the hour
        }
    }
    return plan;
}

void recordFetches(SchedulerState& state, const Plan& plan, UtcSeconds now,
                   const FetchOutcome& outcome) {
    if (!plan.needsNetwork()) {
        return;
    }
    if (plan.fetchDeviations && outcome.deviations) {
        state.lastDeviationFetch = now;
    }
    if (plan.fetchWeather && outcome.weather) {
        state.lastWeatherFetch = now;
    }
    const bool failed = (plan.fetchBus && !outcome.bus) ||
                        (plan.fetchDeviations && !outcome.deviations) ||
                        (plan.fetchWeather && !outcome.weather);
    if (failed) {
        ++state.consecutiveFailures;
        state.retryAt = now + retryDelaySeconds(state.consecutiveFailures);
    } else {
        state.consecutiveFailures = 0;
        state.retryAt.reset();
    }
}

}  // namespace app
