#include "game.hpp"
#include "util/logger.hpp"

#include <fmt/chrono.h>
#include <fmt/printf.h>

#include <chrono>

extern "C" {

KAWA_NORETURN void kawa__panic_handler(const char* file, const char* func, int line,
                                       const char* msg) {
  static constexpr std::string_view srcdir =
#ifdef _WIN
    "kawa_simula\\src\\";
#else
    "kawa_simula/src/";
#endif
  std::string_view str{file};
  const auto src_dir_pos = str.find(srcdir);
  if (src_dir_pos != std::string_view::npos) {
    str = str.substr(src_dir_pos + srcdir.size());
  }
  // str should still be null terminated at this point
  fprintf(stderr, "PANIC: %s@%s:%d: %s\n", func, str.data(), line, msg);
  KAWA_ABORT();
  KAWA_UNREACHABLE();
}

} // extern "C"

namespace kawa {

namespace {

LogLevel s_level = LogLevel::Info;
FILE* s_err_file = stderr;
FILE* s_out_file = stdout;

auto get_time() {
  using TimePoint = std::chrono::system_clock::time_point;
  TimePoint now = std::chrono::system_clock::now();
  u64 ms =
    std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count() % 1000;
  return std::make_pair(std::chrono::system_clock::to_time_t(now), ms);
}

} // namespace

void Logger::set_level(LogLevel lvl) {
  s_level = lvl;
}

LogLevel Logger::get_level() {
  return s_level;
}

void Logger::set_err_file(FILE* f) {
  s_err_file = f;
}

void Logger::set_out_file(FILE* f) {
  s_out_file = f;
}

void Logger::log_str(LogLevel lvl, std::string_view str) {
  if ((u32)s_level < (u32)lvl) {
    return;
  }
  static constexpr std::string_view prefixes[] = {
    "[0;31m[ERROR]", "[0;33m[WARNING]", "[0;34m[INFO]", "[0;32m[DEBUG]", "[0;37m[VERBOSE]",
  };
  auto* out = (u32)lvl > (u32)LogLevel::Warn ? s_out_file : s_err_file;
  const auto [time, ms] = get_time();
  const std::tm* time_tm = std::localtime(&time);
  fmt::println(out, "[{:%H:%M:%S}.{:03d}]\033{}\033[0m {}", *time_tm, ms, prefixes[(u32)lvl], str);
}

} // namespace kawa

int main(int argc, char* argv[]) {
  KAWA_UNUSED(argc);
  KAWA_UNUSED(argv);
  try {
    kawa::GameContext game;
    game.init();
    game.run();
  } catch (...) {
  }
  return 0;
}
