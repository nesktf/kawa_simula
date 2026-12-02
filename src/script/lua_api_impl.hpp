#pragma once

#include "script/lua_api.hpp"

#include <sol/sol.hpp>

namespace kawa {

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

} // namespace kawa
