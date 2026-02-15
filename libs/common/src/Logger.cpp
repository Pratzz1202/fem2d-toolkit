#include "common/Logger.h"

#include <algorithm>
#include <cctype>

namespace common {

LogLevel Logger::s_level = LogLevel::Info;

void Logger::setLevel(LogLevel level)
{
  s_level = level;
}

LogLevel Logger::level()
{
  return s_level;
}

void Logger::log(LogLevel level, std::string_view tag, std::string_view message)
{
  if (static_cast<int>(level) < static_cast<int>(s_level)) {
    return;
  }

  const auto levelStr = toString(level);
  if (level >= LogLevel::Warn) {
    fmt::print(stderr, "[{}] {}: {}\n", levelStr, tag, message);
  } else {
    fmt::print("[{}] {}: {}\n", levelStr, tag, message);
  }
}

const char* toString(LogLevel level)
{
  switch (level) {
    case LogLevel::Trace:
      return "trace";
    case LogLevel::Debug:
      return "debug";
    case LogLevel::Info:
      return "info";
    case LogLevel::Warn:
      return "warn";
    case LogLevel::Error:
      return "error";
    default:
      return "info";
  }
}

LogLevel parseLogLevel(std::string_view level)
{
  std::string s(level);
  std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
    return static_cast<char>(std::tolower(c));
  });

  if (s == "trace") {
    return LogLevel::Trace;
  }
  if (s == "debug") {
    return LogLevel::Debug;
  }
  if (s == "info") {
    return LogLevel::Info;
  }
  if (s == "warn" || s == "warning") {
    return LogLevel::Warn;
  }
  if (s == "error") {
    return LogLevel::Error;
  }
  return LogLevel::Info;
}

} // namespace common
