#pragma once

#include "render/device.hpp"
#include "util/identifier.hpp"

namespace kawa {

class FontData {
public:
  FontData(FontId id, rhi::Texture texture, const NamespacedKey& key) :
      _id(id), _texture(texture), _key(key) {
    kawa_assert(texture != rhi::TEXTURE_NONE);
  }

public:
  FontId id() const noexcept { return _id; }

  rhi::Texture texture() const noexcept { return _texture; }

  const NamespacedKey& key() const noexcept { return _key; }

private:
  // TODO: add freetype things here
  FontId _id;
  rhi::Texture _texture;
  NamespacedKey _key;
};

} // namespace kawa
