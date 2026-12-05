// urls — the three API requests, built from config.h.
#pragma once

#include <string>

namespace app {

std::string departuresUrl();
std::string deviationsUrl();
std::string forecastUrl();

}  // namespace app
