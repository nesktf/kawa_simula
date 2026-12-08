#pragma once

#include "assets/sprite.hpp"
#include "package/mod_loader.hpp"

namespace kawa {

class SpriteData;
class AnimData;
class FontData;
class BGMData;
class SFXData;

class AssetManager {
private:
  AssetManager() = default;

public:
  static constexpr SpriteId DEFAULT_SPRITE = SPRITE_ID_DEFAULT;
  static constexpr AnimId DEFAULT_ANIM = ANIM_ID_DEFAULT;
  static constexpr FontId DEFAULT_FONT = FONT_ID_DEFAULT;
  static constexpr BGMId DEFAULT_BGM = BGM_ID_DEFAULT;
  static constexpr SFXId DEFAULT_SFX = SFX_ID_DEFAULT;

public:
  static void initialize(const stdfs::path& asset_dir, rhi::IRenderDevice& device);
  static void destroy();
  static void clear();

public:
  static size_t load_from_packages(const ModPackageList& packages);
  static size_t load_sprites_from_sheet(const chima::Spritesheet& sheet);

public:
  static SpriteId find_sprite(const NamespacedKey& key);
  static const SpriteData& get_sprite(SpriteId id);
  static size_t sprite_count();

  static AnimId find_anim(const NamespacedKey& key);
  static const AnimData& get_anim(AnimId id);
  static size_t anim_count();

  static FontId find_font(const NamespacedKey& key);
  static const FontData& get_font(FontId id);
  static size_t font_count();

  static BGMId find_bgm(const NamespacedKey& key);
  static const BGMData& get_bgm(BGMId id);
  static size_t bgm_count();

  static SFXId find_sfx(const NamespacedKey& key);
  static const SFXData& get_sfx(SFXId id);
  static size_t sfx_count();
};

} // namespace kawa
