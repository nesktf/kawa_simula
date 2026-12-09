#include <catch2/catch_test_macros.hpp>

#include "assets/asset_manager.hpp"
#include "package/mod_loader.hpp"
#include "render/renderer2d.hpp"
#include "script/context_impl.hpp"

#include <atomic>
#include <unordered_map>
#include <unordered_set>

using namespace kawa;

namespace {

class RecordingRenderDevice final : public rhi::IRenderDevice {
public:
  bool init(void*) override { return true; }

  void shutdown() override {}

  void begin_frame() override {}

  void end_frame() override {}

  void set_viewport(u32, u32, u32, u32) override {}

  void clear(u32, const rhi::Vec4f32&, f32) override {}

  rhi::NullBuffer create_buffer(rhi::BufferUsage, size_t) override {
    const auto id = static_cast<rhi::Buffer>(++_next_id);
    live_buffers.insert(static_cast<u32>(id));
    return id;
  }

  rhi::NullBuffer create_buffer(rhi::BufferUsage, Span<const u8>) override {
    const auto id = static_cast<rhi::Buffer>(++_next_id);
    live_buffers.insert(static_cast<u32>(id));
    return id;
  }

  void update_buffer(rhi::Buffer, size_t, const void*, size_t) override {}

  void destroy_buffer(rhi::Buffer b) override { live_buffers.erase(static_cast<u32>(b)); }

  rhi::NullTexture create_texture(const rhi::TextureDesc& desc, const void*) override {
    if (desc.width == 0 || desc.height == 0) {
      return nullopt;
    }
    const auto id = static_cast<rhi::Texture>(++_next_id);
    live_textures.insert(static_cast<u32>(id));
    return id;
  }

  void update_texture(rhi::Texture, u32, u32, u32, u32, const void*) override {}

  void destroy_texture(rhi::Texture tex) override { live_textures.erase(static_cast<u32>(tex)); }

  rhi::NullRenderTarget create_render_target(const rhi::RenderTargetDesc& desc) override {
    if (desc.width == 0 || desc.height == 0) {
      return nullopt;
    }
    const auto tex = static_cast<rhi::Texture>(++_next_id);
    const auto rt = static_cast<rhi::RenderTarget>(++_next_id);
    live_textures.insert(static_cast<u32>(tex));
    live_rts.emplace(static_cast<u32>(rt), tex);
    return rt;
  }

  void destroy_render_target(rhi::RenderTarget rt) override {
    auto it = live_rts.find(static_cast<u32>(rt));
    if (it != live_rts.end()) {
      live_textures.erase(static_cast<u32>(it->second));
      live_rts.erase(it);
    }
  }

  void bind_render_target(rhi::NullRenderTarget rt) override {
    rt_binds.push_back(rt ? static_cast<u32>(*rt) : 0);
  }

  rhi::NullTexture render_target_color_texture(rhi::RenderTarget rt) override {
    auto it = live_rts.find(static_cast<u32>(rt));
    return it == live_rts.end() ? rhi::NullTexture{nullopt} : rhi::NullTexture{it->second};
  }

  rhi::NullShader create_shader(std::string_view, std::string_view) override {
    const auto id = static_cast<rhi::Shader>(++_next_id);
    live_shaders.insert(static_cast<u32>(id));
    return id;
  }

  void destroy_shader(rhi::Shader s) override { live_shaders.erase(static_cast<u32>(s)); }

  rhi::NullPipeline create_pipeline(const rhi::PipelineDesc&) override {
    const auto id = static_cast<rhi::Pipeline>(++_next_id);
    live_pipelines.insert(static_cast<u32>(id));
    return id;
  }

  void destroy_pipeline(rhi::Pipeline p) override { live_pipelines.erase(static_cast<u32>(p)); }

  void bind_pipeline(rhi::Pipeline) override {}

  void bind_vertex(rhi::Buffer, size_t) override {}

  void bind_index(rhi::Buffer, size_t) override {}

  void bind_uniform_buffer(u32, rhi::Buffer, size_t, size_t) override {}

  void bind_texture(u32, rhi::Texture) override {}

  void draw(u32, u32) override {}

  void draw_indexed(u32, u32 idx_count) override { draw_index_counts.push_back(idx_count); }

  rhi::RenderBackend type() override { return rhi::RenderBackend::CoreOpenGL; }

  std::string_view name() override { return "RecordingRenderDevice"; }

public:
  std::unordered_set<u32> live_buffers;
  std::unordered_set<u32> live_textures;
  std::unordered_set<u32> live_shaders;
  std::unordered_set<u32> live_pipelines;
  std::unordered_map<u32, rhi::Texture> live_rts;
  Vec<u32> rt_binds;
  Vec<u32> draw_index_counts;

private:
  u32 _next_id = 0;
};

} // namespace

