#pragma once

#include "render/device.hpp"
#include "util/identifier.hpp"

#include <chimatools/chimatools.hpp>
#include <zzip/zzip.h>

#include <filesystem>

namespace kawa {

namespace stdfs = std::filesystem;

struct SpriteArea {
  u32 x, y;
  u32 width, height;
};

class SpriteData {
public:
  SpriteData(SpriteId id, rhi::Texture texture, const NamespacedKey& key, const SpriteArea& area,
             u32 tex_width, u32 tex_height, Vec2f32 pivot = {0.5f, 0.5f});

public:
  SpriteId id() const noexcept { return _id; }

  rhi::Texture texture() const noexcept { return _texture; }

  const NamespacedKey& key() const noexcept { return _key; }

  SpriteArea area() const noexcept { return _area; }

  ran::Vec4f32 uv_rect() const noexcept { return _uv_rect; }

  Vec2f32 size() const noexcept { return _size; }

  Vec2f32 pivot() const noexcept { return _pivot; }

private:
  SpriteId _id;
  rhi::Texture _texture;
  NamespacedKey _key;
  SpriteArea _area;
  ran::Vec4f32 _uv_rect;
  Vec2f32 _size;
  Vec2f32 _pivot;
};

class AnimData {
public:
  AnimData(AnimId id, const NamespacedKey& key, Span<const SpriteId> frames,
           Span<const u16> delays, bool loop);

public:
  AnimId id() const noexcept { return _id; }

  const NamespacedKey& key() const noexcept { return _key; }

  Span<const SpriteId> frames() const noexcept { return {_frames.data(), _frames.size()}; }

  Span<const u16> delays() const noexcept { return {_delays.data(), _delays.size()}; }

  bool loop() const noexcept { return _loop; }

private:
  AnimId _id;
  NamespacedKey _key;
  Vec<SpriteId> _frames;
  Vec<u16> _delays;
  bool _loop;
};

struct AtlasSpriteEntry {
  NamespacedKey name;
  u32 x, y;
  u32 width, height;
};

class SpriteAtlasBuilder {
public:
  struct PendingEntry {
    Ref<const chima::Image> image;
    Ref<const AtlasSpriteEntry> entry;
  };

  struct SpriteImageData {
    chima::Image image;
    Vec<AtlasSpriteEntry> sprites;
  };

public:
  SpriteAtlasBuilder();

public:
  SpriteAtlasBuilder& add_from_atlas_image(chima::Image&& image,
                                           Span<const AtlasSpriteEntry> entries);
  bool add_from_zip(ZZIP_DIR* archive, const stdfs::path& path, const NamespacedKey& key);
  bool add_atlas_from_zip(ZZIP_DIR* archive, const stdfs::path& path,
                          Span<const AtlasSpriteEntry> entries);
  u32 build_pages(Vec<chima::Spritesheet>& pages, u32 max_dim = 4096, u32 padding = 1);

public:
  void clear() {
    _images.clear();
    _pending.clear();
  }

  bool empty() const noexcept { return _images.empty(); }

private:
  Vec<SpriteImageData> _images;
  Vec<PendingEntry> _pending;
};

} // namespace kawa
