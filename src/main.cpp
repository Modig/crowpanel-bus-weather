// main.cpp — thin start-up: wake-up → load state → run one cycle → save
// state → sleep. With deep sleep (normal use) every wake-up starts here from
// scratch; only `gPersistent` in RTC memory survives between them.
#include <Arduino.h>

#include "app/app.h"
#include "app/log.h"
#include "app/persistence.h"
#include "config.h"
#include "platform/deep_sleeper.h"
#include "platform/epaper_display.h"
#include "platform/https_data_source.h"
#include "platform/polling_sleeper.h"
#include "platform/system_clock.h"
#include "platform/wifi_network.h"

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

[[noreturn]] void runWithDeepSleep(app::App& application) {
    app::AppState state;
    const app::WakeEvent event = loadState(state, platform::wakeEventFromReset());
    const app::CycleResult result = application.runCycle(state, event);
    if (!app::saveState(state, gPersistent)) {
        LOG_ERROR("main", "state too large to save; next wake starts fresh");
    }
    platform::deepSleep(result.sleepSeconds);
}

// Debug mode: stays awake, so the serial log runs without interruptions.
[[noreturn]] void runAwake(app::App& application) {
    platform::PollingSleeper sleeper;
    app::AppState state;
    app::WakeEvent event = app::WakeEvent::powerOn();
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

    platform::WifiNetwork network;
    network.setCache(&gPersistent.wifi);
    if (!network.hasCredentials()) {
        LOG_WARN("main", "no Wi-Fi credentials: create include/secrets.h (see secrets.example.h)");
    }
    platform::HttpsDataSource dataSource;
    platform::SystemClock clock;
    platform::EpaperDisplay display;
    app::App application(network, dataSource, clock, display);

    if (config::power::kUseDeepSleep) {
        runWithDeepSleep(application);
    }
    runAwake(application);
}

void loop() {
    // Never reached: setup() either deep-sleeps or loops forever.
}
