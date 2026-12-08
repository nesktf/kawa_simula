#include "assets/sprite.hpp"

#include "util/io.hpp"
#include "util/logger.hpp"

namespace kawa {

SpriteData::SpriteData(SpriteId id, rhi::Texture texture, const NamespacedKey& key,
                       const SpriteArea& area, u32 tex_width, u32 tex_height, Vec2f32 pivot) :
    _id(id), _texture(texture), _key(key), _area(area),
    _uv_rect{
      static_cast<f32>(area.x) / static_cast<f32>(tex_width),
      static_cast<f32>(area.y) / static_cast<f32>(tex_height),
      static_cast<f32>(area.x + area.width) / static_cast<f32>(tex_width),
      static_cast<f32>(area.y + area.height) / static_cast<f32>(tex_height),
    },
    _size{static_cast<f32>(area.width), static_cast<f32>(area.height)}, _pivot(pivot) {
  kawa_assert(texture != rhi::TEXTURE_NONE);
  kawa_assert(tex_width > 0 && tex_height > 0);
}

AnimData::AnimData(AnimId id, const NamespacedKey& key, Span<const SpriteId> frames,
                   Span<const u16> delays, bool loop) :
    _id(id), _key(key), _frames(frames.begin(), frames.end()),
    _delays(delays.begin(), delays.end()), _loop(loop) {}

SpriteAtlasBuilder::SpriteAtlasBuilder() {}

SpriteAtlasBuilder&
SpriteAtlasBuilder::add_from_atlas_image(chima::Image&& image,
                                         Span<const AtlasSpriteEntry> entries) {
  kawa_assert(!entries.empty());
  Vec<AtlasSpriteEntry> sprites(entries.begin(), entries.end());
  _images.emplace_back(std::move(image), std::move(sprites));
  return *this;
}

bool SpriteAtlasBuilder::add_from_zip(ZZIP_DIR* archive, const stdfs::path& path,
                                      const NamespacedKey& key) {
  kawa_assert(archive);
  ZZipChimaLoader loader(archive);
  auto image = loader.load_image_file(path.c_str(), CHIMA_DEPTH_8U);
  if (!image) {
    kawa_error("Failed to load sprite image '{}' ({})", path.c_str(), image.error().what());
    return false;
  }
  Vec<AtlasSpriteEntry> sprites;
  sprites.emplace_back(key, 0, 0, image->width(), image->height());
  _images.emplace_back(SpriteImageData{std::move(*image), std::move(sprites)});
  return true;
}

bool SpriteAtlasBuilder::add_atlas_from_zip(ZZIP_DIR* archive, const stdfs::path& path,
                                            Span<const AtlasSpriteEntry> entries) {
  if (entries.empty()) {
    return true;
  }
  ZZipChimaLoader loader(archive);
  auto image = loader.load_image_file(path.c_str(), CHIMA_DEPTH_8U);
  if (!image) {
    kawa_error("Failed to load atlas image '{}' ({})", path.c_str(), image.error().what());
    return false;
  }
  add_from_atlas_image(std::move(*image), entries);
  return true;
}

u32 SpriteAtlasBuilder::build_pages(Vec<chima::Spritesheet>& pages, u32 max_dim, u32 padding) {
  _pending.clear();
  for (const auto& img_data : _images) {
    for (const auto& sp : img_data.sprites) {
      _pending.emplace_back(img_data.image, sp);
    }
  }

  if (_pending.empty()) {
    return 0;
  }

  const chima::SpritesheetOpts opts{
    .padding = padding,
    .max_width = max_dim,
    .max_height = max_dim,
    .flags = CHIMA_SHEET_BASE2_DIMS,
    .background = {.r = 0, .g = 0, .b = 0, .a = 0},
    .method = CHIMA_PACK_SKYLINE_BF,
  };

  chima::AtlasBuff atlas_buff;
  const auto try_pack_range = [&](size_t start, size_t end) {
    atlas_buff.clear();
    for (size_t i = start; i < end; ++i) {
      const auto& p = _pending[i];
      const auto st = atlas_buff.append_subimage(*p.image, p.entry->x, p.entry->y, p.entry->width,
                                                 p.entry->height, 0, p.entry->name.as_view());
      if (st != CHIMA_OK) {
        kawa_warn("Skipping invalid subimage '{}' ({}x{} at {},{})", p.entry->name.as_view(),
                  p.entry->width, p.entry->height, p.entry->x, p.entry->y);
      }
    }
    return chima::Spritesheet::create(atlas_buff, CHIMA_DEPTH_8U, &opts);
  };

  size_t cursor = 0;
  u32 count = 0;
  while (cursor < _pending.size()) {
    // try packing all remaining sprites into one page first
    if (auto full = try_pack_range(cursor, _pending.size())) {
      pages.push_back(std::move(*full));
      ++count;
      break;
    }

    // else do a binary search for the largest one that fits in max_dim
    size_t lo = cursor + 1;
    size_t hi = _pending.size();
    Optional<chima::Spritesheet> best;
    size_t best_end = cursor;
    while (lo <= hi) {
      const size_t mid = lo + (hi - lo) / 2;
      if (auto sheet = try_pack_range(cursor, mid)) {
        best = std::move(*sheet);
        best_end = mid;
        lo = mid + 1;
      } else {
        if (mid == cursor + 1) {
          break;
        }
        hi = mid - 1;
      }
    }

    if (!best) {
      kawa_error("Sprite '{}' exceeds max atlas dimension {}x{}",
                 _pending[cursor].entry->name.as_view(), max_dim, max_dim);
      ++cursor;
      continue;
    }
    pages.push_back(std::move(*best));
    cursor = best_end;
    ++count;
  }
  return count;
}

} // namespace kawa
