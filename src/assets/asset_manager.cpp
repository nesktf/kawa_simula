#include "assets/asset_manager.hpp"

#include "assets/font.hpp"
#include "assets/sound.hpp"
#include "assets/sprite.hpp"

#include "util/logger.hpp"

#include <unordered_map>

namespace kawa {

namespace {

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
using KeyMap = std::unordered_map<NamespacedKey, T, NamespacedKey::Hash>;

struct Self {
  Vec<SpriteData> sprites;
  Vec<AnimData> anims;
  Vec<FontData> fonts;
  Vec<BGMData> bgm;
  Vec<SFXData> sfx;
  KeyMap<SpriteId> sprite_map;
  KeyMap<AnimId> anim_map;
  KeyMap<FontId> font_map;
  KeyMap<BGMId> bgm_map;
  KeyMap<SFXId> sfx_map;
};

Optional<Self> self;

} // namespace

void AssetManager::initialize() {
  // this should be initialized after the render context
  kawa_assert(!self.has_value(), "Asset manager already initialized");
  self.emplace();
  clear();
  kawa_info("Asset manager initialized");
}

void AssetManager::destroy() {
  // and destroyed before the render context
  if (!self.has_value()) {
    return;
  }
  clear();
  self.reset();
}

void AssetManager::clear() {
  kawa_assert(self.has_value(), "Asset manager uninitialized");
  self->sprites.clear();
  self->anims.clear();
  self->fonts.clear();
  self->bgm.clear();
  self->sfx.clear();
  self->sprite_map.clear();
  self->anim_map.clear();
  self->font_map.clear();
  self->bgm_map.clear();
  self->sfx_map.clear();
  kawa_todo("Load default assets");
}

size_t AssetManager::load_sprites_and_anims(chima::Spritesheet& sheet) {
  kawa_assert(self.has_value(), "Asset manager uninitialized");
  KAWA_UNUSED(sheet);
  kawa_todo("Load sprites");
  return 0;
}

SpriteId AssetManager::find_sprite(const NamespacedKey& key) {
  kawa_assert(self.has_value(), "Asset manager uninitialized");
  auto it = self->sprite_map.find(key);
  return it == self->sprite_map.end() ? DEFAULT_SPRITE : it->second;
}

const SpriteData& AssetManager::get_sprite(SpriteId id) {
  kawa_assert(self.has_value(), "Asset manager uninitialized");
  const auto idx = static_cast<size_t>(id);
  if (idx >= self->sprites.size()) {
    return self->sprites[0];
  }
  return self->sprites[idx];
}

size_t AssetManager::sprite_count() {
  kawa_assert(self.has_value(), "Asset manager uninitialized");
  return self->sprites.size();
}

AnimId AssetManager::find_anim(const NamespacedKey& key) {
  kawa_assert(self.has_value(), "Asset manager uninitialized");
  auto it = self->anim_map.find(key);
  return it == self->anim_map.end() ? DEFAULT_ANIM : it->second;
}

const AnimData& AssetManager::get_anim(AnimId id) {
  kawa_assert(self.has_value(), "Asset manager uninitialized");
  const auto idx = static_cast<size_t>(id);
  if (idx >= self->anims.size()) {
    return self->anims[0];
  }
  return self->anims[idx];
}

size_t AssetManager::anim_count() {
  kawa_assert(self.has_value(), "Asset manager uninitialized");
  return self->anims.size();
}

FontId AssetManager::find_font(const NamespacedKey& key) {
  kawa_assert(self.has_value(), "Asset manager uninitialized");
  auto it = self->font_map.find(key);
  return it == self->font_map.end() ? DEFAULT_FONT : it->second;
}

const FontData& AssetManager::get_font(FontId id) {
  kawa_assert(self.has_value(), "Asset manager uninitialized");
  const auto idx = static_cast<size_t>(id);
  if (idx >= self->fonts.size()) {
    return self->fonts[0];
  }
  return self->fonts[idx];
}

size_t AssetManager::font_count() {
  kawa_assert(self.has_value(), "Asset manager uninitialized");
  return self->fonts.size();
}

BGMId AssetManager::find_bgm(const NamespacedKey& key) {
  kawa_assert(self.has_value(), "Asset manager uninitialized");
  auto it = self->bgm_map.find(key);
  return it == self->bgm_map.end() ? DEFAULT_BGM : it->second;
}

const BGMData& AssetManager::get_bgm(BGMId id) {
  kawa_assert(self.has_value(), "Asset manager uninitialized");
  const auto idx = static_cast<size_t>(id);
  if (idx >= self->bgm.size()) {
    return self->bgm[0];
  }
  return self->bgm[idx];
}

size_t AssetManager::bgm_count() {
  kawa_assert(self.has_value(), "Asset manager uninitialized");
  return self->bgm.size();
}

SFXId AssetManager::find_sfx(const NamespacedKey& key) {
  kawa_assert(self.has_value(), "Asset manager uninitialized");
  auto it = self->sfx_map.find(key);
  return it == self->sfx_map.end() ? DEFAULT_SFX : it->second;
}

const SFXData& AssetManager::get_sfx(SFXId id) {
  kawa_assert(self.has_value(), "Asset manager uninitialized");
  const auto idx = static_cast<size_t>(id);
  if (idx >= self->sfx.size()) {
    return self->sfx[0];
  }
  return self->sfx[idx];
}

size_t AssetManager::sfx_count() {
  kawa_assert(self.has_value(), "Asset manager uninitialized");
  return self->sfx.size();
}

} // namespace kawa
