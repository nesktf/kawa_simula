#pragma once

#include "stage/entities.hpp"
#include "render/renderer2d.hpp"

namespace kawa {

class VisualSprite {
private:
  struct create_t {};

public:
  using container_type = Freelist<VisualSprite>;

public:
  static VisualSpriteHandle spawn(container_type& cont, TaskManager& tasks, const Vec2f32& pos);

public:
  VisualSprite(create_t, EventHandle killed, const Vec2f32& pos);

public:
  EventHandle killed_event() const noexcept { return _killed; }

private:
  EventHandle _killed;

public:
  Vec2f32 pos{};
  Vec2f32 scale{1.f, 1.f};
  f32 rot = 0.f;
  f32 ang_speed = 0.f;
  u32 color = 0xFFFFFFFFu;
  u32 color_end = 0xFFFFFFFFu;
  f32 alpha = 1.f;
  f32 alpha_end = 0.f;
  SpriteOrAnim sprite{};
  AnimState anim{};
  MovementState movement{};
  DrawLayer layer = DrawLayer::Particle;
  BlendMode blend = BlendMode::Add;
  u32 timeout = 1;
  u64 age = 0;
  bool required = false;
  bool visible = true;
  bool dead = false;
};

class VisualText {
private:
  struct create_t {};

public:
  using container_type = Freelist<VisualText>;

public:
  static VisualTextHandle spawn(container_type& cont, TaskManager& tasks, const Vec2f32& pos);

public:
  VisualText(create_t, EventHandle killed, const Vec2f32& pos);

public:
  EventHandle killed_event() const noexcept { return _killed; }

private:
  EventHandle _killed;

public:
  std::string text{};
  FontId font = FONT_ID_DEFAULT;
  Vec2f32 pos{};
  Vec2f32 scale{1.f, 1.f};
  f32 rot = 0.f;
  u16 size = 0;
  TextAlign align = TextAlign::Left;
  u32 color = 0xFFFFFFFFu;
  u32 outline_color = 0x000000FFu;
  u8 outline_size = 0;
  f32 alpha = 1.f;
  DrawLayer layer = DrawLayer::Ui;
  u32 timeout = 0;
  u64 age = 0;
  bool visible = true;
  bool dead = false;
};

} // namespace kawa
