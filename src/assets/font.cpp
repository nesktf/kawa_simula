#include "assets/font.hpp"

#include "util/logger.hpp"

#include <algorithm>
#include <cstring>
#include <unordered_map>

namespace kawa {

namespace {

constexpr u32 INITIAL_ATLAS_DIM = 512;
constexpr u32 MAX_ATLAS_DIM = 2048;
constexpr u32 GLYPH_PAD = 1;

struct GlyphKey {
  u32 codepoint = 0;
  u16 pixel_size = 0;
  u8 outline_px = 0;

  bool operator==(const GlyphKey&) const = default;
};

struct GlyphKeyHash {
  size_t operator()(const GlyphKey& k) const noexcept {
    const u64 packed = (static_cast<u64>(k.codepoint) << 24) |
                       (static_cast<u64>(k.pixel_size) << 8) | static_cast<u64>(k.outline_px);
    return std::hash<u64>{}(packed);
  }
};

using GlyphMap = std::unordered_map<GlyphKey, FontData::GlyphMetrics, GlyphKeyHash>;

struct FontAtlas {
  rhi::Texture tex;
  u32 width, height;
  u32 cursor_x, cursor_y;
  u32 shelf_h;
};

Optional<FontAtlas> create_atlas(rhi::IRenderDevice& device, u32 width, u32 height) {
  const rhi::TextureDesc desc{
    .width = width,
    .height = height,
    .format = rhi::TextureFormat::RG8,
    .mipmaps = false,
    .sampler =
      {
        .min_filter = rhi::TextureFilter::Nearest,
        .mag_filter = rhi::TextureFilter::Nearest,
        .wrap_u = rhi::TextureWrap::ClampToEdge,
        .wrap_v = rhi::TextureWrap::ClampToEdge,
        .mipmaps = false,
      },
  };
  Vec<u8> zeros(static_cast<size_t>(width) * height * 2, 0);
  if (auto tex = device.create_texture(desc, zeros.data())) {
    return {in_place, *tex, width, height, GLYPH_PAD, GLYPH_PAD, 0};
  }
  return nullopt;
}

void setup_ft_stream(FT_StreamRec& str, ZZIP_FILE* fp, size_t st_size) {
  str.base = nullptr;
  str.size = static_cast<unsigned long>(st_size);
  str.pos = 0;
  str.descriptor.pointer = fp;
  str.read = +[](FT_Stream stream, unsigned long offset, unsigned char* buffer,
                 unsigned long count) -> zzip_size_t {
    auto* fp = static_cast<ZZIP_FILE*>(stream->descriptor.pointer);
    kawa_assert(fp);
    if (zzip_seek(fp, static_cast<zzip_off_t>(offset), SEEK_SET) < 0 || count == 0) {
      return 0;
    }
    const auto n = zzip_file_read(fp, buffer, count);
    return n > 0 ? static_cast<unsigned long>(n) : 0;
  };
  str.close = +[](FT_Stream stream) {
    stream->descriptor.pointer = nullptr;
  };
}

} // namespace

struct FontData::Impl {
public:
  Impl(rhi::IRenderDevice& dev, ZZipFile&& file, size_t st_size) :
      device(dev), zip_file(std::move(file)), glyph_cache(), face(), stroker() {
    setup_ft_stream(ft_stream, zip_file.get(), st_size);
  }

  ~Impl() {
    if (atlas) {
      device->destroy_texture(atlas->tex);
    }
    if (stroker) {
      FT_Stroker_Done(stroker);
    }
    if (face) {
      FT_Done_Face(face);
    }
  }

  KAWA_NO_MOVE(Impl);
  KAWA_NO_COPY(Impl);

public:
  bool recreate_atlas(u32 new_w, u32 new_h) {
    if (auto new_atlas = create_atlas(device, new_w, new_h)) {
      atlas = std::move(new_atlas);
      glyph_cache.clear();
      return true;
    }
    return false;
  }

