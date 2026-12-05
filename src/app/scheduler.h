// scheduler — the app's state machine. Given why the device woke up and the
// current time, it decides which mode to show, what to fetch, and when to
// wake up next. Pure logic; every rule of the controls table lives here.
//
//   Input        | In bus mode                  | In weather mode
//   -------------+------------------------------+-----------------------------
//   MENU, PRESS  | restart bus mode (10 min)    | bus mode for 10 min
//   EXIT         | weather mode                 | bus mode for 10 min
//   UP, DOWN     | weather mode                 | bus mode for 10 min
//   power-up     | bus mode for 10 min
//   timer        | bus refresh every 30 s; after 10 min -> weather mode
//                | weather refresh just after every full hour
#pragma once

#include <cstdint>
#include <optional>

#include "timeutil/stockholm_time.h"

namespace app {

enum class Mode : uint8_t { Bus, Weather };

enum class Button : uint8_t { Exit, Menu, Up, Down, Press };

struct WakeEvent {
    enum class Kind : uint8_t { PowerOn, Timer, ButtonPress };
    Kind kind = Kind::PowerOn;
    Button button = Button::Menu;  // only meaningful for ButtonPress

    static WakeEvent powerOn() { return {Kind::PowerOn, Button::Menu}; }
    static WakeEvent timer() { return {Kind::Timer, Button::Menu}; }
    static WakeEvent pressed(Button b) { return {Kind::ButtonPress, b}; }
};

struct SchedulerState {
    Mode mode = Mode::Bus;
    timeutil::UtcSeconds busSessionEnd = 0;
    // Times of the last *successful* fetches; a failed source stays due.
    std::optional<timeutil::UtcSeconds> lastDeviationFetch;
    std::optional<timeutil::UtcSeconds> lastWeatherFetch;
    // Retry backoff: after a failed network cycle nothing is fetched before
    // retryAt, so a broken Wi-Fi doesn't drain the battery with a connect
    // attempt on every wake.
    int consecutiveFailures = 0;
    std::optional<timeutil::UtcSeconds> retryAt;
};

// Which of the planned fetches succeeded.
struct FetchOutcome {
    bool bus = true;
    bool deviations = true;
    bool weather = true;
};

struct Plan {
    Mode mode = Mode::Bus;
    bool modeChanged = false;  // also true on power-up: forces a full refresh
    bool fetchBus = false;
    bool fetchDeviations = false;
    bool fetchWeather = false;
    timeutil::UtcSeconds nextWake = 0;

    bool needsNetwork() const { return fetchBus || fetchDeviations || fetchWeather; }
};

// Applies the event to the state (mode, bus session) and returns the plan for
// this wake cycle. Call recordFetches() after fetching.
Plan planCycle(SchedulerState& state, const WakeEvent& event, timeutil::UtcSeconds now);

// Records the outcome of a plan's fetches: successes update the fetch times,
// any failure extends the retry backoff, a fully successful cycle resets it.
void recordFetches(SchedulerState& state, const Plan& plan, timeutil::UtcSeconds now,
                   const FetchOutcome& outcome);

// Seconds to wait before retrying after `failures` consecutive failed cycles.
uint32_t retryDelaySeconds(int failures);

}  // namespace app
