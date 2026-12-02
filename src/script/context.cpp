#include "script/context_impl.hpp"

namespace kawa {

void ScriptContext::LuaDeleter::operator()(LuaContext* lua) noexcept {
  delete lua;
}

ScriptContext ScriptContext::create() {
  auto* ctx = new LuaContext();
  ctx->lua.open_libraries(sol::lib::base, sol::lib::table, sol::lib::math, sol::lib::package,
                          sol::lib::ffi);
  sol::table api = ctx->lua.create_named_table("kawa");
  api["_ctx"] = ctx;

  // init lua apis
  LuaContext::register_entity_api(*ctx);

  return {create_t(), Unq<LuaContext, LuaDeleter>{ctx}};
}

} // namespace kawa
