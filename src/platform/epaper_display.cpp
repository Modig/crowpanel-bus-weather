// epaper_display — see header.
//
// We use GxEPD2's low-level epd2 API and our own framebuffer rather than its
// paged drawing: the frame is fully rendered by the pure UI code already.
// The controllers compare a "previous" RAM with a "current" RAM for partial
// refresh, and lose both when power is cut, so every partial refresh first
// loads the previous frame, then the new one.
#include "platform/epaper_display.h"

#include <GxEPD2_BW.h>
#include <SPI.h>
#include <driver/gpio.h>

#include "app/log.h"
#include "config.h"

namespace platform {
namespace {

namespace pins = config::pins;
using Panel = GxEPD2_579_GDEY0579T93;

constexpr char kTag[] = "display";
constexpr uint32_t kPowerSettleMs = 50;
constexpr uint32_t kSerialDiagnosticsOff = 0;
constexpr uint16_t kResetPulseMs = 2;
// Our canvas uses 1 = black; the controller RAM uses 1 = white.
constexpr bool kInvert = true;

// GxEPD2 objects are designed as long-lived singletons; this one lives for
// the whole program and is only touched through EpaperDisplay.
Panel& panel() {
    static Panel instance(pins::kEpdCs, pins::kEpdDc, pins::kEpdRst, pins::kEpdBusy);
    return instance;
}

void writeFrame(const ui::Canvas& canvas, bool alsoPrevious) {
    const uint8_t* data = canvas.buffer().data();
    if (alsoPrevious) {
        panel().writeImageAgain(data, 0, 0, canvas.width(), canvas.height(), kInvert);
    } else {
        panel().writeImage(data, 0, 0, canvas.width(), canvas.height(), kInvert);
    }
}

}  // namespace

void EpaperDisplay::powerOn() {
    // The power pin is held low through deep sleep; release it first.
    gpio_hold_dis(static_cast<gpio_num_t>(pins::kEpdPower));
    pinMode(pins::kEpdPower, OUTPUT);
    digitalWrite(pins::kEpdPower, HIGH);
    delay(kPowerSettleMs);
    SPI.begin(pins::kEpdSck, -1, pins::kEpdMosi, pins::kEpdCs);
    // initial=false: we decide full vs partial ourselves.
    panel().init(kSerialDiagnosticsOff, false, kResetPulseMs, false);
}

void EpaperDisplay::powerOff() {
    panel().hibernate();
    SPI.end();
    // Float the signal lines so the unpowered panel isn't fed through them,
    // then cut its power and keep the switch off through deep sleep.
    for (int pin : {pins::kEpdCs, pins::kEpdDc, pins::kEpdRst, pins::kEpdSck, pins::kEpdMosi}) {
        pinMode(pin, INPUT);
    }
    digitalWrite(pins::kEpdPower, LOW);
    gpio_hold_en(static_cast<gpio_num_t>(pins::kEpdPower));
}

void EpaperDisplay::showFull(const ui::Canvas& next) {
    const uint32_t start = millis();
    powerOn();
    writeFrame(next, true);
    panel().refresh(false);
    powerOff();
    LOG_DEBUG(kTag, "full refresh took %u ms", static_cast<unsigned>(millis() - start));
}

void EpaperDisplay::showPartial(const ui::Canvas& previous, const ui::Canvas& next) {
    const uint32_t start = millis();
    powerOn();
    writeFrame(previous, true);  // previous + current RAM = what is on screen
    writeFrame(next, false);     // current RAM = new frame
    panel().refresh(true);
    powerOff();
    LOG_DEBUG(kTag, "partial refresh took %u ms", static_cast<unsigned>(millis() - start));
}

}  // namespace platform
