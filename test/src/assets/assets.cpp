#include <catch2/catch_test_macros.hpp>

#include "assets/asset_manager.hpp"
#include "assets/font.hpp"
#include "package/mod_loader.hpp"

#include <atomic>
#include <unordered_set>

using namespace kawa;

namespace {

class NullRenderDevice final : public rhi::IRenderDevice {
public:
  bool init(void*) override { return true; }

  void shutdown() override {}

  void begin_frame() override {}

  void end_frame() override {}

  void set_viewport(u32, u32, u32, u32) override {}

  void clear(u32, const rhi::Vec4f32&, f32) override {}

  rhi::NullBuffer create_buffer(rhi::BufferUsage, size_t) override {
    return static_cast<rhi::Buffer>(++_next_id);
  }

  rhi::NullBuffer create_buffer(rhi::BufferUsage, Span<const u8>) override {
    return static_cast<rhi::Buffer>(++_next_id);
  }

  void update_buffer(rhi::Buffer, size_t, const void*, size_t) override {}

  void destroy_buffer(rhi::Buffer) override {}

  rhi::NullTexture create_texture(const rhi::TextureDesc& desc, const void*) override {
    if (desc.width <= 0 || desc.height <= 0) {
      return nullopt;
    }
    const auto id = static_cast<rhi::Texture>(++_next_id);
    live_textures.insert(static_cast<u32>(id));
    return id;
  }

  void update_texture(rhi::Texture, u32, u32, u32, u32, const void*) override {
    ++texture_updates;
  }

  void destroy_texture(rhi::Texture tex) override { live_textures.erase(static_cast<u32>(tex)); }

  rhi::NullRenderTarget create_render_target(const rhi::RenderTargetDesc&) override {
    return static_cast<rhi::RenderTarget>(++_next_id);
  }

  void destroy_render_target(rhi::RenderTarget) override {}

  void bind_render_target(rhi::NullRenderTarget) override {}

  rhi::NullTexture render_target_color_texture(rhi::RenderTarget) override { return nullopt; }

  rhi::NullShader create_shader(std::string_view, std::string_view) override {
    return static_cast<rhi::Shader>(++_next_id);
  }

  void destroy_shader(rhi::Shader) override {}

  rhi::NullPipeline create_pipeline(const rhi::PipelineDesc&) override {
    return static_cast<rhi::Pipeline>(++_next_id);
  }

  void destroy_pipeline(rhi::Pipeline) override {}

  void bind_pipeline(rhi::Pipeline) override {}

  void bind_vertex(rhi::Buffer, size_t) override {}

  void bind_index(rhi::Buffer, size_t) override {}

  void bind_uniform_buffer(u32, rhi::Buffer, size_t, size_t) override {}

  void bind_texture(u32, rhi::Texture) override {}

  void draw(u32, u32) override {}

  void draw_indexed(u32, u32) override {}

  rhi::RenderBackend type() override { return rhi::RenderBackend::CoreOpenGL; }

  std::string_view name() override { return "NullRenderDevice"; }

public:
  std::unordered_set<u32> live_textures;
  u32 texture_updates = 0;

private:
  u32 _next_id = 0;
};

} // namespace

TEST_CASE("AssetManager loads sprites, atlases, and anims from testmod.kawa", "[assets/sprite]") {
  NullRenderDevice device;
  AssetManager::initialize(KAWA_ASSET_DIR, device);
  DeferFn cleanup = AssetManager::destroy;

  REQUIRE(AssetManager::sprite_count() == 1);
  REQUIRE(AssetManager::anim_count() == 1);

  ModPackageList packages;
  std::atomic<bool> ready{false};
  ModPackageList::scan_and_load(KAWA_TEST_MODS_DIR, packages, ready);
  ModPackageList::finalize_thread();
  REQUIRE(ready.load());

  const size_t loaded = AssetManager::load_from_packages(packages);
  CHECK(loaded == 18); // 3 standalone sprites, 11 atlas sprites, 3 anims, 1 font
  CHECK(AssetManager::sprite_count() == 15);
  CHECK(AssetManager::anim_count() == 4);
  CHECK(AssetManager::font_count() == 2);

  const SpriteId marisa_id =
    AssetManager::find_sprite(NamespacedKey::of("kawa_testmod", "marisa_p"));
  REQUIRE(marisa_id != AssetManager::DEFAULT_SPRITE);
  const auto& marisa = AssetManager::get_sprite(marisa_id);
  CHECK(marisa.texture() != rhi::TEXTURE_NONE);
  CHECK(marisa.size().x > 0.f);
  CHECK(marisa.size().y > 0.f);
  const auto uv = marisa.uv_rect();
  CHECK(uv.x >= 0.f);
  CHECK(uv.y >= 0.f);
  CHECK(uv.z > uv.x);
  CHECK(uv.w > uv.y);
  CHECK(uv.z <= 1.f);
  CHECK(uv.w <= 1.f);

  const SpriteId fairy0_id =
    AssetManager::find_sprite(NamespacedKey::of("kawa_testmod", "fairy_idle.0"));
  REQUIRE(fairy0_id != AssetManager::DEFAULT_SPRITE);
  const auto& fairy0 = AssetManager::get_sprite(fairy0_id);
  CHECK(fairy0.area().width == 32);
  CHECK(fairy0.area().height == 32);

  const AnimId fairy_idle_id =
    AssetManager::find_anim(NamespacedKey::of("kawa_testmod", "fairy_idle"));
  REQUIRE(fairy_idle_id != AssetManager::DEFAULT_ANIM);
  const auto& fairy_idle = AssetManager::get_anim(fairy_idle_id);
  REQUIRE(fairy_idle.frames().size() == 3);
  REQUIRE(fairy_idle.delays().size() == 3);
  CHECK(fairy_idle.frames()[0] == fairy0_id);
  CHECK(fairy_idle.frames()[1] != AssetManager::DEFAULT_SPRITE);
  CHECK(fairy_idle.frames()[2] != AssetManager::DEFAULT_SPRITE);
  CHECK(fairy_idle.delays()[0] == 5);

  const FontId font_id =
    AssetManager::find_font(NamespacedKey::of("kawa_testmod", "IzayoiMonospaced"));
  REQUIRE(font_id != AssetManager::DEFAULT_FONT);
  const auto& font = AssetManager::get_font(font_id);
  CHECK(font.texture() != rhi::TEXTURE_NONE);

  auto glyph_a = font.glyph_at('A', 24, 0);
  REQUIRE(glyph_a.has_value());
  CHECK(glyph_a->size.x > 0.f);
  CHECK(glyph_a->size.y > 0.f);
  CHECK(glyph_a->advance > 0.f);

  std::string_view baka = "バカ";
  const u32 cp_ba = decode_utf8_next(baka);
  const u32 cp_ka = decode_utf8_next(baka);
  CHECK(cp_ba == 0x30D0);
  CHECK(cp_ka == 0x30AB);
  CHECK(baka.empty());

  auto glyph_ba = font.glyph_at(cp_ba, 24, 2);
  REQUIRE(glyph_ba.has_value());
  CHECK(glyph_ba->size.x > 0.f);
  CHECK(glyph_ba->size.y > 0.f);
  CHECK(glyph_ba->uv_rect.z > glyph_ba->uv_rect.x);
  CHECK(glyph_ba->uv_rect.w > glyph_ba->uv_rect.y);

  const Vec2f32 dims = font.measure_text("バカ", 24, 2);
  CHECK(dims.x > 0.f);
  CHECK(dims.y > 0.f);
  CHECK(device.texture_updates >= 3);

  cleanup.invoke();
  CHECK(device.live_textures.empty());
}
