// urls — see header.
#include "app/urls.h"

#include <cstdio>

#include "config.h"

namespace app {
namespace {
constexpr int kCoordinateBufferSize = 16;

// Fixed four decimals (~10 m), independent of any locale.
std::string coordinate(double value) {
    char buffer[kCoordinateBufferSize];
    std::snprintf(buffer, sizeof(buffer), "%.4f", value);
    return buffer;
}
}  // namespace

std::string departuresUrl() {
    return std::string(config::sl::kTransportBaseUrl) + "/sites/" +
           std::to_string(config::sl::kBusSiteId) + "/departures?transport=BUS&forecast=" +
           std::to_string(config::sl::kDepartureForecastMinutes);
}

std::string deviationsUrl() {
    return std::string(config::sl::kDeviationsBaseUrl) + "/messages?transport_mode=TRAIN";
}

std::string forecastUrl() {
    return std::string(config::smhi::kBaseUrl) + "/geotype/point/lon/" +
           coordinate(config::smhi::kLongitude) + "/lat/" + coordinate(config::smhi::kLatitude) +
           "/data.json?timeseries=" + std::to_string(config::smhi::kTimeseriesCount) +
           "&parameters=" + config::smhi::kParameters;
}

}  // namespace app
