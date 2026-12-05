// main.cpp — wires the ESP32 implementations to the app and runs the
// wake → decide → fetch → draw → sleep cycle forever.
#include <Arduino.h>

#include "app/app.h"
#include "app/log.h"
#include "platform/epaper_display.h"
#include "platform/https_data_source.h"
#include "platform/polling_sleeper.h"
#include "platform/system_clock.h"
#include "platform/wifi_network.h"

namespace {

constexpr uint32_t kSerialBaud = 115200;

void serialSink(const char* line) {
    Serial.println(line);
}

// Device services and app state live for the whole program.
platform::WifiNetwork network;
platform::HttpsDataSource dataSource;
platform::SystemClock systemClock;
platform::EpaperDisplay display;
app::App application(network, dataSource, systemClock, display);
app::AppState state;
app::WakeEvent nextEvent = app::WakeEvent::powerOn();

}  // namespace

void setup() {
    Serial.begin(kSerialBaud);
    logging::setSink(serialSink);
    LOG_INFO("main", "Bus & Weather display starting");
    if (!network.hasCredentials()) {
        LOG_WARN("main", "no Wi-Fi credentials: create include/secrets.h (see secrets.example.h)");
    }
}

void loop() {
    // Constructed on first use so pinMode() runs after the core is up.
    static platform::PollingSleeper sleeper;
    const app::CycleResult result = application.runCycle(state, nextEvent);
    nextEvent = sleeper.sleepFor(result.sleepSeconds);
}
