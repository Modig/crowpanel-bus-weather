// persistence — see header. Field order below IS the format: change it only
// together with kVersion.
#include "app/persistence.h"

#include <algorithm>

#include "app/byte_codec.h"
#include "config.h"

namespace app {
namespace {

constexpr uint32_t kMagic = 0x42555357;  // "BUSW"
constexpr uint32_t kVersion = 1;

// Caps that keep the packed state well inside kPackedStateCapacity.
constexpr std::size_t kMaxDepartures = 8;  // at most ui::kMaxRows are ever shown
constexpr std::size_t kMaxDeviations = 3;
constexpr std::size_t kMaxScopeItems = 4;
constexpr std::size_t kMaxForecastSteps = 16;
static_assert(kMaxForecastSteps >= config::smhi::kTimeseriesCount, "keep every fetched step");
constexpr std::size_t kMaxShortText = 16;  // line numbers, "12 min", "14:00"
constexpr std::size_t kMaxText = 96;       // status lines, weather details
constexpr std::size_t kMaxDestination = 64;
constexpr std::size_t kMaxViewRows = 6;      // ui::kMaxRows
constexpr std::size_t kMaxWeatherLines = 4;  // details and strip hours on screen
constexpr std::size_t kMaxLongText = 200;    // disturbance headers, messages

using timeutil::UtcSeconds;

// --- helpers ------------------------------------------------------------------

template <typename T, typename WriteOne>
void writeList(ByteWriter& w, const std::vector<T>& items, std::size_t cap, WriteOne writeOne) {
    const std::size_t n = std::min(items.size(), cap);
    w.u8(static_cast<uint8_t>(n));
    for (std::size_t i = 0; i < n; ++i) {
        writeOne(items[i]);
    }
}

template <typename T, typename ReadOne>
std::vector<T> readList(ByteReader& r, ReadOne readOne) {
    const std::size_t n = r.u8();
    std::vector<T> items;
    for (std::size_t i = 0; i < n && r.ok(); ++i) {
        items.push_back(readOne());
    }
    return items;
}

void writeTime(ByteWriter& w, const std::optional<UtcSeconds>& t) {
    w.boolean(t.has_value());
    w.i64(t.value_or(0));
}

std::optional<UtcSeconds> readTime(ByteReader& r) {
    const bool present = r.boolean();
    const UtcSeconds value = r.i64();
    return present ? std::optional<UtcSeconds>(value) : std::nullopt;
}

void writeFloat(ByteWriter& w, const std::optional<float>& v) {
    w.boolean(v.has_value());
    w.f32(v.value_or(0));
}

std::optional<float> readFloat(ByteReader& r) {
    const bool present = r.boolean();
    const float value = r.f32();
    return present ? std::optional<float>(value) : std::nullopt;
}

void writeInt(ByteWriter& w, const std::optional<int>& v) {
    w.boolean(v.has_value());
    w.i32(v.value_or(0));
}

std::optional<int> readInt(ByteReader& r) {
    const bool present = r.boolean();
    const int value = r.i32();
    return present ? std::optional<int>(value) : std::nullopt;
}

// --- sections -------------------------------------------------------------------

void writeScheduler(ByteWriter& w, const SchedulerState& s) {
    w.u8(static_cast<uint8_t>(s.mode));
    w.i64(s.busSessionEnd);
    writeTime(w, s.lastDeviationFetch);
    writeTime(w, s.lastWeatherFetch);
    w.i32(s.consecutiveFailures);
    writeTime(w, s.retryAt);
}

SchedulerState readScheduler(ByteReader& r) {
    SchedulerState s;
    s.mode = r.u8() == static_cast<uint8_t>(Mode::Weather) ? Mode::Weather : Mode::Bus;
    s.busSessionEnd = r.i64();
    s.lastDeviationFetch = readTime(r);
    s.lastWeatherFetch = readTime(r);
    s.consecutiveFailures = r.i32();
    s.retryAt = readTime(r);
    return s;
}

void writeBus(ByteWriter& w, const BusData& b) {
    writeList(w, b.departures, kMaxDepartures, [&](const bus::Departure& d) {
        w.str(d.line, kMaxShortText);
        w.i32(d.directionCode);
        w.str(d.destination, kMaxDestination);
        w.i64(d.time);
        w.boolean(d.isRealtime);
        w.boolean(d.isCancelled);
    });
    writeList(w, b.deviations, kMaxDeviations, [&](const bus::Deviation& d) {
        w.str(d.header, kMaxLongText);
        w.i32(d.importance);
        w.i64(d.publishFrom);
        writeTime(w, d.publishUpto);
        writeList(w, d.lines, kMaxScopeItems,
                  [&](const std::string& l) { w.str(l, kMaxShortText); });
        writeList(w, d.stopAreas, kMaxScopeItems, [&](int a) { w.i32(a); });
    });
    writeTime(w, b.fetchedAt);
    w.boolean(b.lastFetchFailed);
}

BusData readBus(ByteReader& r) {
    BusData b;
    b.departures = readList<bus::Departure>(r, [&] {
        bus::Departure d;
        d.line = r.str();
        d.directionCode = r.i32();
        d.destination = r.str();
        d.time = r.i64();
        d.isRealtime = r.boolean();
        d.isCancelled = r.boolean();
        return d;
    });
    b.deviations = readList<bus::Deviation>(r, [&] {
        bus::Deviation d;
        d.header = r.str();
        d.importance = r.i32();
        d.publishFrom = r.i64();
        d.publishUpto = readTime(r);
        d.lines = readList<std::string>(r, [&] { return r.str(); });
        d.stopAreas = readList<int>(r, [&] { return static_cast<int>(r.i32()); });
        return d;
    });
    b.fetchedAt = readTime(r);
    b.lastFetchFailed = r.boolean();
    return b;
}

void writeWeather(ByteWriter& w, const WeatherData& data) {
    writeList(w, data.steps, kMaxForecastSteps, [&](const weather::HourlyForecast& s) {
        w.i64(s.time);
        w.i64(s.intervalStart);
        writeFloat(w, s.temperatureC);
        writeFloat(w, s.windSpeedMs);
        writeFloat(w, s.windGustMs);
        writeInt(w, s.windFromDegrees);
        writeInt(w, s.cloudOktas);
        writeFloat(w, s.precipitationMm);
        writeInt(w, s.precipitationType);
        writeInt(w, s.thunderProbability);
        writeInt(w, s.symbolCode);
    });
    writeTime(w, data.fetchedAt);
    w.boolean(data.lastFetchFailed);
}

WeatherData readWeather(ByteReader& r) {
    WeatherData data;
    data.steps = readList<weather::HourlyForecast>(r, [&] {
        weather::HourlyForecast s;
        s.time = r.i64();
        s.intervalStart = r.i64();
        s.temperatureC = readFloat(r);
        s.windSpeedMs = readFloat(r);
        s.windGustMs = readFloat(r);
        s.windFromDegrees = readInt(r);
        s.cloudOktas = readInt(r);
        s.precipitationMm = readFloat(r);
        s.precipitationType = readInt(r);
        s.thunderProbability = readInt(r);
        s.symbolCode = readInt(r);
        return s;
    });
    data.fetchedAt = readTime(r);
    data.lastFetchFailed = r.boolean();
    return data;
}

void writeView(ByteWriter& w, const ui::ScreenView& v) {
    w.u8(static_cast<uint8_t>(v.kind));
    switch (v.kind) {
        case ui::ScreenView::Kind::Bus:
            w.str(v.bus.title, kMaxText);
            w.str(v.bus.status, kMaxText);
            w.boolean(v.bus.offline);
            writeList(w, v.bus.rows, kMaxViewRows, [&](const ui::DepartureRowView& row) {
                w.str(row.line, kMaxShortText);
                w.str(row.destination, kMaxDestination);
                w.str(row.minutes, kMaxShortText);
            });
            w.str(v.bus.disturbance, kMaxLongText);
            return;
        case ui::ScreenView::Kind::Weather:
            w.str(v.weather.title, kMaxText);
            w.str(v.weather.status, kMaxText);
            w.boolean(v.weather.offline);
            w.boolean(v.weather.hasData);
            w.u8(static_cast<uint8_t>(v.weather.icon));
            w.str(v.weather.temperature, kMaxShortText);
            writeList(w, v.weather.details, kMaxWeatherLines,
                      [&](const std::string& d) { w.str(d, kMaxText); });
            writeList(w, v.weather.hours, kMaxWeatherLines, [&](const ui::HourView& h) {
                w.str(h.hour, kMaxShortText);
                w.u8(static_cast<uint8_t>(h.icon));
                w.str(h.temperature, kMaxShortText);
                w.str(h.precipitation, kMaxShortText);
            });
            return;
        case ui::ScreenView::Kind::Message:
            w.str(v.message.title, kMaxText);
            w.str(v.message.body, kMaxLongText);
            return;
    }
}

ui::ScreenView readView(ByteReader& r) {
    ui::ScreenView v;
    v.kind = static_cast<ui::ScreenView::Kind>(r.u8());
    switch (v.kind) {
        case ui::ScreenView::Kind::Bus:
            v.bus.title = r.str();
            v.bus.status = r.str();
            v.bus.offline = r.boolean();
            v.bus.rows = readList<ui::DepartureRowView>(r, [&] {
                ui::DepartureRowView row;
                row.line = r.str();
                row.destination = r.str();
                row.minutes = r.str();
                return row;
            });
            v.bus.disturbance = r.str();
            break;
        case ui::ScreenView::Kind::Weather:
            v.weather.title = r.str();
            v.weather.status = r.str();
            v.weather.offline = r.boolean();
            v.weather.hasData = r.boolean();
            v.weather.icon = static_cast<weather::WeatherIcon>(r.u8());
            v.weather.temperature = r.str();
            v.weather.details = readList<std::string>(r, [&] { return r.str(); });
            v.weather.hours = readList<ui::HourView>(r, [&] {
                ui::HourView h;
                h.hour = r.str();
                h.icon = static_cast<weather::WeatherIcon>(r.u8());
                h.temperature = r.str();
                h.precipitation = r.str();
                return h;
            });
            break;
        case ui::ScreenView::Kind::Message:
            v.message.title = r.str();
            v.message.body = r.str();
            break;
    }
    return v;
}

}  // namespace

bool saveState(const AppState& state, PersistentState& out) {
    ByteWriter w(out.data, sizeof(out.data));
    writeScheduler(w, state.scheduler);
    writeBus(w, state.bus);
    writeWeather(w, state.weather);
    w.boolean(state.refresh.hasPrevious);
    w.i32(state.refresh.partialsSinceFull);
    w.boolean(state.shown.has_value());
    if (state.shown) {
        writeView(w, *state.shown);
    }
    writeTime(w, state.lastTimeSync);
    if (!w.ok()) {
        out.magic = 0;  // never leave a half-written block marked valid
        return false;
    }
    out.magic = kMagic;
    out.version = kVersion;
    out.size = static_cast<uint32_t>(w.size());
    out.checksum = crc32(out.data, w.size());
    return true;
}

bool loadState(const PersistentState& in, AppState& state) {
    if (in.magic != kMagic || in.version != kVersion || in.size > sizeof(in.data) ||
        crc32(in.data, in.size) != in.checksum) {
        return false;
    }
    ByteReader r(in.data, in.size);
    AppState loaded;
    loaded.scheduler = readScheduler(r);
    loaded.bus = readBus(r);
    loaded.weather = readWeather(r);
    loaded.refresh.hasPrevious = r.boolean();
    loaded.refresh.partialsSinceFull = r.i32();
    if (r.boolean()) {
        loaded.shown = readView(r);
    }
    loaded.lastTimeSync = readTime(r);
    if (!r.ok()) {
        return false;
    }
    state = std::move(loaded);
    return true;
}

}  // namespace app
