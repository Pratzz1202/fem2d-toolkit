#pragma once

#include <fmt/format.h>
#include <fmt/printf.h>

#include <string>
#include <string_view>
#include <utility>

namespace common {

enum class LogLevel {
  Trace = 0,
  Debug = 1,
  Info = 2,
  Warn = 3,
  Error = 4
};

class Logger {
public:
  static void setLevel(LogLevel level);
  static LogLevel level();

  static void log(LogLevel level, std::string_view tag, std::string_view message);

  template <typename... Args>
  static void logf(LogLevel level, std::string_view tag,
                   fmt::format_string<Args...> fmt_str, Args&&... args)
  {
    log(level, tag, fmt::format(fmt_str, std::forward<Args>(args)...));
  }

private:
  static LogLevel s_level;
};

const char* toString(LogLevel level);
LogLevel parseLogLevel(std::string_view level);

} // namespace common
