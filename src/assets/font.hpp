#pragma once

#include "core.hpp"
#include "util/identifier.hpp"

namespace kawa {

class FontData {
public:
  FontData(FontId id, TextureId texture, const NamespacedKey& key) :
      _id(id), _texture(texture), _key(key) {
    kawa_assert(texture != TEXTURE_ID_NONE);
  }

public:
  FontId id() const noexcept { return _id; }

  TextureId texture() const noexcept { return _texture; }

  const NamespacedKey& key() const noexcept { return _key; }

private:
  // TODO: add freetype things here
  FontId _id;
  TextureId _texture;
  NamespacedKey _key;
};

} // namespace kawa
