#pragma once

#include "entity/player.hpp"
#include "util/freelist.hpp"

#include <sol/sol.hpp>

namespace kawa {

class EntityManager;
using EntityHandle = FreelistHandle;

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

class LuaProjectileWrapper {
public:
  LuaProjectileWrapper(EntityManager& manager, EntityHandle handle) :
      _manager(manager), _handle(handle) {
    kawa_assert(!handle.is_null());
  }

public:
  // TODO: add lua methods here

private:
  Ref<EntityManager> _manager;
  EntityHandle _handle;
};

class LuaBossWrapper {
public:
  LuaBossWrapper(EntityManager& manager, EntityHandle handle) :
      _manager(manager), _handle(handle) {
    kawa_assert(!handle.is_null());
  }

public:
  // TODO: add lua methods here

private:
  Ref<EntityManager> _manager;
  EntityHandle _handle;
};

class LuaEnemyWrapper {
public:
  LuaEnemyWrapper(EntityManager& manager, EntityHandle handle) :
      _manager(manager), _handle(handle) {
    kawa_assert(!handle.is_null());
  }

public:
  // TODO: add lua methods here

private:
  Ref<EntityManager> _manager;
  EntityHandle _handle;
};

class LuaItemWrapper {
public:
  LuaItemWrapper(EntityManager& manager, EntityHandle handle) :
      _manager(manager), _handle(handle) {
    kawa_assert(!handle.is_null());
  }

public:
  // TODO: add lua methods here

private:
  Ref<EntityManager> _manager;
  EntityHandle _handle;
};

class LuaLaserWrapper {
public:
  LuaLaserWrapper(EntityManager& manager, EntityHandle handle) :
      _manager(manager), _handle(handle) {
    kawa_assert(!handle.is_null());
  }

public:
  // TODO: add lua methods here

private:
  Ref<EntityManager> _manager;
  EntityHandle _handle;
};

} // namespace kawa
