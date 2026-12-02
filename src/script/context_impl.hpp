#pragma once

#include "script/context.hpp"

#include <sol/sol.hpp>

namespace kawa {

class LuaContext {
public:
  static void register_entity_api(LuaContext& ctx);

public:
  LuaContext() : lua() {}

public:
  sol::state lua;
};

} // namespace kawa
