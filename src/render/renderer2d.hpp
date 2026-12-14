#pragma once

#include "render/device.hpp"

#include <string_view>

namespace kawa {

enum class DrawLayer : u8 {
  Bg = 0,
  Enemy,
  Player,
  Bullet,
  Laser,
  Particle,
  Overlay,
  UiBg,
  Ui,
};

enum class BlendMode : u8 {
  Alpha = 0,
  Add,
  Multiply,
};

enum class TextAlign : u8 {
  Left = 0,
  Center,
  Right,
};

struct Vertex2D {
  Vec2f32 pos{};
  Vec2f32 uv{};
  ran::Vec4f32 color{1.f, 1.f, 1.f, 1.f};
};

static_assert(sizeof(Vertex2D) == 32);

struct StageViewport {
  Vec2f32 playfield_size{384.f, 448.f};
  Vec2f32 pos{640.f, 360.f};
  Vec2f32 scale{1.f, 1.f};
  f32 rot = 0.f;
  Vec2f32 shake_offset{0.f, 0.f};
};

struct SpriteDrawOpts {
  Vec2f32 pos{0.f, 0.f};
  Vec2f32 scale{1.f, 1.f};
  f32 rot = 0.f;
  ran::Vec4f32 color{1.f, 1.f, 1.f, 1.f};
  BlendMode blend = BlendMode::Alpha;
  bool flip_x = false;
  bool flip_y = false;
};

struct RectDrawOpts {
  Vec2f32 pos{0.f, 0.f};
  Vec2f32 size{0.f, 0.f};
  f32 rot = 0.f;
  ran::Vec4f32 color{1.f, 1.f, 1.f, 1.f};
  BlendMode blend = BlendMode::Alpha;
};

struct TextDrawOpts {
  Vec2f32 pos{0.f, 0.f};
  u16 size = 0;
  TextAlign align = TextAlign::Left;
  ran::Vec4f32 color{1.f, 1.f, 1.f, 1.f};
  ran::Vec4f32 outline_color{0.f, 0.f, 0.f, 1.f};
  u8 outline_size = 0;
  Vec2f32 scale{1.f, 1.f};
  BlendMode blend = BlendMode::Alpha;
};

class Renderer2D {
private:
  Renderer2D() = default;

public:
  static void initialize(rhi::IRenderDevice& device, u32 playfield_w = 384, u32 playfield_h = 448);
  static void destroy();

public:
  static void toggle_layer(DrawLayer layer, bool flag);
  static void toggle_playfield(bool flag);
  static void begin_frame(u32 win_w, u32 win_h, const StageViewport& viewport,
                          ran::Vec4f32 playfield_clear = {0.f, 0.f, 0.f, 1.f},
                          ran::Vec4f32 backbuffer_clear = {0.08f, 0.08f, 0.1f, 1.f});
  static void end_frame();

public:
  static void draw_quad(DrawLayer layer, rhi::Texture tex, BlendMode blend,
                        const Array<Vertex2D, 4>& verts);
  static void draw_sprite(DrawLayer layer, SpriteId id, const SpriteDrawOpts& opts = {});
  static void draw_rect(DrawLayer layer, const RectDrawOpts& opts);
  static void draw_text(DrawLayer layer, FontId font_id, std::string_view utf8,
                        const TextDrawOpts& opts = {});

public:
  static Optional<DrawLayer> active_hook_layer() noexcept;
  static void set_hook_layer(Optional<DrawLayer> layer) noexcept;
};

class RenderHookScope {
public:
  RenderHookScope(DrawLayer layer);
  ~RenderHookScope();
  KAWA_NO_COPY(RenderHookScope);
  KAWA_NO_MOVE(RenderHookScope);

private:
  Optional<DrawLayer> _prev;
};

} // namespace kawa
