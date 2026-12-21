#pragma once

#include "script/context_impl.hpp"

namespace kawa {

class LuaPlayer {
public:
  LuaPlayer(Stage& stage) noexcept;

public:
  static LuaPlayer current_player(sol::this_state s);

public:
  Vec2f32& pos() const;
  void set_pos(const Vec2f32& value) const;
  Vec2f32 vel() const;
  f32 focus_delta() const;
  bool is_focused() const;
  bool is_shooting() const;
  bool is_bombing() const;
  int lives() const;
  int bombs() const;
  f32 power() const;
  u64 score() const;
  u64 graze() const;
  u32 invuln_ticks() const;

  void set_invuln(u64 ticks) const;
  void add_score(u64 amount) const;
  void add_power(u64 amount) const;
  bool is_alive() const;
  sol::table events() const;

private:
  PlayerState& _get() const;

private:
  Ref<Stage> _stage;
};

} // namespace kawa
