#pragma once

#include "core.hpp"

#include <sol/forward.hpp>

namespace kawa {

class LuaContext;

class ScriptContext {
private:
  struct create_t {};

public:
  struct LuaDeleter {
    void operator()(LuaContext* lua) noexcept;
  };

public:
  static ScriptContext create();

public:
  ScriptContext(create_t, Unq<LuaContext, LuaDeleter>&& lua) noexcept : _lua(std::move(lua)) {}

private:
  Unq<LuaContext, LuaDeleter> _lua;
};

} // namespace kawa
