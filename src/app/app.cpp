// app — see header.
#include "app/app.h"

#include "app/log.h"
#include "config.h"
#include "ui/screens/screens.h"
#include "ui/view_builder.h"

namespace app {
namespace {

using timeutil::UtcSeconds;

constexpr char kTag[] = "app";

uint32_t secondsUntil(UtcSeconds target, UtcSeconds now) {
    return target > now ? static_cast<uint32_t>(target - now) : 0;
}

ui::Canvas renderToCanvas(const ui::ScreenView& view) {
    ui::Canvas canvas(config::display::kWidth, config::display::kHeight);
    ui::drawScreen(canvas, view);
    return canvas;
}

}  // namespace

App::App(INetwork& network, IDataSource& data, IClock& clock, IDisplay& display)
    : network_(network), data_(data), clock_(clock), display_(display) {}

bool App::ensureClock(AppState& state, bool& connected) {
    if (clock_.now()) {
        return true;
    }
    LOG_INFO(kTag, "clock not set, connecting for NTP");
    connected = connected || network_.connect();
    if (connected && clock_.sync()) {
        state.lastTimeSync = clock_.now();
    }
    return clock_.now().has_value();
}

void App::fetch(AppState& state, const Plan& plan, UtcSeconds now, bool& connected) {
    if (!plan.needsNetwork()) {
        return;
    }
    connected = connected || network_.connect();
    if (connected && (!state.lastTimeSync ||
                      now - *state.lastTimeSync >= config::timing::kTimeSyncIntervalSeconds)) {
        if (clock_.sync()) {
            state.lastTimeSync = now;
        }
    }

    FetchOutcome outcome;
    if (plan.fetchBus) {
        auto departures = connected ? data_.fetchDepartures() : std::nullopt;
        outcome.bus = departures.has_value();
        state.bus.lastFetchFailed = !departures;
        if (departures) {
            state.bus.departures = std::move(*departures);
            state.bus.fetchedAt = now;
        }
        LOG_INFO("bus", "%s, %u departures", departures ? "ok" : "FAILED",
                 static_cast<unsigned>(state.bus.departures.size()));
    }
    if (plan.fetchDeviations) {
        auto deviations = connected ? data_.fetchDeviations() : std::nullopt;
        outcome.deviations = deviations.has_value();
        if (deviations) {
            // Keep only messages that could ever be shown: few enough to
            // survive deep sleep in RTC memory.
            state.bus.deviations =
                bus::filterRelevant(*deviations, bus::disturbanceCriteriaFromConfig());
        }
        LOG_INFO("bus", "deviations %s, %u relevant", deviations ? "ok" : "FAILED",
                 static_cast<unsigned>(state.bus.deviations.size()));
    }
    if (plan.fetchWeather) {
        auto forecast = connected ? data_.fetchForecast() : std::nullopt;
        outcome.weather = forecast.has_value();
        state.weather.lastFetchFailed = !forecast;
        if (forecast) {
            state.weather.steps = std::move(*forecast);
            state.weather.fetchedAt = now;
        }
        LOG_INFO("weather", "%s, %u steps", forecast ? "ok" : "FAILED",
                 static_cast<unsigned>(state.weather.steps.size()));
    }
    recordFetches(state.scheduler, plan, now, outcome);
    if (state.scheduler.retryAt) {
        LOG_WARN(kTag, "fetch failed %d time(s) in a row, next attempt in %u s",
                 state.scheduler.consecutiveFailures,
                 static_cast<unsigned>(*state.scheduler.retryAt - now));
    }
}

ui::ScreenView App::buildView(const AppState& state, Mode mode, UtcSeconds now) const {
    if (mode == Mode::Weather) {
        const ui::WeatherInput input{state.weather.steps, state.weather.fetchedAt,
                                     state.weather.lastFetchFailed};
        return ui::ScreenView::of(ui::buildWeatherView(input, now));
    }
    const auto disturbance =
        bus::selectDisturbance(state.bus.deviations, now, bus::disturbanceCriteriaFromConfig());
    const ui::BusInput input{state.bus.departures, state.bus.fetchedAt, state.bus.lastFetchFailed,
                             disturbance ? disturbance->header : ""};
    return ui::ScreenView::of(ui::buildBusView(input, now, ui::busRowCapacity()));
}

Refresh App::show(AppState& state, const ui::ScreenView& view, bool modeChanged) {
    const bool changed = !state.shown || *state.shown != view;
    // A different kind of screen (e.g. message -> bus) is redrawn completely.
    const bool kindChanged = state.shown && state.shown->kind != view.kind;
    const Refresh refresh = decideRefresh(state.refresh, changed, modeChanged || kindChanged,
                                          config::refresh::kPartialRefreshesBeforeFull);
    if (refresh == Refresh::Full) {
        display_.showFull(renderToCanvas(view));
    } else if (refresh == Refresh::Partial) {
        // The previous frame is re-rendered from the previous view instead of
        // being kept around: rendering is deterministic, and a view is far
        // smaller than a 27 KB frame (this matters once state lives in RTC RAM).
        display_.showPartial(renderToCanvas(*state.shown), renderToCanvas(view));
    }
    LOG_INFO("display", "%s",
             refresh == Refresh::Full      ? "full refresh"
             : refresh == Refresh::Partial ? "partial refresh"
                                           : "unchanged, no refresh");
    state.shown = view;
    return refresh;
}

void App::showMessage(AppState& state, const ui::MessageView& message) {
    // Counted as a mode change: always a full refresh, and the next bus or
    // weather screen will be one too.
    show(state, ui::ScreenView::of(message), true);
}

CycleResult App::runCycle(AppState& state, const WakeEvent& event) {
    bool connected = false;
    CycleResult result;
    if (!ensureClock(state, connected)) {
        LOG_WARN(kTag, "no time yet, retrying in %u s",
                 static_cast<unsigned>(config::timing::kNoClockRetrySeconds));
        if (connected) {
            network_.disconnect();
        }
        state.bus.lastFetchFailed = true;
        result.refresh = show(state,
                              ui::ScreenView::of(ui::buildBusView({{}, std::nullopt, true, ""}, 0,
                                                                  ui::busRowCapacity())),
                              !state.shown.has_value());
        result.sleepSeconds = config::timing::kNoClockRetrySeconds;
        return result;
    }

    const UtcSeconds now = *clock_.now();
    const Plan plan = planCycle(state.scheduler, event, now);
    LOG_INFO(kTag, "mode %s%s, fetch bus=%d deviations=%d weather=%d",
             plan.mode == Mode::Bus ? "bus" : "weather", plan.modeChanged ? " (changed)" : "",
             plan.fetchBus, plan.fetchDeviations, plan.fetchWeather);

    fetch(state, plan, now, connected);
    if (connected) {
        network_.disconnect();
    }

    const UtcSeconds renderTime = clock_.now().value_or(now);
    result.refresh = show(state, buildView(state, plan.mode, renderTime), plan.modeChanged);
    result.sleepSeconds = secondsUntil(plan.nextWake, clock_.now().value_or(renderTime));
    LOG_INFO(kTag, "next wake in %u s", static_cast<unsigned>(result.sleepSeconds));
    return result;
}

}  // namespace app
