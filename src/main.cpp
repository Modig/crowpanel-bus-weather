// main.cpp — temporary M1 placeholder: proves the firmware builds against the
// shared config.h. Replaced by the wake → decide → run → sleep flow in M6.
#include <Arduino.h>
#include <GxEPD2_BW.h>
#include <SPI.h>

#include <Fonts/FreeSansBold24pt7b.h>

#include "config.h"

namespace {
namespace pins = config::pins;

GxEPD2_BW<GxEPD2_579_GDEY0579T93, GxEPD2_579_GDEY0579T93::HEIGHT> display(
    GxEPD2_579_GDEY0579T93(pins::kEpdCs, pins::kEpdDc, pins::kEpdRst, pins::kEpdBusy));

constexpr uint32_t kSerialBaud = 115200;
constexpr uint32_t kPanelPowerSettleMs = 50;
constexpr char kMessage[] = "Tobbe Rulez";
}  // namespace

void setup() {
    Serial.begin(kSerialBaud);

    pinMode(pins::kEpdPower, OUTPUT);
    digitalWrite(pins::kEpdPower, HIGH);
    delay(kPanelPowerSettleMs);

    SPI.begin(pins::kEpdSck, -1, pins::kEpdMosi, pins::kEpdCs);
    display.init(kSerialBaud, true, 2, false);
    display.setRotation(0);
    display.setFont(&FreeSansBold24pt7b);
    display.setTextColor(GxEPD_BLACK);

    int16_t x1, y1;
    uint16_t w, h;
    display.getTextBounds(kMessage, 0, 0, &x1, &y1, &w, &h);
    const int16_t x = (display.width() - w) / 2 - x1;
    const int16_t y = (display.height() - h) / 2 - y1;

    display.setFullWindow();
    display.firstPage();
    do {
        display.fillScreen(GxEPD_WHITE);
        display.setCursor(x, y);
        display.print(kMessage);
    } while (display.nextPage());

    display.hibernate();
    Serial.println("[display] placeholder drawn");
}

void loop() {}
