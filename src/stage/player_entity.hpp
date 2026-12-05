#pragma once

#include "entity/player_entity.hpp"

namespace kawa {

class PlayerEntity {
public:
  PlayerEntity(PlayerId id) noexcept : _id(id) {}

public:
  PlayerId id() const noexcept { return _id; }

private:
  PlayerId _id;

public:
  Vec2f32 pos{};
  Vec2f32 scale{};
  f32 rot{};
  u32 health{};
  u32 points{};
  u32 graze{};
};

} // namespace kawa
