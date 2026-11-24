#include "script/lua_api_impl.hpp"

namespace okuu {

void ScriptContext::LuaDeleter::operator()(LuaContext* lua) noexcept {
  delete lua;
}

ScriptContext ScriptContext::create() {
  auto* ctx = new LuaContext();
  ctx->lua.open_libraries(sol::lib::base, sol::lib::table, sol::lib::math, sol::lib::package,
                          sol::lib::ffi);
  sol::table api = ctx->lua.create_named_table("okuu");
  api["_ctx"] = ctx;

  return {create_t(), Unq<LuaContext, LuaDeleter>{ctx}};
}

} // namespace okuu
