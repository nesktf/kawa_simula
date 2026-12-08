#include "assets/asset_manager.hpp"

#include "assets/font.hpp"
#include "assets/sound.hpp"
#include "assets/sprite.hpp"

#include "render/device.hpp"
#include "util/logger.hpp"

#include <unordered_map>

namespace kawa {

namespace {

constexpr auto missing_texture_pixels = []() {
  Array<u8, 4 * 16 * 16> pixels{};
  for (u32 y = 0; y < 16; ++y) {
    for (u32 x = 0; x < 16; ++x) {
      const bool magenta = ((x % 2) ^ (y % 2)) != 0;
      const size_t idx = (y * 16 + x) * 4;
      pixels[idx + 0] = magenta ? 0xFF : 0x00;
      pixels[idx + 1] = 0x00;
      pixels[idx + 2] = magenta ? 0xFF : 0x00;
      pixels[idx + 3] = 0xFF;
    }
  }
  return pixels;
}();

template<typename T>
using KeyMap = std::unordered_map<NamespacedKey, T, NamespacedKey::Hash>;

class Self {
public:
  Self(rhi::IRenderDevice& device_) : device(device_) {}

public:
  Ref<rhi::IRenderDevice> device;
  Vec<rhi::Texture> textures;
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

void destroy_textures() {
  for (rhi::Texture tex : self->textures) {
    self->device->destroy_texture(tex);
  }
  self->textures.clear();
}

void create_default_assets() {
  static constexpr rhi::TextureDesc missing_desc{
    .width = 16,
    .height = 16,
    .format = rhi::TextureFormat::RGBA8,
    .mipmaps = false,
    .sampler =
      {
        .min_filter = rhi::TextureFilter::Nearest,
        .mag_filter = rhi::TextureFilter::Nearest,
        .wrap_u = rhi::TextureWrap::Repeat,
        .wrap_v = rhi::TextureWrap::Repeat,
        .mipmaps = false,
      },
  };
  auto missing_tex = self->device->create_texture(missing_desc, missing_texture_pixels.data());
  kawa_assert(missing_tex.has_value(), "Failed to create default missing texture");
  self->textures.push_back(*missing_tex);

  const auto default_key = NamespacedKey::of("kawa", "missing");
  self->sprites.emplace_back(AssetManager::DEFAULT_SPRITE, *missing_tex, default_key,
                             SpriteArea{0, 0, 16, 16}, 16, 16);

  constexpr Array<SpriteId, 1> frames = {AssetManager::DEFAULT_SPRITE};
  constexpr Array<u16, 1> delays = {1};
  self->anims.emplace_back(AssetManager::DEFAULT_ANIM, default_key, frames, delays, true);

  self->fonts.emplace_back(AssetManager::DEFAULT_FONT, *missing_tex, default_key);
  self->bgm.emplace_back(AssetManager::DEFAULT_BGM, default_key);
  self->sfx.emplace_back(AssetManager::DEFAULT_SFX, default_key);
}

} // namespace

void AssetManager::initialize(rhi::IRenderDevice& device) {
  kawa_assert(!self.has_value(), "Asset manager already initialized");
  self.emplace(device);

  clear();
}

void AssetManager::destroy() {
  if (!self.has_value()) {
    return;
  }
  destroy_textures();
  self.reset();
}

void AssetManager::clear() {
  kawa_assert(self.has_value(), "Asset manager uninitialized");
  destroy_textures();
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
  create_default_assets();
}

size_t AssetManager::load_sprites_from_sheet(const chima::Spritesheet& sheet) {
  kawa_assert(self.has_value(), "Asset manager uninitialized");
  kawa_assert(sheet);
  if (sheet.width() == 0 || sheet.height() == 0) {
    return 0;
  }

  const rhi::TextureDesc tex_desc{
    .width = sheet.width(),
    .height = sheet.height(),
    .format = rhi::TextureFormat::RGBA8,
    .mipmaps = false,
    .sampler =
      {
        .min_filter = rhi::TextureFilter::Linear,
        .mag_filter = rhi::TextureFilter::Linear,
        .wrap_u = rhi::TextureWrap::ClampToEdge,
        .wrap_v = rhi::TextureWrap::ClampToEdge,
        .mipmaps = false,
      },
  };
  auto tex = self->device->create_texture(tex_desc, sheet.data());
  if (!tex) {
    kawa_error("Failed to upload sprite atlas texture ({}x{})", sheet.width(), sheet.height());
    return 0;
  }
  self->textures.push_back(*tex);

  size_t loaded = 0;
  for (const auto& sp : sheet.sprites()) {
    const std::string_view key_sv{sp.name, sp.name_len};
    auto parsed = NamespacedKey::parse(key_sv);
    if (!parsed) {
      kawa_warn("Skipping sprite with invalid key '{}'", key_sv);
      continue;
    }

    const auto id = static_cast<SpriteId>(self->sprites.size());
    self->sprites.emplace_back(id, *tex, *parsed, SpriteArea{sp.x, sp.y, sp.width, sp.height},
                               sheet.width(), sheet.height());
    self->sprite_map.insert_or_assign(*parsed, id);
    ++loaded;
  }
  return loaded;
}

size_t AssetManager::load_from_packages(const ModPackageList& packages) {
  kawa_assert(self.has_value(), "Asset manager uninitialized");

  SpriteAtlasBuilder builder;
  // load the sprites first to make sure anims point to valid sprites
  for (const auto& [mod_id, asset_list] : packages.assets) {
    for (const auto& sp : asset_list.sprites) {
      builder.add_from_zip(sp.archive, sp.path, sp.id);
    }
    for (const auto& atlas : asset_list.atlases) {
      builder.add_atlas_from_zip(atlas.archive, atlas.path, atlas.sprite);
    }
  }

  size_t loaded_sprites = 0;
  Vec<chima::Spritesheet> pages;
  const u32 page_count = builder.build_pages(pages, 4096, 1);
  if (page_count == 0) {
    kawa_error("Sprite page generation failed");
    return 0;
  }

  for (const auto& page : pages) {
    loaded_sprites += load_sprites_from_sheet(page);
  }

  size_t loaded_anims = 0;
  for (const auto& [mod_id, asset_list] : packages.assets) {
    for (const auto& anim : asset_list.anims) {
      // validating frame ids and delays was delegated to the modloader
      kawa_assert(!anim.frames.empty());

      Vec<SpriteId> frame_ids;
      frame_ids.reserve(anim.frames.size());
      for (const auto& frame_key : anim.frames) {
        frame_ids.push_back(find_sprite(frame_key));
      }

      Vec<u16> delays(anim.delay.begin(), anim.delay.end());
      kawa_assert(delays.size() == frame_ids.size());

      const auto id = static_cast<AnimId>(self->anims.size());
      self->anims.emplace_back(id, anim.id, frame_ids, delays, anim.loop);
      self->anim_map.insert_or_assign(anim.id, id);
      ++loaded_anims;
    }
  }

  kawa_info("Loaded {} sprites in {} atlas page(s) and {} anims", loaded_sprites, page_count,
            loaded_anims);
  return loaded_sprites + loaded_anims;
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
