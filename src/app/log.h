// log — tagged, levelled log lines such as "[wifi] connected in 812 ms".
//
// Pure code logs through here; the platform decides where lines go (Serial
// on the device, nowhere in tests). The level threshold is config::logging::kLevel.
#pragma once

namespace logging {

enum class Level { Error = 0, Warn = 1, Info = 2, Debug = 3 };

using Sink = void (*)(const char* line);

// Lines are dropped until a sink is set.
void setSink(Sink sink);

void write(Level level, const char* tag, const char* format, ...)
    __attribute__((format(printf, 3, 4)));

#define LOG_ERROR(tag, ...) ::logging::write(::logging::Level::Error, tag, __VA_ARGS__)
#define LOG_WARN(tag, ...) ::logging::write(::logging::Level::Warn, tag, __VA_ARGS__)
#define LOG_INFO(tag, ...) ::logging::write(::logging::Level::Info, tag, __VA_ARGS__)
#define LOG_DEBUG(tag, ...) ::logging::write(::logging::Level::Debug, tag, __VA_ARGS__)

}  // namespace logging
