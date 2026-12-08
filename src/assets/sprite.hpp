#pragma once

#include "render/device.hpp"
#include "util/identifier.hpp"

#define CHIMA_INCLUDE_IOSTREAM
#include <chimatools/chimatools.hpp>

namespace kawa {

struct SpriteArea {
  const u8* image_offset(const u8* data, u32 nchannels) const noexcept {
    // TODO
    KAWA_UNUSED(nchannels);
    return data;
  }

  u32 x, y;
  u32 width, height;
};

class SpriteData {
public:
  SpriteData(SpriteId id, rhi::Texture texture, const NamespacedKey& key, const SpriteArea& area);

public:
  SpriteId id() const noexcept { return _id; }

  rhi::Texture texture() const noexcept { return _texture; }

  const NamespacedKey& key() const noexcept { return _key; }

  SpriteArea area() const noexcept { return _area; }

public:
  SpriteId _id;
  rhi::Texture _texture;
  NamespacedKey _key;
  SpriteArea _area;
};

class AnimData {
public:
  AnimData(AnimId id, const NamespacedKey& key, Span<const SpriteId> frames,
           Span<const u16> delays);

public:
  AnimId id() const noexcept { return _id; }

  const NamespacedKey& key() const noexcept { return _key; }

  Span<const SpriteId> frames() const noexcept { return {_frames.data(), _frames.size()}; }

  Span<const u16> delays() const noexcept { return {_delays.data(), _delays.size()}; }

private:
  AnimId _id;
  NamespacedKey _key;
  Vec<SpriteId> _frames;
  Vec<u16> _delays;
};

struct SpriteAtlasEntryData {
  NamespacedKey sprite_key;
  SpriteArea area;
  u32 frames;
};

class SpriteAtlasBuilder {
public:
  struct SpriteImageData {
    chima::Image image;
    Vec<SpriteAtlasEntryData> sprites;
  };

public:
  SpriteAtlasBuilder();

public:
  SpriteAtlasBuilder& add_from_atlas_image(chima::Image&& image,
                                           Span<const SpriteAtlasEntryData> entries);
  SpriteAtlasBuilder& add_from_image(std::istream& stream, const NamespacedKey& key, u32 frames);
  chima::Expected<chima::Spritesheet> build() const;

public:
  void clear() { _images.clear(); }

private:
  Vec<SpriteImageData> _images;
};

} // namespace kawa
