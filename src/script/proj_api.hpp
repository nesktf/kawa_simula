#pragma once

#include "script/entity_api.hpp"

namespace kawa {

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

} // namespace kawa
