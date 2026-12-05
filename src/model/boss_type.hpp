#pragma once

#include "model/registry_table.hpp"
#include "script/lua_types.hpp"
#include "util/identifier.hpp"

#include <variant>

namespace kawa {

class EntityRegistry;

class BossType {
private:
  struct create_t {};

  friend EntityRegistry;

public:
  static constexpr size_t MAX_UNITS = 4;
  using id_type = BossId;
  static constexpr id_type NULL_ID = BOSS_ID_NONE;
  using table_type = RegistryTable<BossType>;

public:
  class BossUnit {
  public:
    BossUnit(std::string_view id, SpriteOrAnim sprite_);

  public:
    std::string_view id() const noexcept { return _id; }

  private:
    std::string _id;

  public:
    SpriteOrAnim sprite;
    f32 shot_hitbox = 16.f;
    f32 hurt_hitbox = 12.f;
    f32 damage_mult = 1.f;
    f32 bomb_mult = 1.f;
    bool active = true;
  };

public:
  static auto register_entry(table_type& tbl, const NamespacedKey& key, LangKeyView name_key,
                             SpriteOrAnim portrait, LuaFuncRef&& setup_hook,
                             std::string_view unit_id, SpriteOrAnim unit_sprite)
    -> RegistryExpect<Ref<BossType>>;

public:
  BossType(create_t, BossId id, const NamespacedKey& key, LangKeyView name_key,
           SpriteOrAnim portrait, LuaFuncRef&& setup_hook, std::string_view unit_id,
           SpriteOrAnim unit_sprite);

public:
  auto add_unit(std::string_view id, SpriteOrAnim sprite) -> RegistryExpect<Ref<BossUnit>>;

public:
  BossId id() const noexcept { return _id; }

  const NamespacedKey& key() const noexcept { return _key; }

  LangKeyView name_key() const noexcept { return _name_key; }

  SpriteOrAnim portrait() const noexcept { return _portrait; }

  BossUnit& main_unit() noexcept { return _units[0]; }

  const BossUnit& main_unit() const noexcept { return _units[0]; }

  Span<BossUnit> units() noexcept { return {_units.data(), _units.size()}; }

  Span<const BossUnit> units() const noexcept { return {_units.data(), _units.size()}; }

  bool is_multi() const noexcept { return _units.size() > 1; }

  const LuaFuncRef& setup_hook() const noexcept { return _setup_hook; }

private:
  BossId _id;
  NamespacedKey _key;
  LangKey _name_key;
  SpriteOrAnim _portrait;
  LuaFuncRef _setup_hook;
  InlineVec<BossUnit, MAX_UNITS> _units;

public:
  Optional<LangKey> desc_key;
};

class SpellcardType {
private:
  struct create_t {};

  friend EntityRegistry;

public:
  using id_type = SpellcardId;
  static constexpr id_type NULL_ID = SPELLCARD_ID_NONE;
  using table_type = RegistryTable<SpellcardType>;

public:
  struct PracticeOpts {
    NamespacedKey bgm_key;
  };

  using HpMap = Array<f32, BossType::MAX_UNITS>;
  using HpData = std::variant<HpMap, LuaFuncRef>;

  struct SpellBg {
    SpriteOrAnim sprite;
    SpriteOrAnim sprite_back;
    Vec2f32 dir{};
    Vec2f32 dir_back{};
  };

  using BackgroundData = std::variant<std::monostate, LuaFuncRef, SpellBg>;

public:
  static auto register_entry(table_type& tbl, const NamespacedKey& key,
                             const NamespacedKey& boss_key, const NamespacedKey& stage_key,
                             LangKeyView name_key, HpData&& hp, LuaFuncRef&& task)
    -> RegistryExpect<Ref<SpellcardType>>;

public:
  SpellcardType(create_t, SpellcardId id, const NamespacedKey& key, const NamespacedKey& boss_key,
                const NamespacedKey& stage_key, LangKeyView name_key, HpData&& hp,
                LuaFuncRef&& task);
  KAWA_ROF_DEFAULT_NO_COPY(SpellcardType);

public:
  void set_name_key(Difficulty diff, LangKeyView name_key);

public:
  template<typename Fn>
  auto visit_hp(Fn&& func) const {
    return std::visit(func, _hp);
  }

  SpellcardId id() const noexcept { return _id; }

  const NamespacedKey& key() const noexcept { return _key; }

  const NamespacedKey& boss_key() const noexcept { return _boss_key; }

  const NamespacedKey& stage_key() const noexcept { return _stage_key; }

  Span<const LangKey, DIFF_COUNT> name_keys() const noexcept { return _name_keys; }

  const LuaFuncRef& task() const noexcept { return _task; }

private:
  SpellcardId _id;
  NamespacedKey _key;
  NamespacedKey _boss_key;
  NamespacedKey _stage_key;
  Array<LangKey, DIFF_COUNT> _name_keys;
  HpData _hp;
  LuaFuncRef _task;

public:
  std::unordered_map<NamespacedKey, u32, NamespacedKey::Hash> drops;
  Array<bool, BossType::MAX_UNITS> active_units;
  Array<Vec2f32, BossType::MAX_UNITS> unit_pos;
  Optional<PracticeOpts> practice;
  BackgroundData background;
  NullSpriteOrAnim portrait_override;
  i64 bonus_base = 0;
  u32 timeout = 30 * TICKRATE; // ticks*TICKRATE
  u32 start_delay = 60;
  u32 end_delay = 60;
  f32 damage_mult = 1.f;
  f32 bomb_mult = 1.f;
  u8 difficulties_mask = DIFF_MASK_MAIN;
  bool survival = false;
};

} // namespace kawa
