#pragma once

#include "core.hpp"

#define kawa_error(fmt, ...)   ::kawa::Logger::log_error(fmt __VA_OPT__(, ) __VA_ARGS__)
#define kawa_warn(fmt, ...)    ::kawa::Logger::log_warn(fmt __VA_OPT__(, ) __VA_ARGS__)
#define kawa_info(fmt, ...)    ::kawa::Logger::log_info(fmt __VA_OPT__(, ) __VA_ARGS__)
#define kawa_debug(fmt, ...)   ::kawa::Logger::log_debug(fmt __VA_OPT__(, ) __VA_ARGS__)
#define kawa_verbose(fmt, ...) ::kawa::Logger::log_verbose(fmt __VA_OPT__(, ) __VA_ARGS__)

#include <fmt/format.h>

namespace kawa {

enum class LogLevel : u32 {
  Error = 0,
  Warn,
  Info,
  Debug,
  Verbose,
};

class Logger {
public:
  static void set_level(LogLevel level);
  static LogLevel get_level();
  static void set_err_file(FILE* f);
  static void set_out_file(FILE* f);

public:
  static void log_str(LogLevel lvl, std::string_view str);

  template<typename... Args>
  static void log_fmt(LogLevel lvl, fmt::format_string<Args...> fmt, Args&&... args) {
    const auto str = fmt::format(fmt, std::forward<Args>(args)...);
    log_str(lvl, str);
  }

  template<typename... Args>
  static void log_error(fmt::format_string<Args...> fmt, Args&&... args) {
    log_fmt(LogLevel::Error, fmt, std::forward<Args>(args)...);
  }

  template<typename... Args>
  static void log_warn(fmt::format_string<Args...> fmt, Args&&... args) {
    log_fmt(LogLevel::Warn, fmt, std::forward<Args>(args)...);
  }

  template<typename... Args>
  static void log_info(fmt::format_string<Args...> fmt, Args&&... args) {
    log_fmt(LogLevel::Info, fmt, std::forward<Args>(args)...);
  }

  template<typename... Args>
  static void log_debug(fmt::format_string<Args...> fmt, Args&&... args) {
    log_fmt(LogLevel::Debug, fmt, std::forward<Args>(args)...);
  }

  template<typename... Args>
  static void log_verbose(fmt::format_string<Args...> fmt, Args&&... args) {
    log_fmt(LogLevel::Verbose, fmt, std::forward<Args>(args)...);
  }
};

} // namespace kawa
