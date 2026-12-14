#include "render/renderer2d.hpp"

#include "assets/asset_manager.hpp"
#include "assets/font.hpp"
#include "render/backend/opengl/shader.hpp"
#include "util/logger.hpp"
#include "util/string.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace kawa {

namespace {

constexpr size_t MAX_QUADS_PER_FLUSH = 16384;
constexpr size_t MAX_VERTS_PER_FLUSH = MAX_QUADS_PER_FLUSH * 4;
constexpr size_t MAX_INDICES_PER_FLUSH = MAX_QUADS_PER_FLUSH * 6;
constexpr size_t DRAW_LAYER_COUNT = 9;
constexpr size_t BLEND_MODE_COUNT = 3;

struct DeviceRes {
  Array<rhi::Pipeline, BLEND_MODE_COUNT> quad_pipelines;
  Array<rhi::Pipeline, BLEND_MODE_COUNT> text_pipelines;
  rhi::Texture white_tex;
  rhi::Shader quad_shader;
  rhi::Shader text_shader;
  rhi::Buffer vbo;
  rhi::Buffer ibo;
  rhi::Buffer frame_ubo;
  rhi::Buffer text_ubo;
  rhi::RenderTarget playfield_rt;
};

rhi::NullRenderTarget make_playfield_rt(rhi::IRenderDevice& device, u32 w, u32 h) {
  const rhi::RenderTargetDesc rt_desc{
    .width = w,
    .height = h,
    .color_format = rhi::TextureFormat::RGBA8,
    .has_depth = false,
  };
  return device.create_render_target(rt_desc);
}

rhi::BlendDesc make_blend_desc(BlendMode mode) {
  rhi::BlendDesc desc{};
  desc.enabled = true;
  desc.color_op = rhi::BlendOp::Add;
  desc.alpha_op = rhi::BlendOp::Add;
  switch (mode) {
    case BlendMode::Alpha: {
      desc.src_color = rhi::BlendFactor::SrcAlpha;
      desc.dst_color = rhi::BlendFactor::OneMinusSrcAlpha;
      desc.src_alpha = rhi::BlendFactor::One;
      desc.dst_alpha = rhi::BlendFactor::OneMinusSrcAlpha;
    } break;
    case BlendMode::Add: {
      desc.src_color = rhi::BlendFactor::SrcAlpha;
      desc.dst_color = rhi::BlendFactor::One;
      desc.src_alpha = rhi::BlendFactor::Zero;
      desc.dst_alpha = rhi::BlendFactor::One;
    } break;
    case BlendMode::Multiply: {
      desc.src_color = rhi::BlendFactor::DstColor;
      desc.dst_color = rhi::BlendFactor::OneMinusSrcAlpha;
      desc.src_alpha = rhi::BlendFactor::Zero;
      desc.dst_alpha = rhi::BlendFactor::One;
    } break;
  }
  return desc;
}

DeviceRes init_render_res(rhi::IRenderDevice& device, u32 playfield_w, u32 playfield_h) {
  // TODO: exit cleanly on panic
  kawa_assert(playfield_w > 0);
  kawa_assert(playfield_h > 0);

  const rhi::TextureDesc white_desc{
    .width = 1,
    .height = 1,
    .format = rhi::TextureFormat::RGBA8,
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

  static constexpr Array<u8, 4> WHITE_PIXEL = {0xFF, 0xFF, 0xFF, 0xFF};
  auto white = device.create_texture(white_desc, WHITE_PIXEL.data());
  if (!white) {
    kawa_panic("Failed to initialize 2D renderer textures");
  }

  // TODO: replace glsl shaders with cross platform shaders
  auto quad_sh = device.create_shader(gl_shader::QUAD_2D_VERTEX, gl_shader::QUAD_2D_FRAGMENT);
  auto text_sh = device.create_shader(gl_shader::QUAD_2D_VERTEX, gl_shader::TEXT_2D_FRAGMENT);
  if (!quad_sh || !text_sh) {
    kawa_panic("Failed to initialize 2D renderer shaders");
  }

  rhi::VertexLayout layout{};
  layout.stride = static_cast<u32>(sizeof(Vertex2D));
  layout.attributes.push_back({0, rhi::VertexFormat::Float2, offsetof(Vertex2D, pos)});
  layout.attributes.push_back({1, rhi::VertexFormat::Float2, offsetof(Vertex2D, uv)});
  layout.attributes.push_back({2, rhi::VertexFormat::Float4, offsetof(Vertex2D, color)});

  auto vbo =
    device.create_buffer(rhi::BufferUsage::DynamicStream, MAX_VERTS_PER_FLUSH * sizeof(Vertex2D));
  Vec<u32> indices(MAX_INDICES_PER_FLUSH);
  for (u32 q = 0; q < MAX_QUADS_PER_FLUSH; ++q) {
    const u32 v = q * 4;
    const auto idx = static_cast<size_t>(q) * 6;
    indices[idx + 0] = v + 0;
    indices[idx + 1] = v + 1;
    indices[idx + 2] = v + 2;
    indices[idx + 3] = v + 2;
    indices[idx + 4] = v + 3;
    indices[idx + 5] = v + 0;
  }
  auto ibo =
    device.create_buffer(rhi::BufferUsage::Index, {reinterpret_cast<const u8*>(indices.data()),
                                                   indices.size() * sizeof(u32)});
  auto frame_ubo = device.create_buffer(rhi::BufferUsage::Uniform, sizeof(ran::Mat4f32));
  auto text_ubo = device.create_buffer(rhi::BufferUsage::Uniform, sizeof(ran::Vec4f32));
  if (!vbo || !ibo || !frame_ubo || !text_ubo) {
    kawa_panic("Failed to initialize 2D renderer buffers");
  }

  auto rt = make_playfield_rt(device, playfield_w, playfield_h);
  if (!rt) {
    kawa_panic("Failed to initialize 2D renderer render targets");
  }

  DeviceRes res{};
  res.white_tex = *white;
  res.quad_shader = *quad_sh;
  res.text_shader = *text_sh;
  res.vbo = *vbo;
  res.ibo = *ibo;
  res.frame_ubo = *frame_ubo;
  res.text_ubo = *text_ubo;
  res.playfield_rt = *rt;

  for (size_t i = 0; i < BLEND_MODE_COUNT; ++i) {
    const auto mode = static_cast<BlendMode>(i);
    rhi::PipelineDesc desc{
      .shader = res.quad_shader,
      .topology = rhi::PrimitiveTopology::Triangles,
      .vertex_layout = layout,
      .rasterizer = {.cull_mode = rhi::CullMode::None},
      .blend = make_blend_desc(mode),
      .depth_stencil = {.depth_test = false, .depth_write = false},
    };
    auto qp = device.create_pipeline(desc);
    desc.shader = res.text_shader;
    auto tp = device.create_pipeline(desc);
    if (!qp || !tp) {
      kawa_panic("Failed to initialize 2D renderer pipelines");
    }
    res.quad_pipelines[i] = *qp;
    res.text_pipelines[i] = *tp;
  }

  return res;
}

struct QuadCmd {
  Array<Vertex2D, 4> verts;
  rhi::Texture texture;
  ran::Vec4f32 outline_color;
  BlendMode blend;
  bool is_text;
};

class Self {
public:
  Self(rhi::IRenderDevice& device_, DeviceRes&& res_, u32 playfield_w_, u32 playfield_h_) :
      device(device_), res(std::move(res_)), playfield_w(playfield_w_), playfield_h(playfield_h_) {
    kawa_assert(res.white_tex != rhi::TEXTURE_NONE);
    kawa_assert(res.quad_shader != rhi::SHADER_NONE);
    kawa_assert(res.text_shader != rhi::SHADER_NONE);
    kawa_assert(res.vbo != rhi::BUFFER_NONE);
    kawa_assert(res.ibo != rhi::BUFFER_NONE);
    kawa_assert(res.frame_ubo != rhi::BUFFER_NONE);
    kawa_assert(res.text_ubo != rhi::BUFFER_NONE);
    kawa_assert(res.playfield_rt != rhi::RENDER_TARGET_NONE);
    kawa_assert([&] {
      for (size_t i = 0; i < BLEND_MODE_COUNT; ++i) {
        if (res.quad_pipelines[i] == rhi::PIPELINE_NONE) {
          return false;
        }
        if (res.text_pipelines[i] == rhi::PIPELINE_NONE) {
          return false;
        }
      }
      return true;
    }());
    draw_layers.fill(true);
  }

public:
  Ref<rhi::IRenderDevice> device;
  DeviceRes res;
  u32 playfield_w;
  u32 playfield_h;
  Array<bool, DRAW_LAYER_COUNT> draw_layers;
  Array<Vec<QuadCmd>, DRAW_LAYER_COUNT> layers{};
  Vec<Vertex2D> staging_verts{};
  u32 win_w = 1;
  u32 win_h = 1;
  StageViewport viewport{};
  ran::Vec4f32 playfield_clear{0.f, 0.f, 0.f, 1.f};
  ran::Vec4f32 backbuffer_clear{0.08f, 0.08f, 0.1f, 1.f};
  Optional<DrawLayer> hook_layer{};
  bool render_playfield = true;
};

Optional<Self> self;

void flush_batch(Span<const QuadCmd> cmds) {
  if (cmds.empty()) {
    return;
  }

  const auto& first = cmds.front();
  const auto blend_idx = static_cast<size_t>(first.blend);
  const auto pip =
    first.is_text ? self->res.text_pipelines[blend_idx] : self->res.quad_pipelines[blend_idx];

  self->device->bind_pipeline(pip);
  self->device->bind_vertex(self->res.vbo, 0);
  self->device->bind_index(self->res.ibo, 0);
  self->device->bind_texture(0, first.texture);

  if (first.is_text) {
    self->device->update_buffer(self->res.text_ubo, 0, &first.outline_color, sizeof(ran::Vec4f32));
    self->device->bind_uniform_buffer(1, self->res.text_ubo, 0, sizeof(ran::Vec4f32));
  }

  size_t offset = 0;
  while (offset < cmds.size()) {
    const auto chunk = ran::min(cmds.size() - offset, MAX_QUADS_PER_FLUSH);
    self->staging_verts.clear();
    self->staging_verts.reserve(chunk * 4);
    for (size_t i = 0; i < chunk; ++i) {
      const auto& v = cmds[offset + i].verts;
      self->staging_verts.insert(self->staging_verts.end(), v.begin(), v.end());
    }
    self->device->update_buffer(self->res.vbo, 0, self->staging_verts.data(),
                                self->staging_verts.size() * sizeof(Vertex2D));
    self->device->draw_indexed(0, static_cast<u32>(chunk * 6));
    offset += chunk;
  }
}

} // namespace

void Renderer2D::initialize(rhi::IRenderDevice& device, u32 playfield_w, u32 playfield_h) {
  kawa_assert(!self.has_value(), "Renderer2D already initialized");
  self.emplace(device, init_render_res(device, playfield_w, playfield_h), playfield_w,
               playfield_h);
  self->staging_verts.reserve(1024);
}

void Renderer2D::destroy() {
  if (!self.has_value()) {
    return;
  }
  self->device->destroy_render_target(self->res.playfield_rt);
  self->device->destroy_buffer(self->res.text_ubo);
  self->device->destroy_buffer(self->res.frame_ubo);
  self->device->destroy_buffer(self->res.ibo);
  self->device->destroy_buffer(self->res.vbo);
  for (size_t i = 0; i < BLEND_MODE_COUNT; ++i) {
    self->device->destroy_pipeline(self->res.quad_pipelines[i]);
    self->device->destroy_pipeline(self->res.text_pipelines[i]);
  }
  self->device->destroy_shader(self->res.text_shader);
  self->device->destroy_shader(self->res.quad_shader);
  self->device->destroy_texture(self->res.white_tex);
  self.reset();
}

void Renderer2D::toggle_layer(DrawLayer layer, bool flag) {
  kawa_assert(self.has_value(), "Renderer2D uninitialized");
  self->draw_layers[(size_t)layer] = flag;
}

void Renderer2D::toggle_playfield(bool flag) {
  kawa_assert(self.has_value(), "Renderer2D uninitialized");
  self->render_playfield = flag;
}

void Renderer2D::begin_frame(u32 win_w, u32 win_h, const StageViewport& viewport,
                             ran::Vec4f32 playfield_clear, ran::Vec4f32 backbuffer_clear) {
  kawa_assert(self.has_value(), "Renderer2D uninitialized");
  self->win_w = ran::max<u32>(win_w, 1);
  self->win_h = ran::max<u32>(win_h, 1);
  self->viewport = viewport;
  self->playfield_clear = playfield_clear;
  self->backbuffer_clear = backbuffer_clear;

  const u32 pf_w = ran::max<u32>(static_cast<u32>(viewport.playfield_size.x), 1);
  const u32 pf_h = ran::max<u32>(static_cast<u32>(viewport.playfield_size.y), 1);
  if (pf_w != self->playfield_w || pf_h != self->playfield_h) {
    if (auto rt = make_playfield_rt(self->device, pf_w, pf_h)) {
      self->device->destroy_render_target(self->res.playfield_rt);
      self->res.playfield_rt = *rt;
      self->playfield_w = pf_w;
      self->playfield_h = pf_h;
    } else {
      kawa_error("Failed to resize playfield render target ({}x{})", pf_w, pf_h);
    }
  }

  for (auto& layer : self->layers) {
    layer.clear();
  }
  self->hook_layer.reset();
}

void Renderer2D::draw_quad(DrawLayer layer, rhi::Texture tex, BlendMode blend,
                           const Array<Vertex2D, 4>& verts) {
  kawa_assert(self.has_value(), "Renderer2D uninitialized");
  kawa_assert(tex != rhi::TEXTURE_NONE);
  if (self->draw_layers[(size_t)layer]) {
    self->layers[(size_t)layer].emplace_back(verts, tex, ran::Vec4f32{0.f, 0.f, 0.f, 1.f}, blend,
                                             false);
  }
}

namespace {

void submit_quad_transform(DrawLayer layer, rhi::Texture tex, BlendMode blend, Vec2f32 center,
                           Vec2f32 size, Vec2f32 pivot, f32 rot, ran::Vec4f32 uv_rect,
                           ran::Vec4f32 color) {
  const f32 x0 = -pivot.x * size.x;
  const f32 y0 = -pivot.y * size.y;
  const f32 x1 = (1.f - pivot.x) * size.x;
  const f32 y1 = (1.f - pivot.y) * size.y;

  const f32 c = ran::cos(rot);
  const f32 s = ran::sin(rot);
  const auto xform = [&](f32 lx, f32 ly) -> Vec2f32 {
    return {center.x + lx * c - ly * s, center.y + lx * s + ly * c};
  };

  const auto verts = to_array<Vertex2D>({
    {xform(x0, y0), {uv_rect.x, uv_rect.y}, color},
    {xform(x1, y0), {uv_rect.z, uv_rect.y}, color},
    {xform(x1, y1), {uv_rect.z, uv_rect.w}, color},
    {xform(x0, y1), {uv_rect.x, uv_rect.w}, color},
  });
  Renderer2D::draw_quad(layer, tex, blend, verts);
}

} // namespace

void Renderer2D::draw_sprite(DrawLayer layer, SpriteId id, const SpriteDrawOpts& opts) {
  kawa_assert(self.has_value(), "Renderer2D uninitialized");
  const auto& sprite = AssetManager::get_sprite(id);
  auto uv = sprite.uv_rect();
  if (opts.flip_x) {
    std::swap(uv.x, uv.z);
  }
  if (opts.flip_y) {
    std::swap(uv.y, uv.w);
  }
  const Vec2f32 size{sprite.size().x * opts.scale.x, sprite.size().y * opts.scale.y};
  submit_quad_transform(layer, sprite.texture(), opts.blend, opts.pos, size, sprite.pivot(),
                        opts.rot, uv, opts.color);
}

void Renderer2D::draw_rect(DrawLayer layer, const RectDrawOpts& opts) {
  kawa_assert(self.has_value(), "Renderer2D uninitialized");
  if (opts.size.x <= 0.f || opts.size.y <= 0.f) {
    return;
  }
  submit_quad_transform(layer, self->res.white_tex, opts.blend, opts.pos, opts.size, {0.5f, 0.5f},
                        opts.rot, {0.f, 0.f, 1.f, 1.f}, opts.color);
}

void Renderer2D::draw_text(DrawLayer layer, FontId font_id, std::string_view utf8,
                           const TextDrawOpts& opts) {
  kawa_assert(self.has_value(), "Renderer2D uninitialized");
  if (utf8.empty()) {
    return;
  }
  if (!self->draw_layers[(size_t)layer]) {
    return;
  }

  const auto& font = AssetManager::get_font(font_id);
  const u16 px_size = opts.size > 0 ? opts.size : static_cast<u16>(font.pixel_size());
  const f32 lh = font.line_height(px_size) * opts.scale.y;
  const f32 asc = font.ascender(px_size) * opts.scale.y;

  // rasterize the glyphs up front, this way an atlas growth can't invalidate earlier UVs
  {
    auto pre = utf8;
    while (!pre.empty()) {
      const u32 cp = decode_utf8_next(pre);
      if (cp != '\n') {
        (void)font.glyph_at(cp, px_size, opts.outline_size);
      }
    }
  }

  const auto font_tex = font.texture();
  kawa_assert(font_tex != rhi::TEXTURE_NONE);
  auto& cmd_list = self->layers[static_cast<size_t>(layer)];

  f32 baseline_y = opts.pos.y + asc;
  auto remaining = utf8;
  while (!remaining.empty()) {
    const size_t nl = remaining.find('\n');
    const auto line = (nl == std::string_view::npos) ? remaining : remaining.substr(0, nl);
    remaining = (nl == std::string_view::npos) ? std::string_view{} : remaining.substr(nl + 1);
    f32 line_w = 0.f;
    if (opts.align != TextAlign::Left) {
      line_w = font.measure_text(line, px_size, opts.outline_size).x * opts.scale.x;
    }

    f32 pen_x = opts.pos.x;
    if (opts.align == TextAlign::Center) {
      pen_x -= line_w * 0.5f;
    } else if (opts.align == TextAlign::Right) {
      pen_x -= line_w;
    }

    std::string_view cursor = line;
    while (!cursor.empty()) {
      const u32 cp = decode_utf8_next(cursor);
      auto glyph = font.glyph_at(cp, px_size, opts.outline_size);
      if (!glyph) {
        continue;
      }

      if (glyph->size.x > 0.f && glyph->size.y > 0.f) {
        const f32 x0 = pen_x + glyph->bearing.x * opts.scale.x;
        const f32 y0 = baseline_y - glyph->bearing.y * opts.scale.y;
        const f32 x1 = x0 + glyph->size.x * opts.scale.x;
        const f32 y1 = y0 + glyph->size.y * opts.scale.y;

        const auto& uv = glyph->uv_rect;
        const auto verts = to_array<Vertex2D>({
          {{x0, y0}, {uv.x, uv.y}, opts.color},
          {{x1, y0}, {uv.z, uv.y}, opts.color},
          {{x1, y1}, {uv.z, uv.w}, opts.color},
          {{x0, y1}, {uv.x, uv.w}, opts.color},
        });
        cmd_list.emplace_back(verts, font_tex, opts.outline_color, opts.blend, true);
      }
      pen_x += glyph->advance * opts.scale.x;
    }

    baseline_y += lh;
  }
}

namespace {

void flush_layer(DrawLayer layer) {
  const auto& cmds = self->layers[(size_t)layer];
  if (cmds.empty()) {
    return;
  }
  if (!self->draw_layers[(size_t)layer]) {
    return;
  }

  size_t run_start = 0;
  while (run_start < cmds.size()) {
    const auto& head = cmds[run_start];
    size_t run_end = run_start + 1;
    while (run_end < cmds.size()) {
      const auto& cur = cmds[run_end];
      const bool same_state = cur.is_text == head.is_text && cur.blend == head.blend &&
                              cur.texture == head.texture &&
                              (!head.is_text || (cur.outline_color == head.outline_color));
      if (!same_state) {
        break;
      }
      ++run_end;
    }
    flush_batch({cmds.data() + run_start, run_end - run_start});
    run_start = run_end;
  }
}

} // namespace

void Renderer2D::end_frame() {
  kawa_assert(self.has_value(), "Renderer2D uninitialized");
  self->device->begin_frame();

  // first pass, render gameplay layers in the playfield FBO
  // note: center origin, +Y down
  self->device->bind_render_target(self->res.playfield_rt);
  self->device->set_viewport(0, 0, self->playfield_w, self->playfield_h);
  self->device->clear(rhi::CLEAR_COLOR, self->playfield_clear);

  const f32 half_w = static_cast<f32>(self->playfield_w) * 0.5f;
  const f32 half_h = static_cast<f32>(self->playfield_h) * 0.5f;
  const auto pf_proj = ran::ortho(-half_w, half_w, half_h, -half_h);
  self->device->update_buffer(self->res.frame_ubo, 0, &pf_proj, sizeof(pf_proj));
  self->device->bind_uniform_buffer(0, self->res.frame_ubo, 0, sizeof(pf_proj));

  for (size_t i = 0; i < static_cast<size_t>(DrawLayer::UiBg); ++i) {
    flush_layer(static_cast<DrawLayer>(i));
  }

  // second pass, composite the playfield FBO and the UI layer in the backbuffer
  // note: top left origin, +Y down
  self->device->bind_render_target(nullopt);
  self->device->set_viewport(0, 0, self->win_w, self->win_h);
  self->device->clear(rhi::CLEAR_COLOR, self->backbuffer_clear);

  const auto ui_proj =
    ran::ortho(0.f, static_cast<f32>(self->win_w), static_cast<f32>(self->win_h), 0.f);
  self->device->update_buffer(self->res.frame_ubo, 0, &ui_proj, sizeof(ran::Mat4f32));
  self->device->bind_uniform_buffer(0, self->res.frame_ubo, 0, sizeof(ran::Mat4f32));

  flush_layer(DrawLayer::UiBg);

  if (self->render_playfield) {
    if (auto pf_tex = self->device->render_target_color_texture(self->res.playfield_rt)) {
      const auto comp_center = self->viewport.pos + self->viewport.shake_offset;
      const Vec2f32 comp_size{
        static_cast<f32>(self->playfield_w) * self->viewport.scale.x,
        static_cast<f32>(self->playfield_h) * self->viewport.scale.y,
      };
      const f32 hx = comp_size.x * 0.5f;
      const f32 hy = comp_size.y * 0.5f;
      const f32 c = std::cos(self->viewport.rot);
      const f32 s = std::sin(self->viewport.rot);
      const auto xform = [&](f32 lx, f32 ly) -> Vec2f32 {
        return {comp_center.x + lx * c - ly * s, comp_center.y + lx * s + ly * c};
      };

      // top row at v = 1 and bottom row at v = 0 in ogl
      const auto verts = to_array<Vertex2D>({
        {xform(-hx, -hy), {0.f, 1.f}, {1.f, 1.f, 1.f, 1.f}},
        {xform(hx, -hy), {1.f, 1.f}, {1.f, 1.f, 1.f, 1.f}},
        {xform(hx, hy), {1.f, 0.f}, {1.f, 1.f, 1.f, 1.f}},
        {xform(-hx, hy), {0.f, 0.f}, {1.f, 1.f, 1.f, 1.f}},
      });
      const QuadCmd composite{
        .verts = verts,
        .texture = *pf_tex,
        .outline_color = {0.f, 0.f, 0.f, 1.f},
        .blend = BlendMode::Alpha,
        .is_text = false,
      };
      flush_batch({&composite, 1});
    }
  }

  flush_layer(DrawLayer::Ui);
  self->device->end_frame();
}

Optional<DrawLayer> Renderer2D::active_hook_layer() noexcept {
  kawa_assert(self.has_value(), "Renderer2D uninitialized");
  return self->hook_layer;
}

void Renderer2D::set_hook_layer(Optional<DrawLayer> layer) noexcept {
  kawa_assert(self.has_value(), "Renderer2D uninitialized");
  self->hook_layer = layer;
}

RenderHookScope::RenderHookScope(DrawLayer layer) : _prev(Renderer2D::active_hook_layer()) {
  kawa_assert(self.has_value(), "Renderer2D uninitialized");
  Renderer2D::set_hook_layer(layer);
}

RenderHookScope::~RenderHookScope() {
  kawa_assert(self.has_value(), "Renderer2D uninitialized");
  Renderer2D::set_hook_layer(_prev);
}

} // namespace kawa
