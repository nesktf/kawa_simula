#pragma once

#include "assets/sprite.hpp"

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
  static constexpr SpriteId DEFAULT_SPRITE = (SpriteId)0;
  static constexpr AnimId DEFAULT_ANIM = (AnimId)0;
  static constexpr FontId DEFAULT_FONT = (FontId)0;
  static constexpr BGMId DEFAULT_BGM = (BGMId)0;
  static constexpr SFXId DEFAULT_SFX = (SFXId)0;

public:
  static void initialize();
  static void destroy();
  static void clear();

public:
  static size_t load_sprites_and_anims(chima::Spritesheet& sheet);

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
