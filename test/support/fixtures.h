// Test helper: loads a fixture file from test/fixtures/ into a string.
// FIXTURE_DIR is set by platformio.ini to an absolute path so tests do not
// depend on the working directory they are started from.
#pragma once

#include <fstream>
#include <sstream>
#include <string>

#ifndef FIXTURE_DIR
#error "FIXTURE_DIR must be defined by the build (see platformio.ini [env:native])"
#endif

inline std::string readFixture(const std::string& name) {
    std::ifstream file(std::string(FIXTURE_DIR) + "/" + name, std::ios::binary);
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}
