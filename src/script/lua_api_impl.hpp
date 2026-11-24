#pragma once

#include "script/lua_api.hpp"

#include <sol/sol.hpp>

namespace okuu {

class LuaContext {
public:
  LuaContext() : lua() {}

public:
  sol::state lua;
};

class LuaEntityApi {
public:
  static void register_api(LuaContext& ctx);
};

} // namespace okuu
