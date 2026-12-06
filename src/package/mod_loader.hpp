#pragma once

#include "package/lang_store.hpp"
#include "util/identifier.hpp"

#include <filesystem>

namespace kawa {

namespace stdfs = std::filesystem;

struct ModPackageList {
public:
  static bool validate_mod_id(std::string_view mod_id);

public:
  struct ManifestData {
    stdfs::path kawa_path;
    ZZipDir archive;
    std::string id;
    std::string author;
    LangKey name_key;
    Optional<LangKey> desc_key;
    std::string version;
    std::string entrypoint;
  };

  struct SpriteEntry {
    ZZIP_DIR* archive; // owned by ManifestData
    stdfs::path path;  // relative to archive root
    NamespacedKey id;
  };

  struct FontEntry {
    ZZIP_DIR* archive; // owned by ManifestData
    stdfs::path path;  // relative to archive root
    NamespacedKey id;
    u32 pixel_size;
  };

  struct AtlasSpriteEntry {
    NamespacedKey name;
    u32 x, y;
    u32 width, height;
  };

  struct AtlasEntry {
    ZZIP_DIR* archive; // owned by ManifestData
    stdfs::path path;  // relative to archive root
    Vec<AtlasSpriteEntry> sprite;
  };

  struct AnimEntry {
    NamespacedKey id;
    Vec<NamespacedKey> frames;
    Vec<u32> delay;
    bool loop;
  };

  struct BGMEntry {
    ZZIP_DIR* archive; // owned by ManifestData
    stdfs::path path;  // relative to archive root
    NamespacedKey id;
    Optional<LangKey> title;
    Optional<LangKey> desc;
    Optional<LangKey> artist;
    f32 loop_start; // always >= 0
    f32 loop_end;   // < 0 marks eof
    f32 volume;     // always >= 0
  };

  struct SFXEntry {
    ZZIP_DIR* archive; // owned by ManifestData
    stdfs::path path;  // relative to archive root
    NamespacedKey id;
    u32 cooldown;
    f32 volume; // always >= 0
    bool loopable;
  };

  struct AssetList {
    Vec<SpriteEntry> sprites;
    Vec<FontEntry> fonts;
    Vec<AtlasEntry> atlases;
    Vec<AnimEntry> anims;
    Vec<BGMEntry> bgm;
    Vec<SFXEntry> sfx;
  };

public:
  static void scan_and_load(const stdfs::path& mod_path, ModPackageList& packages,
                            std::atomic<bool>& ready);
  static void finalize_thread();

public:
  LangStore lang_store;
  Vec<ManifestData> mods;
  std::unordered_map<std::string, AssetList> assets;
};

} // namespace kawa
