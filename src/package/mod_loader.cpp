#include "package/mod_loader.hpp"

#include "util/identifier.hpp"
#include "util/logger.hpp"

#include <fmt/format.h>
#include <sol/sol.hpp>

#include <algorithm>
#include <filesystem>
#include <thread>

namespace kawa {

namespace {

struct Self {
  std::thread thread;
} self;

} // namespace

void ModPackageList::finalize_thread() {
  if (self.thread.joinable()) {
    self.thread.join();
  }
}

bool ModPackageList::validate_mod_id(std::string_view mod_id) {
  if (mod_id.empty() || mod_id.size() > NamespacedKey::MAX_NAMESPACE_LENGTH) {
    return false;
  }
  for (char c : mod_id) {
    const bool ok = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-';
    if (!ok) {
      return false;
    }
  }
  return true;
}

namespace {

using ModManifestData = ModPackageList::ManifestData;
using ModSpriteEntry = ModPackageList::SpriteEntry;
using ModFontEntry = ModPackageList::FontEntry;
using ModAtlasSpriteEntry = ModPackageList::AtlasSpriteEntry;
using ModAtlasEntry = ModPackageList::AtlasEntry;
using ModAnimEntry = ModPackageList::AnimEntry;
using ModBGMEntry = ModPackageList::BGMEntry;
using ModSFXEntry = ModPackageList::SFXEntry;
using ModAssetList = ModPackageList::AssetList;

ModAssetList parse_package_assets(std::string_view mod_id, ZZIP_DIR* archive, sol::table cfg) {
  kawa_assert(!mod_id.empty());
  kawa_assert(archive);
  kawa_assert(cfg.valid());

  const auto stat_file = [&](const char* path) -> Optional<ZZIP_STAT> {
    ZZIP_STAT zs;
    if (zzip_dir_stat(archive, path, &zs, 0) == -1) {
      return nullopt;
    }
    return zs;
  };

  struct KeyFile {
    NamespacedKey key;
    stdfs::path path;
  };

  const auto parse_key_file = [&](sol::table tbl) -> Optional<KeyFile> {
    const auto name = tbl.get_or<std::string_view>("name", "");
    const auto key = NamespacedKey::resolve(mod_id, name);
    if (!key) {
      return nullopt;
    }

    auto file = tbl.get_or<std::string>("file", "");
    if (file.empty() || !stat_file(file.c_str())) {
      return nullopt;
    }
    return {in_place, *key, std::move(file)};
  };

  ModAssetList assets;

  // sprites
  if (sol::optional<sol::table> sprites = cfg["sprites"]) {
    sprites->for_each([&](sol::object tbl_key, sol::object value) {
      KAWA_UNUSED(tbl_key);
      if (!value.is<sol::table>()) {
        return;
      }
      auto tbl = value.as<sol::table>();

      auto key_file = parse_key_file(tbl);
      if (!key_file) {
        return;
      }

      assets.sprites.emplace_back(archive, std::move(key_file->path), key_file->key);
    });
  }

  // fonts
  if (sol::optional<sol::table> fonts = cfg["fonts"]) {
    fonts->for_each([&](sol::object tbl_key, sol::object value) {
      KAWA_UNUSED(tbl_key);
      if (!value.is<sol::table>()) {
        return;
      }
      auto tbl = value.as<sol::table>();

      auto key_file = parse_key_file(tbl);
      if (!key_file) {
        return;
      }

      const auto pixel_size = tbl.get_or<u32>("size", 0);
      assets.fonts.emplace_back(archive, std::move(key_file->path), key_file->key, pixel_size);
    });
  }

  // anims
  if (sol::optional<sol::table> anims = cfg["anims"]) {
    anims->for_each([&](sol::object tbl_key, sol::object value) {
      KAWA_UNUSED(tbl_key);
      if (!value.is<sol::table>()) {
        return;
      }
      auto tbl = value.as<sol::table>();

      const auto name = tbl.get_or<std::string>("name", "");
      const auto key = NamespacedKey::resolve(mod_id, name);
      if (!key) {
        return;
      }

      sol::optional<sol::table> tbl_delays = tbl["delay"];
      if (!tbl_delays) {
        return;
      }

      Vec<u32> delay;
      tbl_delays->for_each([&](sol::object tbl_key2, sol::object delay_value) {
        KAWA_UNUSED(tbl_key2);
        if (delay_value.is<u32>()) {
          delay.push_back(delay_value.as<u32>());
        }
      });
      if (delay.empty()) {
        return;
      }

      Vec<NamespacedKey> frame_keys;
      if (sol::optional<sol::table> tbl_frames = tbl["frames"]) {
        tbl_frames->for_each([&](sol::object tbl_key2, sol::object name_value) {
          KAWA_UNUSED(tbl_key2);
          if (!name_value.is<std::string_view>()) {
            return;
          }
          auto id = NamespacedKey::resolve(mod_id, name_value.as<std::string_view>());
          if (!id) {
            return;
          }
          frame_keys.push_back(*key);
        });

        if (delay.size() > frame_keys.size()) {
          for (size_t i = frame_keys.size(); i < delay.size(); ++i) {
            frame_keys.push_back(NamespacedKey::of("base", "missing_sprite"));
          }
        } else if (delay.size() < frame_keys.size()) {
          for (size_t i = delay.size(); i < frame_keys.size(); ++i) {
            delay.push_back(1);
          }
        }
      } else {
        for (size_t i = 0; i < delay.size(); ++i) {
          const auto frame_name = fmt::format("{}.{}", key->key_name(), i);
          const auto frame_key = NamespacedKey::resolve(mod_id, frame_name);
          if (frame_key) {
            frame_keys.push_back(*frame_key);
          } else {
            frame_keys.push_back(NamespacedKey::of("base", "missing_sprite"));
          }
        }
      }
      const auto loop = tbl.get_or("loop", true);
      assets.anims.emplace_back(*key, std::move(frame_keys), std::move(delay), loop);
    });
  }

  // atlases
  if (sol::optional<sol::table> atlases = cfg["atlases"]) {
    atlases->for_each([&](sol::object tbl_key, sol::object value) {
      KAWA_UNUSED(tbl_key);
      if (!value.is<sol::table>()) {
        return;
      }
      auto tbl = value.as<sol::table>();

      auto file = tbl.get_or<std::string>("file", "");
      if (file.empty() || !stat_file(file.c_str())) {
        return;
      }

      sol::optional<sol::table> sprites_tbl = tbl["sprites"];
      if (!sprites_tbl) {
        return;
      }

      Vec<ModAtlasSpriteEntry> sprites;
      sprites_tbl->for_each([&](sol::object tbl_key2, sol::object sprite_value) {
        KAWA_UNUSED(tbl_key2);
        if (!sprite_value.is<sol::table>()) {
          return;
        }
        auto sprite_tbl = sprite_value.as<sol::table>();
        const auto name = sprite_tbl.get_or<std::string_view>("name", "");
        const auto id = NamespacedKey::resolve(mod_id, name);
        if (!id) {
          return;
        }
        const auto x = sprite_tbl.get_or<u32>("x", 0);
        const auto y = sprite_tbl.get_or<u32>("y", 0);
        const auto w = sprite_tbl.get_or<u32>("w", 1);
        const auto h = sprite_tbl.get_or<u32>("h", 1);
        sprites.emplace_back(*id, x, y, w, h);
      });

      assets.atlases.emplace_back(archive, std::move(file), std::move(sprites));
    });
  }

  // bgm
  if (sol::optional<sol::table> bgm = cfg["bgm"]) {
    bgm->for_each([&](sol::object tbl_key, sol::object value) {
      KAWA_UNUSED(tbl_key);
      if (!value.is<sol::table>()) {
        return;
      }
      auto tbl = value.as<sol::table>();

      auto key_file = parse_key_file(tbl);
      if (!key_file) {
        return;
      }
      const auto title = LangKey::resolve(mod_id, tbl.get_or<std::string_view>("title", ""));
      const auto desc = LangKey::resolve(mod_id, tbl.get_or<std::string_view>("desc", ""));
      const auto artist = LangKey::resolve(mod_id, tbl.get_or<std::string_view>("artist", ""));
      const auto loop_start = std::max(tbl.get_or("loop_start", 0.f), 0.f);
      const auto loop_end = tbl.get_or("loop_start", -1.f);
      const auto volume = std::max(tbl.get_or("volume", 1.f), 0.f);
      assets.bgm.emplace_back(archive, std::move(key_file->path), key_file->key, title, desc,
                              artist, loop_start, loop_end, volume);
    });
  }

  // sfx
  if (sol::optional<sol::table> sfx = cfg["sfx"]) {
    sfx->for_each([&](sol::object tbl_key, sol::object value) {
      KAWA_UNUSED(tbl_key);
      if (!value.is<sol::table>()) {
        return;
      }
      auto tbl = value.as<sol::table>();

      auto key_file = parse_key_file(tbl);
      if (!key_file) {
        return;
      }
      const auto cooldown = tbl.get_or<u32>("cooldown", 0);
      const auto volume = std::max(tbl.get_or("volume", 1.f), 0.f);
      const auto loopable = tbl.get_or("loop", true);
      assets.sfx.emplace_back(archive, std::move(key_file->path), key_file->key, cooldown, volume,
                              loopable);
    });
  }

  return assets;
}

void load_archive(ModPackageList& packages, const stdfs::path& kawa_path, sol::state_view lua) {
  auto archive = open_zip_dir(kawa_path.c_str());
  if (!archive) {
    kawa_error("Failed to open mod package '{}' (code: {})", kawa_path.string(),
               static_cast<i32>(archive.error()));
    return;
  }
  const auto file_path = fmt::format("{}/modconfig.lua", kawa_path.c_str());
  auto file = open_zip_file(archive->get(), file_path.c_str());
  if (!file) {
    kawa_error("Failed to open modconfig.lua in package '{}' (code: {})", kawa_path.c_str(),
               static_cast<i32>(file.error()));
    return;
  }

  sol::protected_function cfg_chunk;
  {
    struct ReaderState {
      ZZIP_FILE* fp;
      char buf[2048];
      bool error;
    } st{};

    st.fp = file->get();

    const lua_Reader reader = +[](lua_State* L, void* user, size_t* size) -> const char* {
      auto& st = *static_cast<ReaderState*>(user);
      KAWA_UNUSED(L);
      const auto n = zzip_file_read(st.fp, st.buf, sizeof(st.buf));
      if (n < 0) {
        st.error = true;
        *size = 0;
        return nullptr;
      }
      if (n == 0) {
        *size = 0;
        return nullptr;
      }
      *size = static_cast<size_t>(n);
      return st.buf;
    };

    const auto cname = fmt::format("@/{}:modconfig.lua", kawa_path.c_str());
    const auto L = lua.lua_state();
    const DeferFn pop_def = [&]() {
      lua_pop(L, 1); // make sure to pop the error/function from the stack
    };
    const int status = lua_load(L, reader, &st, cname.c_str(), "t");
    if (status != 0 || st.error) {
      const char* err = lua_tostring(L, -1);
      kawa_error("Failed to load modconfig.lua in package '{}': {}", kawa_path.c_str(), err);
      return;
    }

    cfg_chunk = sol::protected_function{L, -1};
  }

  sol::environment cfg_env(lua, sol::create);
  cfg_env["_G"] = cfg_env;
  sol::set_environment(cfg_env, cfg_chunk);

  auto cfg_res = cfg_chunk();
  if (!cfg_res.valid() || cfg_res.get_type() != sol::type::table) {
    if (!cfg_res.valid()) {
      sol::error e = cfg_res;
      kawa_error("Error executing modconfig.lua in package '{}': {}", kawa_path.c_str(), e.what());
    } else {
      kawa_error("modconfig.lua in mod package '{}' did not return a table", kawa_path.c_str());
    }
    return;
  }

  auto cfg = cfg_res.get<sol::table>();
  auto id = cfg.get_or<std::string>("id", "");
  auto author = cfg.get_or<std::string>("author", "");
  auto version = cfg.get_or<std::string>("version", "");
  auto entrypoint = cfg.get_or<std::string>("entrypoint", "main.lua");
  auto lang_dir = cfg.get_or<std::string>("lang_dir", "lang");
  const auto name_raw = cfg.get_or<std::string>("name", "");
  const auto desc_raw = cfg.get_or<std::string>("desc", "");

  if (!ModPackageList::validate_mod_id(id) || author.empty() || name_raw.empty()) {
    kawa_error("Invalid modconfig.lua manifest in package '{}'", kawa_path.c_str());
    return;
  }

  auto it = std::find_if(packages.mods.begin(), packages.mods.end(),
                         [&](const ModManifestData& mod) -> bool { return mod.id == id; });
  if (it != packages.mods.end()) {
    kawa_error("Duplicate mod id '{}' in package '{}'", id, kawa_path.c_str());
    return;
  }

  const size_t lang_count = packages.lang_store.load_from_zip(archive->get(), id, lang_dir);
  kawa_debug("Mod manifest for package '{}' loaded, {} lang entries", id, lang_count);

  ModManifestData mod{
    .kawa_path = kawa_path,
    .archive = *std::move(archive),
    .id = id,
    .author = std::move(author),
    .name_key = LangKey::of(id, name_raw),
    .desc_key =
      desc_raw.empty() ? Optional<LangKey>{} : Optional<LangKey>{LangKey::of(id, desc_raw)},
    .version = std::move(version),
    .entrypoint = std::move(entrypoint),
  };
  auto assets = parse_package_assets(id, mod.archive.get(), cfg);
  packages.mods.push_back(std::move(mod));
  packages.assets.try_emplace(std::move(id), std::move(assets));
}

} // namespace

std::future<ModPackageList> ModPackageList::scan_and_load(const stdfs::path& mods_dir) {
  std::packaged_task<ModPackageList()> task{[mods_dir]() -> ModPackageList {
    ModPackageList res;

    std::error_code ec;
    if (!stdfs::exists(mods_dir, ec) || !stdfs::is_directory(mods_dir, ec)) {
      kawa_error("Mod directory '{}' not found", mods_dir.c_str());
      return res;
    }

    Vec<stdfs::path> archives;
    for (const auto& entry : stdfs::directory_iterator(mods_dir, ec)) {
      if (!entry.is_regular_file(ec)) {
        continue;
      }
      if (entry.path().extension() == ".kawa") {
        archives.push_back(entry.path());
      }
    }
    // std::sort(archives.begin(), archives.end());

    sol::state lua;
    for (const auto& path : archives) {
      load_archive(res, path, lua);
    }
    return res;
  }};
  auto fut = task.get_future();
  self.thread = std::thread{std::move(task)};
  return fut;
}

} // namespace kawa
