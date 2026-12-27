/**
 * @file i_logger.hpp
 */
#pragma once

#include <cstdint>
#include <cstdio>
#include <cstdarg>

namespace mp {

enum class LogLevel : std::uint8_t {
  Debug = 0,
  Info,
  Warn,
  Error,
};

class ILogger {
public:
  vitrual ~ILogger() = default;

  virtual void write(LogLevel level, const char *tag, const char *msg) = 0;

  void logf(LogLevel level, const char *tag, const char *fmt, ...) {
    char buf[128];
    va_list args;
    va_start(args, fmt);
    const int written = std::vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);

    if (written >= 0) {
      write(level, tag, buf);
    }
  }
};

} /* namespace mp */