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
    // Times of the last fetch *attempts* (successful or not), so a failing
    // source is not retried on every wake.
    std::optional<timeutil::UtcSeconds> lastDeviationFetch;
    std::optional<timeutil::UtcSeconds> lastWeatherFetch;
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

// Remembers the fetch attempts made for a plan.
void recordFetches(SchedulerState& state, const Plan& plan, timeutil::UtcSeconds now);

}  // namespace app
