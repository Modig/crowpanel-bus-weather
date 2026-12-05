// https_data_source — see header.
#include "platform/https_data_source.h"

#include <HTTPClient.h>
#include <WiFiClientSecure.h>

#include "app/log.h"
#include "app/urls.h"
#include "bus/departures_parser.h"
#include "config.h"
#include "weather/smhi_parser.h"

namespace platform {
namespace {

// GETs `url` and hands the body stream to `parse` (a parse*Json function).
// HTTP/1.0 makes servers send a plain body instead of chunked encoding,
// which ArduinoJson could not read directly from the stream.
template <typename Result, typename Parse>
std::optional<Result> get(const char* tag, const std::string& url, Parse parse) {
    WiFiClientSecure client;
    client.setInsecure();
    HTTPClient http;
    http.useHTTP10(true);
    http.setTimeout(config::network::kHttpTimeoutMs);
    http.setConnectTimeout(config::network::kHttpTimeoutMs);
    if (!http.begin(client, url.c_str())) {
        LOG_ERROR(tag, "bad URL %s", url.c_str());
        return std::nullopt;
    }
    const uint32_t start = millis();
    const int status = http.GET();
    if (status != HTTP_CODE_OK) {
        LOG_WARN(tag, "HTTP %d (%s)", status, HTTPClient::errorToString(status).c_str());
        http.end();
        return std::nullopt;
    }
    auto parsed = parse(http.getStream());
    http.end();
    if (!parsed.ok) {
        LOG_WARN(tag, "unexpected response format");
        return std::nullopt;
    }
    LOG_DEBUG(tag, "fetched and parsed in %u ms (%d skipped)",
              static_cast<unsigned>(millis() - start), parsed.skipped);
    return parsed;
}

}  // namespace

std::optional<std::vector<bus::Departure>> HttpsDataSource::fetchDepartures() {
    auto r = get<bus::DeparturesParseResult>("bus", app::departuresUrl(),
                                             [](Stream& s) { return bus::parseDeparturesJson(s); });
    if (!r) {
        return std::nullopt;
    }
    return std::move(r->departures);
}

std::optional<std::vector<bus::Deviation>> HttpsDataSource::fetchDeviations() {
    auto r = get<bus::DeviationsParseResult>("bus", app::deviationsUrl(),
                                             [](Stream& s) { return bus::parseDeviationsJson(s); });
    if (!r) {
        return std::nullopt;
    }
    return std::move(r->deviations);
}

std::optional<std::vector<weather::HourlyForecast>> HttpsDataSource::fetchForecast() {
    auto r = get<weather::ForecastParseResult>(
        "weather", app::forecastUrl(), [](Stream& s) { return weather::parseForecastJson(s); });
    if (!r) {
        return std::nullopt;
    }
    return std::move(r->steps);
}

}  // namespace platform
