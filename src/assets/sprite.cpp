#include "assets/sprite.hpp"

namespace kawa {

SpriteData::SpriteData(SpriteId id, TextureId texture, const NamespacedKey& key,
                       const SpriteArea& area) :
    _id(id), _texture(texture), _key(key), _area(area) {
  kawa_assert(texture != TEXTURE_ID_NONE);
}

AnimData::AnimData(AnimId id, const NamespacedKey& key, Span<const SpriteId> frames,
                   Span<const u16> delays) :
    _id(id), _key(key), _frames(frames.begin(), frames.end()),
    _delays(delays.begin(), delays.end()) {}

SpriteAtlasBuilder::SpriteAtlasBuilder() : _images() {}

SpriteAtlasBuilder&
SpriteAtlasBuilder::add_from_atlas_image(chima::Image&& image,
                                         Span<const SpriteAtlasEntryData> entries) {
  kawa_assert(!entries.empty());
  Vec<SpriteAtlasEntryData> sprites;
  sprites.reserve(entries.size());
  sprites.insert(sprites.begin(), entries.begin(), entries.end());
  _images.emplace_back(std::move(image), std::move(sprites));
  return *this;
}

SpriteAtlasBuilder& SpriteAtlasBuilder::add_from_image(std::istream& stream,
                                                       const NamespacedKey& key, u32 frames) {
  auto image = chima::Image::load(stream, CHIMA_DEPTH_8U, CHIMA_IMAGE_FLIP_Y);
  if (image) {
    Vec<SpriteAtlasEntryData> sprites;
    sprites.emplace_back(key, SpriteArea{0, 0, image->width(), image->height()}, frames);
    _images.emplace_back(*std::move(image), std::move(sprites));
  }
  return *this;
}

chima::Expected<chima::Spritesheet> SpriteAtlasBuilder::build() const {
  chima::AtlasBuff buff;
  for (const auto& [image, sprites] : _images) {
    const auto* data = image.data_u8();
    kawa_assert(data);
    for (const auto& [key, area, frames] : sprites) {
      // TODO: this isn't correct, we need a way to tell the buffer the image stride,
      //       we have to add chima::ImageView in chimatools
      buff.append(area.image_offset(data, image.channels()), area.width, area.height,
                  CHIMA_DEPTH_8U, frames, key.as_view());
    }
  }
  return chima::Spritesheet::create(buff, CHIMA_DEPTH_8U, nullptr);
}

} // namespace kawa
