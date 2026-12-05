// interfaces — the hardware-facing services the app needs, as small
// interfaces. src/platform/ implements them for the ESP32; tests use fakes.
#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include "app/scheduler.h"
#include "bus/departure.h"
#include "bus/deviations.h"
#include "ui/canvas/canvas.h"
#include "weather/forecast.h"

namespace app {

// Wi-Fi: on only while fetching.
class INetwork {
  public:
    virtual ~INetwork() = default;
    virtual bool connect() = 0;     // false after the configured timeout
    virtual void disconnect() = 0;  // and power the radio down
};

// Fetches and parses one API each; nothing on any failure (HTTP, timeout,
// invalid JSON). Only called while the network is connected.
class IDataSource {
  public:
    virtual ~IDataSource() = default;
    virtual std::optional<std::vector<bus::Departure>> fetchDepartures() = 0;
    virtual std::optional<std::vector<bus::Deviation>> fetchDeviations() = 0;
    virtual std::optional<std::vector<weather::HourlyForecast>> fetchForecast() = 0;
};

class IClock {
  public:
    virtual ~IClock() = default;
    // Nothing until the time has been set at least once (via NTP).
    virtual std::optional<timeutil::UtcSeconds> now() = 0;
    // NTP; only called while the network is connected.
    virtual bool sync() = 0;
};

class IDisplay {
  public:
    virtual ~IDisplay() = default;
    virtual void showFull(const ui::Canvas& next) = 0;
    // `previous` must be what the panel currently shows: partial refresh
    // drives only the pixels that differ.
    virtual void showPartial(const ui::Canvas& previous, const ui::Canvas& next) = 0;
};

// Waits until the next scheduled wake or a button press, whichever is first.
// M6: stays awake and polls; M7: deep sleep with timer + button wake-up.
class ISleeper {
  public:
    virtual ~ISleeper() = default;
    virtual WakeEvent sleepFor(uint32_t seconds) = 0;
};

}  // namespace app
