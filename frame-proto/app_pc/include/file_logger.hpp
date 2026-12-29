/**
 * @file file_logger.hpp
 */
#pragma once

#include "interfaces/i_logger.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string_view>

namespace mp {

enum class FileLoggerError : std::uint8_t {
  Ok = 0,
  InvalidArg,
  InvalidState,
  OpenFailed,
  WriteFailed,
};

struct FileLoggerConfig {
  std::array<char, kLogPathMaxLen> path{};
  bool append{true};
  bool flush_each_line{true};
  LogLevel min_level{LogLevel::Info};
};

struct FileLoggerDiag {
  std::uint32_t lines_written{0};
  std::uint32_t write_errors{0};
};

class FileLogger : public ILogger {
public:
  FileLogger() = default;
  ~FileLogger() override;

  FileLogger(const FileLogger &) = delete;
  FileLogger &operator=(const FileLogger &) = delete;
  FileLogger(FileLogger &&) = delete;
  FileLogger &operator=(FileLogger &&) = delete;

  FileLoggerError open(const FileLoggerConfig &cfg);
  void close();

  void log(LogLevel level, std::string_view tag,
           std::string_view message) override;

  bool is_open() const { return m_file != nullptr; }

  void set_min_level(LogLevel level) { m_cfg.min_level = level; }
  FileLoggerDiag diag() const { return m_diag; }
  void reset_diag() { m_diag = {}; }

private:
  std::FILE *m_file{nullptr};
  FileLoggerConfig m_cfg{};
  FileLoggerDiag m_diag{};
};

} /* namespace mp */