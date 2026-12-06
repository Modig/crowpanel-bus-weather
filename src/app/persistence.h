// persistence — the state that survives deep sleep.
//
// Deep sleep powers down normal RAM, so between wake-ups everything the app
// needs (mode, bus session, last data, what the panel shows, Wi-Fi shortcut)
// lives in ONE struct in RTC memory: PersistentState. AppState is packed into
// it with a compact, versioned, checksummed byte format; anything invalid
// (first power-up, firmware change, corruption) simply loads as a fresh start.
#pragma once

#include <cstddef>
#include <cstdint>
#include <type_traits>

#include "app/app.h"

namespace app {

// Bytes reserved for the packed AppState. A typical state needs ~2.5 KB (16
// forecast steps are ~1 KB of it); the ESP32-S3 has 8 KB of RTC slow memory.
constexpr std::size_t kPackedStateCapacity = 4096;

// Lets Wi-Fi reconnect without scanning: the access point and channel used
// last time. Owned by the platform layer, stored here so all sleep-surviving
// data is in one place.
//
// Both structs are deliberately trivial (no default member values): an object
// in RTC memory must not have a constructor, or it would run again on every
// wake from deep sleep and wipe the saved state. They start zeroed at
// power-up, which loadState() treats as "no saved state".
struct WifiCache {
    bool valid;
    uint8_t bssid[6];
    int32_t channel;
};

struct PersistentState {
    uint32_t magic;
    uint32_t version;
    uint32_t size;      // bytes used in data
    uint32_t checksum;  // CRC-32 of data[0..size)
    WifiCache wifi;
    uint8_t data[kPackedStateCapacity];
};

static_assert(std::is_trivially_default_constructible<PersistentState>::value,
              "PersistentState lives in RTC memory and must not have a constructor");

// Packs `state`. Lists are capped (e.g. 8 departures) and strings shortened
// so the result always fits; returns false only if it still did not fit.
bool saveState(const AppState& state, PersistentState& out);

// Unpacks into `state`. Returns false (leaving `state` untouched) if the
// block is empty, from another firmware version, or corrupt.
bool loadState(const PersistentState& in, AppState& state);

}  // namespace app
