// log — see header.
#include "app/log.h"

#include <cstdarg>
#include <cstdio>

#include "config.h"

namespace logging {
namespace {

constexpr int kMaxLineLength = 256;
constexpr const char* kLevelNames[] = {"E", "W", "I", "D"};

// The one piece of global state here: where log lines go. Set once at start-up.
Sink gSink = nullptr;

}  // namespace

void setSink(Sink sink) {
    gSink = sink;
}

void write(Level level, const char* tag, const char* format, ...) {
    if (gSink == nullptr || static_cast<int>(level) > config::logging::kLevel) {
        return;
    }
    char line[kMaxLineLength];
    const int prefix =
        std::snprintf(line, sizeof(line), "%s [%s] ", kLevelNames[static_cast<int>(level)], tag);
    va_list args;
    va_start(args, format);
    std::vsnprintf(line + prefix, sizeof(line) - prefix, format, args);
    va_end(args);
    gSink(line);
}

}  // namespace logging
