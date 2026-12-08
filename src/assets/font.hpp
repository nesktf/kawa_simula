#pragma once

#include "render/device.hpp"
#include "util/identifier.hpp"
#include "util/io.hpp"

#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_GLYPH_H
#include FT_STROKER_H

#include <zzip/zzip.h>

#include <string_view>

namespace kawa {

class FontData;

class FontData {
private:
  struct create_t {};

  struct Impl;

  struct ImplDeleter {
    void operator()(Impl* ptr) const noexcept;
  };

  using DataPtr = Unq<Impl, ImplDeleter>;

public:
  struct GlyphMetrics {
    ran::Vec4f32 uv_rect;
    Vec2f32 size;
    Vec2f32 bearing;
    f32 advance;
  };

public:
  static Optional<FontId> load_from_zip(Vec<FontData>& fonts, rhi::IRenderDevice& device,
                                        FT_Library ft_lib, const NamespacedKey& key,
                                        ZZipFile&& file, u32 pixel_size = 16);

public:
  FontData(create_t, FontId id, const NamespacedKey& key, u32 pixel_size, DataPtr&& impl);

public:
  Optional<GlyphMetrics> glyph_at(u32 codepoint, u16 pixel_size, u8 outline_px = 0) const;
  f32 line_height(u16 pixel_size) const;
  f32 ascender(u16 pixel_size) const;
  Vec2f32 measure_text(std::string_view utf8, u16 pixel_size, u8 outline_px = 0) const;
  rhi::Texture texture() const noexcept;

public:
  FontId id() const noexcept { return _id; }

  const NamespacedKey& key() const noexcept { return _key; }

  u32 pixel_size() const noexcept { return _pixel_size; }

private:
  FontId _id;
  NamespacedKey _key;
  u32 _pixel_size;
  DataPtr _impl;
};

} // namespace kawa
