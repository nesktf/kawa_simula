#pragma once

#include "model/player_type.hpp"

#include "script/entity_api.hpp"

namespace kawa {

class PlayerEntity;

class LuaPlayerWrapper {
public:
  LuaPlayerWrapper(PlayerEntity& player) noexcept : _player(player) {}

public:
  // TODO: add lua methods here

private:
  Ref<PlayerEntity> _player;
};

} // namespace kawa
