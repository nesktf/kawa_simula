#include "stage/entities.hpp"

#include "assets/asset_manager.hpp"

namespace kawa {

bool Hitbox::point_in_hitbox(const Vec2f32& center, const Vec2f32& point, const Vec2f32& radius) {
  if (radius.x <= 0.f || radius.y <= 0.f) {
    return false;
  }
  const f32 dx = point.x - center.x;
  const f32 dy = point.y - center.y;
  return (dx * dx) / (radius.x * radius.x) + (dy * dy) / (radius.y * radius.y) <= 1.f;
}

void AnimState::advance(SpriteOrAnim sprite, u32 ticks) {
  if (!sprite.is_anim()) {
    return;
  }
  const auto& anim = AssetManager::get_anim(sprite.as_anim());
  const auto delays = anim.delays();
  const auto frames = anim.frames();
  if (frames.empty() || delays.empty()) {
    return;
  }

  tick += ticks;
  while (true) {
    const u16 delay = std::max<u16>(1, delays[std::min<size_t>(frame, delays.size() - 1)]);
    if (tick < delay) {
      break;
    }
    tick -= delay;
    ++frame;
    if (frame >= frames.size()) {
      if (anim.loop()) {
        frame = 0;
      } else {
        frame = static_cast<u16>(frames.size() - 1);
        tick = 0;
        break;
      }
    }
  }
}

SpriteId AnimState::current_sprite(SpriteOrAnim sprite) const {
  if (!sprite.is_anim()) {
    return sprite.as_sprite();
  }
  const auto& anim = AssetManager::get_anim(sprite.as_anim());
  const auto frames = anim.frames();
  if (frames.empty()) {
    return SPRITE_ID_DEFAULT;
  }
  return frames[std::min<size_t>(frame, frames.size() - 1)];
}

bool Hitbox::contains(const Vec2f32& center, const Vec2f32& point) const {
  return point_in_hitbox(center, point, radius);
}

} // namespace kawa
