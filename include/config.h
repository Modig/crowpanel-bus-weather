// config.h — every tunable value of the Bus & Weather display, in one place.
//
// This header is pure C++ (no Arduino includes) so it is shared by the device
// firmware, the native unit tests and the host preview tool. Change behaviour
// here rather than scattering literals through the code.
#pragma once

#include <cstdint>

namespace config {

// ---------------------------------------------------------------------------
// Hardware: Elecrow CrowPanel ESP32-S3 5.79" e-paper (DIS08792E)
// ---------------------------------------------------------------------------
namespace pins {
// E-paper SPI bus. Both SSD1683 controllers share these lines; GxEPD2's
// GDEY0579T93 driver handles the master/slave split internally.
constexpr int kEpdSck = 12;
constexpr int kEpdMosi = 11;
constexpr int kEpdCs = 45;
constexpr int kEpdDc = 46;
constexpr int kEpdRst = 47;
constexpr int kEpdBusy = 48;
// Switches the panel's power rail. Must be HIGH before talking to the panel;
// driven LOW before deep sleep because the panel keeps its image unpowered.
constexpr int kEpdPower = 7;

// Buttons are active low. All five are RTC GPIOs (ESP32-S3: GPIO0–21), which
// is what allows them to wake the chip from deep sleep via ext1.
constexpr int kButtonExit = 1;
constexpr int kButtonMenu = 2;
constexpr int kRotaryUp = 6;
constexpr int kRotaryDown = 4;
constexpr int kRotaryPress = 5;
}  // namespace pins

namespace display {
constexpr int kWidth = 792;
constexpr int kHeight = 272;
}  // namespace display

// ---------------------------------------------------------------------------
// Timing
// ---------------------------------------------------------------------------
namespace timing {
// How long a bus session lasts after power-up or a button press before the
// device falls back to the (much cheaper) hourly weather mode.
constexpr uint32_t kBusSessionSeconds = 10 * 60;
// Bus departures refresh cadence while a bus session is active.
constexpr uint32_t kBusRefreshSeconds = 30;
// Weather refresh cadence. SMHI updates its forecast roughly hourly, so
// fetching more often would only cost battery.
constexpr uint32_t kWeatherRefreshSeconds = 60 * 60;
// Weather is fetched this long after each full hour, once SMHI's hourly
// update is likely to be out and the "current hour" step has moved on.
constexpr uint32_t kWeatherFetchOffsetSeconds = 2 * 60;
// Train disturbances change rarely; fetching them on every 30 s bus update
// would only cost battery.
constexpr uint32_t kDeviationRefreshSeconds = 5 * 60;
// If the clock has never been set (no Wi-Fi at first boot), try again after
// this long instead of following the normal schedule.
constexpr uint32_t kNoClockRetrySeconds = 60;
// After consecutive failed fetch cycles (no Wi-Fi, API down), wait this long
// before trying again; the last value repeats. Short at first (a glitch),
// then long, so a broken network costs little battery.
constexpr uint32_t kRetryBackoffSeconds[] = {30, 60, 120, 300, 600};
// Re-sync the clock via NTP at most this often (only while Wi-Fi is up for a
// fetch anyway). The RTC drifts a few seconds per day at most.
constexpr uint32_t kTimeSyncIntervalSeconds = 6 * 60 * 60;
}  // namespace timing

// ---------------------------------------------------------------------------
// Network
// ---------------------------------------------------------------------------
namespace network {
// Give up on Wi-Fi after this long and show the last data as offline.
constexpr uint32_t kWifiConnectTimeoutMs = 10 * 1000;
// Reconnecting to the cached access point/channel skips the scan and usually
// takes well under a second; if it hasn't worked after this long, the cache
// is dropped and a normal (scanning) connect gets the rest of the timeout.
constexpr uint32_t kWifiFastConnectTimeoutMs = 3 * 1000;
constexpr uint32_t kHttpTimeoutMs = 10 * 1000;
constexpr uint32_t kNtpTimeoutMs = 5 * 1000;
constexpr char kNtpServer1[] = "pool.ntp.org";
constexpr char kNtpServer2[] = "time.google.com";
}  // namespace network

// ---------------------------------------------------------------------------
// Power
// ---------------------------------------------------------------------------
namespace power {
// true: deep sleep between wake-ups (normal use). false: stay awake and poll
// the buttons, which keeps the serial log continuous for debugging.
constexpr bool kUseDeepSleep = true;
// CPU clock outside network use: everything else (parsing, rendering) is
// light work. Wi-Fi + TLS runs faster at a higher clock, so the radio is on
// for less time.
constexpr uint32_t kCpuMhzIdle = 80;
constexpr uint32_t kCpuMhzNetwork = 160;
// Before deep sleep we wait (at most this long) for all buttons to be
// released; a held button would wake the chip again immediately.
constexpr uint32_t kButtonReleaseWaitMs = 2000;
}  // namespace power

// ---------------------------------------------------------------------------
// Wi-Fi provisioning (captive portal)
// ---------------------------------------------------------------------------
namespace provisioning {
// Name of the access point the setup portal opens. Must match the
// instructions in config::text::kProvisioning.
constexpr char kAccessPointName[] = "BusDisplay-Setup";
// Holding EXIT this long at start-up opens the portal.
constexpr uint32_t kHoldToProvisionMs = 5 * 1000;
// The portal gives up after this long so a forgotten portal can't drain the
// battery; the device then continues with its old settings (or sleeps until
// a button is pressed if it has none).
constexpr uint32_t kPortalTimeoutSeconds = 5 * 60;
}  // namespace provisioning

// ---------------------------------------------------------------------------
// Display refresh
// ---------------------------------------------------------------------------
namespace refresh {
// Partial refreshes are fast and flicker-free but slowly build up ghosting;
// after this many in a row the next refresh is a full one. Mode switches
// always use a full refresh.
constexpr int kPartialRefreshesBeforeFull = 10;
}  // namespace refresh

// ---------------------------------------------------------------------------
// Buttons
// ---------------------------------------------------------------------------
namespace buttons {
// A press must stay low this long to count (contact bounce).
constexpr uint32_t kDebounceMs = 30;
// While awake and waiting, buttons are sampled this often.
constexpr uint32_t kPollIntervalMs = 20;
}  // namespace buttons

// ---------------------------------------------------------------------------
// Logging (serial, 115200 baud)
// ---------------------------------------------------------------------------
namespace logging {
// 0 = errors, 1 = + warnings, 2 = + info, 3 = + debug.
constexpr int kLevel = 2;
}  // namespace logging

// ---------------------------------------------------------------------------
// SL Transport API — bus departures (no API key). See docs/api-notes.md.
// ---------------------------------------------------------------------------
namespace sl {
constexpr char kTransportBaseUrl[] = "https://transport.integration.sl.se/v1";
// Site ID from GET /sites (new-style IDs, not the old Stop Lookup IDs).
// 5856 = "Skälby idrottsplats" (abbreviation SKIP), Järfälla.
constexpr int kBusSiteId = 5856;
constexpr char kBusStopName[] = "Skälby idrottsplats";
// How far ahead (minutes) the departures endpoint should look. 60 is the API
// default; set explicitly so the response size stays predictable.
constexpr int kDepartureForecastMinutes = 60;

// false: the table shows the next departures soonest first, whatever the
// line (Skälby idrottsplats is only served by line 541, so "one per line and
// direction" would leave just two rows). true: only the next departure of
// each line in each direction.
constexpr bool kOneDeparturePerLineAndDirection = false;
// A departure less than this many seconds away is shown as "Nu".
constexpr int kNowThresholdSeconds = 60;
// Departure minutes are recomputed from stored times on every wake, so old
// data never shows wrong countdowns. Beyond this age the list may be missing
// newly announced departures, so the screen marks it as stale.
constexpr int kBusDataStaleAfterSeconds = 5 * 60;

constexpr char kDeviationsBaseUrl[] = "https://deviations.integration.sl.se/v1";
// We fetch all commuter-train messages (transport_mode=TRAIN, ~5 KB) and
// filter locally, because 43X has no line ID of its own in the API and a
// site filter alone misses line-wide delays.
// A message is relevant if it names one of these lines...
constexpr const char* kWatchedTrainLines[] = {"43", "43X"};
// ...or one of these stop areas: 6051 = Barkarby station commuter rail
// (site 5809 "Barkarby station").
constexpr int kWatchedTrainStopAreas[] = {6051};
// priority.importance_level is only documented as a sort hint (higher = more
// important). Observed on 2026-12-05: 2 = broken lift, 5 = closed exit,
// 7 = delays due to track fault. 6 keeps real traffic disruptions and drops
// facility notices.
constexpr int kDeviationMinImportance = 6;
}  // namespace sl

// ---------------------------------------------------------------------------
// SMHI SNOW1g v1 point forecast (no API key). See docs/api-notes.md.
// ---------------------------------------------------------------------------
namespace smhi {
constexpr char kBaseUrl[] =
    "https://opendata-download-metfcst.smhi.se/api/category/snow1g/version/1";
// Järfälla. SMHI snaps to the nearest grid point (59.42618, 17.821354).
constexpr double kLatitude = 59.42;
constexpr double kLongitude = 17.83;
// Strip entries: hours after the current hour (which is shown large).
constexpr int kStripOffsetsHours[] = {3, 6, 12};
// Forecast steps fetched per update (SMHI steps are hourly this far ahead):
// the current hour up to the last strip offset (13), plus the already-past
// hour SMHI sometimes starts with, plus two spare hours so an old download
// still fills the strip after failed refreshes. About 5.5 KB.
constexpr int kTimeseriesCount = 16;
// Only the parameters we display (the full response is ~76 KB).
constexpr char kParameters[] =
    "air_temperature,wind_speed,wind_speed_of_gust,wind_from_direction,"
    "cloud_area_fraction,precipitation_amount_mean,"
    "predominant_precipitation_type_at_surface,thunderstorm_probability,symbol_code";
// SMHI's marker for a missing value in any parameter.
constexpr double kMissingValue = 9999;
// Thunder probability (%) is only shown at or above this value; SMHI reports
// a low single-digit probability almost all the time.
constexpr int kThunderShowThresholdPercent = 10;
// Cloud cover (oktas, 0–8) bands used to pick an icon when SMHI sends no
// symbol code: up to kMostlyClearOktas is sunny, up to kPartlyCloudyOktas is
// sun behind a cloud, anything more is cloudy.
constexpr int kMostlyClearOktas = 2;
constexpr int kPartlyCloudyOktas = 5;
}  // namespace smhi

// ---------------------------------------------------------------------------
// UI strings (Swedish, UTF-8)
// ---------------------------------------------------------------------------
namespace text {
constexpr char kNow[] = "Nu";
constexpr char kMinutes[] = "min";
constexpr char kUpdatedPrefix[] = "Uppdaterad";
constexpr char kOffline[] = "Offline";
constexpr char kNoDepartures[] = "Inga avgångar";
constexpr char kDisturbance[] = "Störning";
constexpr char kProvisioningTitle[] = "Wi-Fi-inställning";
constexpr char kProvisioning[] = "Anslut till Wi-Fi BusDisplay-Setup och öppna 192.168.4.1";
constexpr char kProvisioningTimeoutNote[] = "Avbryts automatiskt efter 5 minuter.";
// Shown when there are no Wi-Fi settings and the portal timed out.
constexpr char kNoWifiTitle[] = "Wi-Fi saknas";
constexpr char kNoWifiBody[] = "Håll EXIT intryckt i 5 sekunder för att ställa in Wi-Fi.";
// Status line pieces: "Offline · Uppdaterad 13:24 (12 min sedan)".
constexpr char kStatusSeparator[] = " · ";
constexpr char kAgoSuffix[] = "sedan";
constexpr char kHoursShort[] = "h";

// Weather screen.
constexpr char kWeatherPlace[] = "Järfälla";
constexpr char kNoWeatherData[] = "Ingen väderdata ännu";
constexpr char kDegree[] = "°";
constexpr char kWind[] = "Vind";
constexpr char kGust[] = "byar";
constexpr char kMetersPerSecond[] = "m/s";
constexpr char kCloudiness[] = "Molnighet";
constexpr char kPercent[] = "%";
constexpr char kMillimeters[] = "mm";
constexpr char kNoPrecipitation[] = "Uppehåll";
constexpr char kThunder[] = "Åska";
constexpr char kDecimalSeparator = ',';

// Wind direction ("from") in 8 sectors, starting at north, clockwise.
// Swedish compass: O = öst, V = väst.
constexpr const char* kCompass8[] = {"N", "NO", "O", "SO", "S", "SV", "V", "NV"};

// Precipitation kinds (see weather::PrecipitationKind).
constexpr char kPrecipRain[] = "Regn";
constexpr char kPrecipSnow[] = "Snö";
constexpr char kPrecipSleet[] = "Snöblandat regn";
constexpr char kPrecipHail[] = "Hagel";
constexpr char kPrecipFreezingRain[] = "Underkylt regn";
}  // namespace text

}  // namespace config
