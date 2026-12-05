#pragma once

#include "entity/player_entity.hpp"

#include "script/entity_api.hpp"

namespace kawa {

class PlayerEntity;

struct PlayerHooks {
  sol::protected_function on_death{};
  sol::protected_function on_spell{};
  sol::protected_function on_focus{};
  sol::protected_function on_pickup{};
  sol::protected_function on_graze{};
};

KAWA_CHECK_HANDLE(PlayerHooks);

class LuaPlayerWrapper {
public:
  LuaPlayerWrapper(PlayerEntity& player) noexcept : _player(player) {}

public:
  // TODO: add lua methods here

private:
  Ref<PlayerEntity> _player;
};

} // namespace kawa
