#pragma once

#include "model/registry_table.hpp"
#include "script/context.hpp"
#include "util/identifier.hpp"

namespace kawa {

class PlayerType {
private:
  struct create_t {};

public:
  static constexpr size_t MAX_SHOT_TYPES = 8;
  using id_type = PlayerId;
  static constexpr id_type NULL_ID = PLAYER_ID_NONE;
  using table_type = RegistryTable<PlayerType>;

public:
  struct Stats {
    f32 speed = 4.5f;
    f32 focus_speed = 2.0f;
    f32 hitbox = 2.5f;
    f32 graze_radius = 24.f;
    f32 pickup_radius = 32.f;
    f32 poc_line = -80.f;
    u32 deathbomb_ticks = 8;
    f32 max_power = 4.0f;
  };

  struct Anims {
    Anims(SpriteOrAnim idle_) : idle(idle_) {}

    SpriteOrAnim idle;
    SpriteOrAnim left{};
    SpriteOrAnim right{};
    AnimId idle_to_left{};
    AnimId idle_to_right{};
  };

  class ShotType {
  public:
    ShotType(std::string_view id, LangKeyView name_key, LangKeyView spell_name_key,
             LuaFuncRef&& shot_task, LuaFuncRef&& bomb_task);

  public:
    std::string_view id() const noexcept { return _id; }

    LangKeyView name_key() const noexcept { return _name_key; }

    LangKeyView spell_name_key() const noexcept { return _spell_name_key; }

    sol::protected_function shot_task() const noexcept;

    sol::protected_function bomb_task() const noexcept;

  private:
    std::string _id;
    LangKey _name_key;       // name used in the shot selection
    LangKey _spell_name_key; // name that shows up when using the bomb
    LuaFuncRef _shot_task;
    LuaFuncRef _bomb_task;

  public:
    Optional<LangKey> desc_key;
    Optional<Stats> stats_override;
    Optional<LuaFuncRef> setup_task;
    NullSpriteOrAnim bomb_portrait;
    u32 bomb_duration = 180;
  };

public:
  static auto register_entry(table_type& tbl, const NamespacedKey& key, LangKeyView name_key,
                             SpriteOrAnim idle_anim, SpriteOrAnim portrait)
    -> RegistryExpect<Ref<PlayerType>>;

public:
  PlayerType(create_t, PlayerId id, const NamespacedKey& key, LangKeyView name_key,
             SpriteOrAnim idle_anim, SpriteOrAnim portrait);

  KAWA_ROF_DEFAULT_NO_COPY(PlayerType);

public:
  auto add_shot(std::string_view id, LangKeyView name_key, LangKeyView spell_name_key,
                LuaFuncRef&& shot_task, LuaFuncRef&& bomb_task) -> RegistryExpect<Ref<ShotType>>;

public:
  PlayerId id() const noexcept { return _id; }

  const NamespacedKey& key() const noexcept { return _key; }

  LangKeyView name_key() const noexcept { return _name_key; }

  SpriteOrAnim portrait() const noexcept { return _portrait; }

  Span<ShotType> shots() noexcept { return {_shots.data(), _shots.size()}; }

  Span<const ShotType> shots() const noexcept { return {_shots.data(), _shots.size()}; }

private:
  PlayerId _id;
  NamespacedKey _key;
  LangKey _name_key;
  SpriteOrAnim _portrait;
  InlineVec<ShotType, MAX_SHOT_TYPES> _shots;

public:
  Optional<LangKey> desc_key;
  Anims anims;
  Stats stats;
};

} // namespace kawa
