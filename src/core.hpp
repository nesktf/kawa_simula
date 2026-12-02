#pragma once

#define KAWA_UNREACHABLE   NTF_UNREACHABLE
#define KAWA_ABORT         NTF_ABORT
#define KAWA_UNUSED(thing) (void)thing
#define kawa_assert        NTF_ASSERT
#define kawa_panic(msg)    ::kawa::kawa_panic_handler(__FILE__, __PRETTY_FUNCTION__, __LINE__, msg)

#define kawa_error(fmt, ...)   ::kawa::Logger::log_error(fmt __VA_OPT__(, ) __VA_ARGS__)
#define kawa_warn(fmt, ...)    ::kawa::Logger::log_warn(fmt __VA_OPT__(, ) __VA_ARGS__)
#define kawa_info(fmt, ...)    ::kawa::Logger::log_info(fmt __VA_OPT__(, ) __VA_ARGS__)
#define kawa_debug(fmt, ...)   ::kawa::Logger::log_debug(fmt __VA_OPT__(, ) __VA_ARGS__)
#define kawa_verbose(fmt, ...) ::kawa::Logger::log_verbose(fmt __VA_OPT__(, ) __VA_ARGS__)

#include <ntf/expected.hpp>
#include <ntf/optional.hpp>

#include <fmt/format.h>

#include <array>
#include <cassert>
#include <span>
#include <string_view>
#include <vector>

namespace kawa {

[[noreturn]] void kawa_panic_handler(const char* file, const char* func, int line,
                                     const char* msg);

using namespace ntf::numdefs;

using ntf::Expected;
using ntf::in_place;
using ntf::unexpect;
using ntf::unexpected;

using ntf::nullopt;
using ntf::Optional;

template<typename T>
using Vec = std::vector<T>;

template<typename T, size_t N>
using Array = std::array<T, N>;

using std::to_array;

template<typename T, size_t Extent = std::dynamic_extent>
using Span = std::span<T, Extent>;

template<typename T, typename Deleter = std::default_delete<T>>
using Unq = std::unique_ptr<T, Deleter>;

template<typename Fn>
class DeferFn {
public:
  template<typename Func>
  constexpr DeferFn(Func&& func) : _func(std::forward<Func>(func)), _engaged(true) {}

  constexpr ~DeferFn() noexcept { invoke(); }

  DeferFn(DeferFn&&) = delete;
  DeferFn(const DeferFn&) = delete;
  DeferFn& operator=(DeferFn&&) = delete;
  DeferFn& operator=(const DeferFn&) = delete;

public:
  constexpr void invoke() noexcept {
    if (_engaged) {
      _func();
    }
    _engaged = false;
  }

  constexpr void operator()() noexcept { invoke(); }

  constexpr void disengage() noexcept { _engaged = false; }

private:
  Fn _func;
  bool _engaged;
};

template<typename Fn>
DeferFn(Fn) -> DeferFn<Fn>;

template<typename... Fs>
struct OverloadFn : Fs... {
  using Fs::operator()...;
};

template<typename... Fs>
OverloadFn(Fs...) -> OverloadFn<Fs...>;

template<typename T>
class Ref {
public:
  Ref(T& obj) noexcept : _ptr(std::addressof(obj)) {}

public:
  T* get() const { return _ptr; }

public:
  T& operator*() const {
    ntvb_assert(_ptr);
    return *_ptr;
  }

  T* operator->() const {
    ntvb_assert(_ptr);
    return _ptr;
  }

  operator T&() const { return **this; }

private:
  T* _ptr;
};

template<typename T>
using NullRef = T*;

constexpr auto missing_texture = []() {
  Array<u8, 4 * 16 * 16> pixels;
  for (u32 x = 0; x < 16; x++) {
    for (u32 y = 0; y < 16; y++) {
      const u8 a = 0xFF;
      const u8 g = 0x00;
      u8 r = 0x00;
      u8 b = 0x00;
      if ((x % 2) ^ (y % 2)) {
        // make magenta
        r = 0xFF;
        b = 0xFF;
      }
      pixels[(y * 16 + x) * 4 + 0] = r;
      pixels[(y * 16 + x) * 4 + 1] = g;
      pixels[(y * 16 + x) * 4 + 2] = b;
      pixels[(y * 16 + x) * 4 + 3] = a;
    }
  }
  return pixels;
}();

template<typename T>
using SvExpect = Expected<T, std::string_view>;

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
