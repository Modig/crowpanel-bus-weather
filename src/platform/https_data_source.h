// https_data_source — IDataSource over HTTPS. Responses are parsed straight
// from the network stream with ArduinoJson filters, so a large response never
// has to fit in memory.
//
// Certificates are NOT validated (WiFiClientSecure::setInsecure()): the data
// is public and read-only, and this avoids maintaining a certificate bundle.
#pragma once

#include "app/interfaces.h"

namespace platform {

class HttpsDataSource : public app::IDataSource {
  public:
    std::optional<std::vector<bus::Departure>> fetchDepartures() override;
    std::optional<std::vector<bus::Deviation>> fetchDeviations() override;
    std::optional<std::vector<weather::HourlyForecast>> fetchForecast() override;
};

}  // namespace platform
