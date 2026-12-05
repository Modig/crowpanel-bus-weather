// main.cpp — thin start-up: wake-up → load state → (Wi-Fi setup if asked
// for) → run one cycle → save state → sleep. With deep sleep (normal use) every wake-up starts here
// from scratch; only `gPersistent` in RTC memory survives between them.
#include <Arduino.h>

#include "app/app.h"
#include "app/log.h"
#include "app/persistence.h"
#include "app/startup.h"
#include "config.h"
#include "platform/buttons.h"
#include "platform/deep_sleeper.h"
#include "platform/epaper_display.h"
#include "platform/https_data_source.h"
#include "platform/polling_sleeper.h"
#include "platform/provisioning_portal.h"
#include "platform/system_clock.h"
#include "platform/wifi_network.h"
#include "ui/view_builder.h"

// The ONLY state that survives deep sleep (see app/persistence.h). Zeroed at
// power-up; RTC_DATA_ATTR keeps it through deep sleep.
RTC_DATA_ATTR app::PersistentState gPersistent;

namespace {

constexpr uint32_t kSerialBaud = 115200;

void serialSink(const char* line) {
    Serial.println(line);
}

// Loads the saved state; a missing or invalid one means a fresh start, which
// must begin like a power-up whatever woke us.
app::WakeEvent loadState(app::AppState& state, app::WakeEvent event) {
    if (!app::loadState(gPersistent, state)) {
        LOG_INFO("main", "no saved state, starting fresh");
        return app::WakeEvent::powerOn();
    }
    return event;
}

void save(const app::AppState& state) {
    if (!app::saveState(state, gPersistent)) {
        LOG_ERROR("main", "state too large to save; next wake starts fresh");
    }
}

// Wi-Fi setup portal. Returns normally only if the device should continue
// with its existing credentials; otherwise it restarts or sleeps.
void provision(app::App& application, app::AppState& state, platform::WifiNetwork& network) {
    application.showMessage(state, ui::buildProvisioningView());
    save(state);
    if (platform::runProvisioningPortal()) {
        gPersistent.wifi.valid = false;  // new network: forget the old access point
        LOG_INFO("main", "restarting with the new Wi-Fi settings");
        Serial.flush();
        ESP.restart();
    }
    if (!network.hasCredentials()) {
        // Nothing to fetch without Wi-Fi: sleep until someone presses a button.
        application.showMessage(state, ui::buildNoWifiView());
        save(state);
        platform::deepSleepUntilButton();
    }
}

[[noreturn]] void runWithDeepSleep(app::App& application, app::AppState& state,
                                   app::WakeEvent event) {
    const app::CycleResult result = application.runCycle(state, event);
    save(state);
    platform::deepSleep(result.sleepSeconds);
}

// Debug mode: stays awake, so the serial log runs without interruptions.
[[noreturn]] void runAwake(app::App& application, app::AppState& state, app::WakeEvent event) {
    platform::PollingSleeper sleeper;
    for (;;) {
        const app::CycleResult result = application.runCycle(state, event);
        event = sleeper.sleepFor(result.sleepSeconds);
    }
}

}  // namespace

void setup() {
    setCpuFrequencyMhz(config::power::kCpuMhzIdle);
    Serial.begin(kSerialBaud);
    logging::setSink(serialSink);
    platform::initButtons();

    platform::WifiNetwork network;
    network.setCache(&gPersistent.wifi);
    platform::HttpsDataSource dataSource;
    platform::SystemClock clock;
    platform::EpaperDisplay display;
    app::App application(network, dataSource, clock, display);

    app::AppState state;
    app::WakeEvent event = loadState(state, platform::wakeEventFromReset());

    const bool exitHeldLong =
        platform::heldFor(app::Button::Exit, config::provisioning::kHoldToProvisionMs);
    if (app::decideStartup(exitHeldLong, network.hasCredentials()) ==
        app::StartupAction::Provision) {
        LOG_INFO("main",
                 exitHeldLong ? "EXIT held: Wi-Fi setup" : "no Wi-Fi settings: Wi-Fi setup");
        provision(application, state, network);
        event = app::WakeEvent::powerOn();  // timed out, old settings: start over
    }

    if (config::power::kUseDeepSleep) {
        runWithDeepSleep(application, state, event);
    }
    runAwake(application, state, event);
}

void loop() {
    // Never reached: setup() either deep-sleeps or loops forever.
}