TEST_CASE("Renderer2D batching", "[render/renderer2d]") {
  RecordingRenderDevice device;
  AssetManager::initialize(KAWA_ASSET_DIR, device);
  DeferFn cleanup_assets = AssetManager::destroy;

  ModPackageList packages;
  std::atomic<bool> ready{false};
  ModPackageList::scan_and_load(KAWA_TEST_MODS_DIR, packages, ready);
  ModPackageList::finalize_thread();
  REQUIRE(ready.load());
  REQUIRE(AssetManager::load_from_packages(packages) > 0);

  Renderer2D::initialize(device, 384, 448);
  DeferFn cleanup_renderer = Renderer2D::destroy;

  const auto marisa = AssetManager::find_sprite(NamespacedKey::of("kawa_testmod", "marisa_p"));
  const auto reimu = AssetManager::find_sprite(NamespacedKey::of("kawa_testmod", "reimu_p"));
  const auto font = AssetManager::find_font(NamespacedKey::of("kawa_testmod", "IzayoiMonospaced"));

  StageViewport vp{};
  Renderer2D::begin_frame(1280, 720, vp);

  Renderer2D::draw_sprite(DrawLayer::Player, marisa, {.pos = {-40.f, 0.f}});
  Renderer2D::draw_sprite(DrawLayer::Player, reimu, {.pos = {40.f, 0.f}});
  Renderer2D::draw_rect(DrawLayer::Overlay,
                        {.pos = {0.f, 0.f}, .size = {32.f, 32.f}, .blend = BlendMode::Add});
  Renderer2D::draw_text(DrawLayer::Ui, font, "バカ",
                        {.pos = {16.f, 16.f}, .size = 24, .outline_size = 2});
  Renderer2D::end_frame();

  REQUIRE(device.rt_binds.size() == 2);
  CHECK(device.rt_binds[0] != 0);
  CHECK(device.rt_binds[1] == 0);

  REQUIRE(device.draw_index_counts.size() == 4);
  CHECK(device.draw_index_counts[0] == 12);
  CHECK(device.draw_index_counts[1] == 6);
  CHECK(device.draw_index_counts[2] == 6);
  CHECK(device.draw_index_counts[3] == 12);

  cleanup_renderer.invoke();
  cleanup_assets.invoke();

  CHECK(device.live_buffers.empty());
  CHECK(device.live_textures.empty());
  CHECK(device.live_shaders.empty());
  CHECK(device.live_pipelines.empty());
  CHECK(device.live_rts.empty());
}

TEST_CASE("Lua draw_* api", "[render/renderer2d][script/draw_api]") {
  RecordingRenderDevice device;
  AssetManager::initialize(KAWA_ASSET_DIR, device);
  const DeferFn cleanup_assets = AssetManager::destroy;

  ModPackageList packages;
  std::atomic<bool> ready{false};
  ModPackageList::scan_and_load(KAWA_TEST_MODS_DIR, packages, ready);
  ModPackageList::finalize_thread();
  REQUIRE(ready.load());
  REQUIRE(AssetManager::load_from_packages(packages) > 0);

  Renderer2D::initialize(device, 384, 448);
  const DeferFn cleanup_renderer = Renderer2D::destroy;
  Renderer2D::toggle_playfield(false);

  LangStore lang;
  SaveStore save;
  LuaContext ctx(lang, save);
  ctx.lua().create_named_table("kawa");
  LuaContext::register_draw_api(ctx);

  static constexpr char draw_script[] = R"lua(
    kawa.draw_rect({
      pos = { x = 100, y = 100 },
      size = { x = 40, y = 20 },
      color = 0xFF0000FF,
    })
    kawa.draw_sprite("kawa_testmod:marisa_p", {
      pos = { x = 200, y = 200 },
      scale = 2.0,
    })
    kawa.draw_text({
      text = "バカ",
      font = "kawa_testmod:IzayoiMonospaced",
      pos = { x = 10, y = 10 },
      size = 24,
      outline_size = 1,
    })
  )lua";

  StageViewport vp{};

  Renderer2D::begin_frame(1280, 720, vp);
  REQUIRE_FALSE(Renderer2D::active_hook_layer().has_value());
  REQUIRE(ctx.lua().safe_script(draw_script).valid());
  Renderer2D::end_frame();
  CHECK(device.draw_index_counts.empty());

  Renderer2D::begin_frame(1280, 720, vp);
  {
    RenderHookScope scope(DrawLayer::Ui);
    REQUIRE(Renderer2D::active_hook_layer() == DrawLayer::Ui);
    REQUIRE(ctx.lua().safe_script(draw_script).valid());
  }
  REQUIRE_FALSE(Renderer2D::active_hook_layer().has_value());
  Renderer2D::end_frame();

  REQUIRE(device.draw_index_counts.size() == 3);
  CHECK(device.draw_index_counts[0] == 6);
  CHECK(device.draw_index_counts[1] == 6);
  CHECK(device.draw_index_counts[2] == 12);
}
