// app — one wake cycle: decide (scheduler) → fetch what is due (Wi-Fi on only
// for that) → build the view → refresh the e-paper only if the view changed.
//
// All state that must survive between cycles is in AppState, so the same
// code works whether the device stays awake (M6) or deep-sleeps (M7).
#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include "app/interfaces.h"
#include "app/refresh_policy.h"
#include "app/scheduler.h"
#include "ui/views.h"

namespace app {

struct BusData {
    std::vector<bus::Departure> departures;
    std::vector<bus::Deviation> deviations;  // all train messages; filtered at render time
    std::optional<timeutil::UtcSeconds> fetchedAt;
    bool lastFetchFailed = false;
};

struct WeatherData {
    std::vector<weather::HourlyForecast> steps;
    std::optional<timeutil::UtcSeconds> fetchedAt;
    bool lastFetchFailed = false;
};

struct AppState {
    SchedulerState scheduler;
    BusData bus;
    WeatherData weather;
    RefreshState refresh;
    std::optional<ui::ScreenView> shown;  // what the panel currently shows
    std::optional<timeutil::UtcSeconds> lastTimeSync;
};

struct CycleResult {
    uint32_t sleepSeconds = 0;
    Refresh refresh = Refresh::None;
};

class App {
  public:
    App(INetwork& network, IDataSource& data, IClock& clock, IDisplay& display);

    CycleResult runCycle(AppState& state, const WakeEvent& event);

    // Shows a full-screen message (e.g. Wi-Fi setup) outside the normal cycle.
    void showMessage(AppState& state, const ui::MessageView& message);

  private:
    // True when the clock is set; connects for NTP if it isn't. `connected`
    // tells the caller whether it must disconnect afterwards.
    bool ensureClock(AppState& state, bool& connected);
    void fetch(AppState& state, const Plan& plan, timeutil::UtcSeconds now, bool& connected);
    ui::ScreenView buildView(const AppState& state, Mode mode, timeutil::UtcSeconds now) const;
    Refresh show(AppState& state, const ui::ScreenView& view, bool modeChanged);

    INetwork& network_;
    IDataSource& data_;
    IClock& clock_;
    IDisplay& display_;
};

}  // namespace app