  bool set_pixel_size(u16 pixel_size) {
    if (pixel_size == 0) {
      return false;
    }
    if (active_pixel_size == pixel_size) {
      return true;
    }
    if (FT_Set_Pixel_Sizes(face, 0, pixel_size) != 0) {
      return false;
    }
    active_pixel_size = pixel_size;
    return true;
  }

  Optional<std::pair<u32, u32>> alloc_rect(u32 w, u32 h) {
    kawa_assert(atlas);
    if (atlas->cursor_x + w + GLYPH_PAD > atlas->width) {
      atlas->cursor_x = GLYPH_PAD;
      atlas->cursor_y += atlas->shelf_h + GLYPH_PAD;
      atlas->shelf_h = 0;
    }
    if (atlas->cursor_y + h + GLYPH_PAD > atlas->height) {
      const u32 next_w = std::min(atlas->width * 2, MAX_ATLAS_DIM);
      const u32 next_h = std::min(atlas->height * 2, MAX_ATLAS_DIM);
      if (!recreate_atlas(next_w, next_h)) {
        return nullopt;
      }
      if (atlas->cursor_x + w + GLYPH_PAD > atlas->width ||
          atlas->cursor_y + h + GLYPH_PAD > atlas->height) {
        return nullopt;
      }
    }
    const u32 x = atlas->cursor_x;
    const u32 y = atlas->cursor_y;
    atlas->cursor_x += w + GLYPH_PAD;
    atlas->shelf_h = std::max(atlas->shelf_h, h);
    return std::pair{x, y};
  }

public:
  Ref<rhi::IRenderDevice> device;
  ZZipFile zip_file;
  Optional<FontAtlas> atlas;
  GlyphMap glyph_cache;
  Vec<u8> rg_buff;
  FT_Face face = nullptr;
  FT_Stroker stroker = nullptr;
  FT_StreamRec ft_stream{};
  u16 active_pixel_size = 0;
};

void FontData::ImplDeleter::operator()(Impl* ptr) const noexcept {
  delete ptr;
}

FontData::FontData(create_t, FontId id, const NamespacedKey& key, u32 pixel_size, DataPtr&& impl) :
    _id(id), _key(key), _pixel_size(pixel_size), _impl(std::move(impl)) {}

Optional<FontId> FontData::load_from_zip(Vec<FontData>& fonts, rhi::IRenderDevice& device,
                                         FT_Library ft_lib, const NamespacedKey& key,
                                         ZZipFile&& file, u32 pixel_size) {
  kawa_assert(ft_lib != nullptr);
  kawa_assert(file);

  ZZIP_STAT stat;
  if (zzip_fstat(file.get(), &stat) != 0 || stat.st_size <= 0) {
    kawa_error("Failed to stat file for font '{}'", key.as_view());
    return nullopt;
  }

  DataPtr impl(new Impl(device, std::move(file), stat.st_size));
  FT_Open_Args open_args{};
  open_args.flags = FT_OPEN_STREAM;
  open_args.stream = &impl->ft_stream;

  if (FT_Open_Face(ft_lib, &open_args, 0, &impl->face) != 0) {
    kawa_error("FreeType failed to open font '{}'", key.as_view());
    file = std::move(impl->zip_file);
    return nullopt;
  }
  if (FT_Stroker_New(ft_lib, &impl->stroker) != 0) {
    kawa_error("FreeType failed to create stroker for font '{}'", key.as_view());
    file = std::move(impl->zip_file);
    return nullopt;
  }
  if (!impl->recreate_atlas(INITIAL_ATLAS_DIM, INITIAL_ATLAS_DIM)) {
    kawa_error("Failed to create glyph atlas texture for font '{}'", key.as_view());
    file = std::move(impl->zip_file);
    return nullopt;
  }

  const auto id = static_cast<FontId>(fonts.size());
  fonts.emplace_back(create_t(), id, key, pixel_size, std::move(impl));
  return id;
}

rhi::Texture FontData::texture() const noexcept {
  kawa_assert(_impl);
  kawa_assert(_impl->atlas);
  kawa_assert(_impl->atlas->tex != rhi::TEXTURE_NONE);
  return _impl->atlas->tex;
}

auto FontData::glyph_at(u32 codepoint, u16 pixel_size, u8 outline_px) const
  -> Optional<GlyphMetrics> {
  kawa_assert(_impl);
  if (pixel_size == 0) {
    return nullopt;
  }

  const GlyphKey key{codepoint, pixel_size, outline_px};
  if (auto it = _impl->glyph_cache.find(key); it != _impl->glyph_cache.end()) {
    return it->second;
  }

  if (!_impl->set_pixel_size(pixel_size)) {
    return nullopt;
  }
  if (FT_Load_Char(_impl->face, codepoint, FT_LOAD_DEFAULT) != 0) {
    return nullopt;
  }

  const f32 advance = static_cast<f32>(_impl->face->glyph->advance.x) / 64.f;
  FT_Glyph fill_glyph;
  if (FT_Get_Glyph(_impl->face->glyph, &fill_glyph) != 0) {
    return nullopt;
  }
  const DeferFn free_fill([&]() { FT_Done_Glyph(fill_glyph); });

  FT_Glyph outline_glyph = nullptr;
  const DeferFn free_outline([&]() {
    if (outline_glyph) {
      FT_Done_Glyph(outline_glyph);
    }
  });

  if (outline_px > 0) {
    if (FT_Glyph_Copy(fill_glyph, &outline_glyph) == 0) {
      FT_Stroker_Set(_impl->stroker, static_cast<FT_Fixed>(outline_px) * 64,
                     FT_STROKER_LINECAP_ROUND, FT_STROKER_LINEJOIN_ROUND, 0);
      if (FT_Glyph_StrokeBorder(&outline_glyph, _impl->stroker, 0, 1) != 0 ||
          FT_Glyph_To_Bitmap(&outline_glyph, FT_RENDER_MODE_NORMAL, nullptr, 1) != 0) {
        FT_Done_Glyph(outline_glyph);
        outline_glyph = nullptr;
      }
    }
  }

  if (FT_Glyph_To_Bitmap(&fill_glyph, FT_RENDER_MODE_NORMAL, nullptr, 1) != 0) {
    return nullopt;
  }

  const auto* fill_bmp = reinterpret_cast<FT_BitmapGlyph>(fill_glyph);
  i32 min_x = fill_bmp->left;
  i32 max_x = fill_bmp->left + static_cast<i32>(fill_bmp->bitmap.width);
  i32 max_top = fill_bmp->top;
  i32 min_bot = fill_bmp->top - static_cast<i32>(fill_bmp->bitmap.rows);

  const auto* out_bmp = reinterpret_cast<FT_BitmapGlyph>(outline_glyph);
  if (out_bmp && out_bmp->bitmap.width > 0 && out_bmp->bitmap.rows > 0) {
    if (fill_bmp->bitmap.width == 0 || fill_bmp->bitmap.rows == 0) {
      min_x = out_bmp->left;
      max_x = out_bmp->left + static_cast<i32>(out_bmp->bitmap.width);
      max_top = out_bmp->top;
      min_bot = out_bmp->top - static_cast<i32>(out_bmp->bitmap.rows);
    } else {
      min_x = std::min(min_x, static_cast<i32>(out_bmp->left));
      max_x = std::max(max_x, out_bmp->left + static_cast<i32>(out_bmp->bitmap.width));
      max_top = std::max(max_top, static_cast<i32>(out_bmp->top));
      min_bot = std::min(min_bot, out_bmp->top - static_cast<i32>(out_bmp->bitmap.rows));
    }
  }

  const u32 w = max_x > min_x ? static_cast<u32>(max_x - min_x) : 0;
  const u32 h = max_top > min_bot ? static_cast<u32>(max_top - min_bot) : 0;
  if (w == 0 || h == 0) {
    GlyphMetrics empty_metrics{};
    empty_metrics.advance = advance;
    _impl->glyph_cache.emplace(key, empty_metrics);
    return empty_metrics;
  }

  auto pos = _impl->alloc_rect(w, h);
  if (!pos) {
    return nullopt;
  }

  const auto [dst_x, dst_y] = *pos;
  _impl->rg_buff.clear();
  _impl->rg_buff.resize(static_cast<size_t>(w) * h * 2, 0);

  const auto blit_channel = [&](i32 off_x, i32 off_y, u32 channel) {
    const auto& src = fill_bmp->bitmap;
    for (u32 row = 0; row < src.rows; ++row) {
      const i32 dy = off_y + static_cast<i32>(row);
      if (dy < 0 || dy >= static_cast<i32>(h)) {
        continue;
      }
      const u8* src_row =
        src.buffer + static_cast<size_t>(row) * static_cast<size_t>(std::abs(src.pitch));
      for (u32 col = 0; col < src.width; ++col) {
        const i32 dx = off_x + static_cast<i32>(col);
        if (dx < 0 || dx >= static_cast<i32>(w)) {
          continue;
        }
        const size_t dst_idx = (static_cast<size_t>(dy) * w + static_cast<size_t>(dx)) * 2;
        _impl->rg_buff[dst_idx + channel] = src_row[col];
      }
    }
  };

  if (fill_bmp->bitmap.width > 0 && fill_bmp->bitmap.rows > 0) {
    blit_channel(fill_bmp->left - min_x, max_top - fill_bmp->top, 0);
  }
  if (out_bmp && out_bmp->bitmap.width > 0 && out_bmp->bitmap.rows > 0) {
    blit_channel(out_bmp->left - min_x, max_top - out_bmp->top, 1);
  }

  kawa_assert(_impl->atlas);
  _impl->device->update_texture(_impl->atlas->tex, dst_x, dst_y, w, h, _impl->rg_buff.data());

  const f32 inv_w = 1.f / static_cast<f32>(_impl->atlas->width);
  const f32 inv_h = 1.f / static_cast<f32>(_impl->atlas->height);
  const GlyphMetrics metrics{
    .uv_rect =
      {
        static_cast<f32>(dst_x) * inv_w,
        static_cast<f32>(dst_y) * inv_h,
        static_cast<f32>(dst_x + w) * inv_w,
        static_cast<f32>(dst_y + h) * inv_h,
      },
    .size = {static_cast<f32>(w), static_cast<f32>(h)},
    .bearing = {static_cast<f32>(min_x), static_cast<f32>(max_top)},
    .advance = advance,
  };
  _impl->glyph_cache.emplace(key, metrics);
  return metrics;
}

f32 FontData::line_height(u16 pixel_size) const {
  kawa_assert(_impl);
  if (!_impl->set_pixel_size(pixel_size)) {
    return static_cast<f32>(pixel_size);
  }
  return static_cast<f32>(_impl->face->size->metrics.height) / 64.f;
}

f32 FontData::ascender(u16 pixel_size) const {
  kawa_assert(_impl);
  if (!_impl->set_pixel_size(pixel_size)) {
    return static_cast<f32>(pixel_size);
  }
  return static_cast<f32>(_impl->face->size->metrics.ascender) / 64.f;
}

Vec2f32 FontData::measure_text(std::string_view utf8, u16 pixel_size, u8 outline_px) const {
  kawa_assert(_impl);
  if (utf8.empty() || pixel_size == 0) {
    return {0.f, 0.f};
  }
  const f32 lh = line_height(pixel_size);
  f32 cur_w = 0.f;
  f32 max_w = 0.f;
  u32 lines = 1;
  std::string_view cursor = utf8;
  while (!cursor.empty()) {
    const u32 cp = decode_utf8_next(cursor);
    if (cp == '\n') {
      max_w = std::max(max_w, cur_w);
      cur_w = 0.f;
      ++lines;
      continue;
    }
    if (auto g = glyph_at(cp, pixel_size, outline_px)) {
      cur_w += g->advance;
    }
  }
  max_w = std::max(max_w, cur_w);
  return {max_w, lh * static_cast<f32>(lines)};
}

} // namespace kawa
