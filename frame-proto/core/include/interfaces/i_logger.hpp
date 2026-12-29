/**
 * @file i_logger.hpp
 */
#pragma once

#include <cstdint>
#include <string_view>

namespace mp {

enum class LogLevel : std::uint8_t {
  Debug = 0,
  Info,
  Warn,
  Error,
};

constexpr std::string_view to_string(LogLevel level) {
  switch (level) {
  case LogLevel::Debug:
    return "DBG";
  case LogLevel::Info:
    return "INF";
  case LogLevel::Warn:
    return "WRN";
  case LogLevel::Error:
    return "ERR";
  default:
    return "UNK";
  }
}

class ILogger {
public:
  vitrual ~ILogger() = default;

  virtual void log(LogLevel level, std::string_view tag,
                   std::string_view message) = 0;

protected:
  ILogger() = default;
  ILogger(const ILogger &) = default;
  ILogger &operator=(const ILogger &) = default;
  ILogger(ILogger &&) = default;
  ILogger &operator=(ILogger &&) = default;
};

} /* namespace mp */