#include "game.hpp"
#include "util/logger.hpp"

#include <sol/sol.hpp>

#include <string_view>

int main(int argc, char* argv[]) {
  std::string mods_dir = "build/mods";
  std::string saves_dir = "saves";
  std::string asset_dir = "build/";

  for (int i = 1; i < argc; ++i) {
    const std::string_view arg{argv[i]};
    if (arg == "--mods-dir" && i + 1 < argc) {
      mods_dir = argv[++i];
    } else if (arg == "--saves-dir" && i + 1 < argc) {
      saves_dir = argv[++i];
    } else if (arg == "--asset-dir" && i + 1 < argc) {
      asset_dir = argv[++i];
    }
  }

  try {
    kawa::Logger::set_level(kawa::LogLevel::Verbose);
    kawa::GameContext game(kawa::GamePaths(mods_dir, saves_dir, std::move(asset_dir)));
    game.init();
    game.run();
  } catch (const sol::error& ex) {
    kawa_error("Unhandled Lua exception: {}", ex.what());
    return 1;
  } catch (const std::exception& ex) {
    kawa_error("Unhandled exception: {}", ex.what());
    return 1;
  } catch (...) {
    kawa_error("Unhandled unknown exception");
    return 1;
  }
  return 0;
}
