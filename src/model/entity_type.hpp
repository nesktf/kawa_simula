#pragma once

#include "model/registry_table.hpp"
#include "script/lua_types.hpp"
#include "util/identifier.hpp"

namespace kawa {

class EnemyType {
private:
  struct create_t {};

public:
  using id_type = EnemyId;
  static constexpr id_type NULL_ID = ENEMY_ID_NONE;
  using table_type = RegistryTable<EnemyType>;

public:
  static auto register_entry(table_type& tbl, const NamespacedKey& key, SpriteOrAnim sprite,
                             LuaFuncRef&& task) -> RegistryExpect<Ref<EnemyType>>;

public:
  EnemyType(create_t, EnemyId id, const NamespacedKey& key, SpriteOrAnim sprite,
            LuaFuncRef&& task);
  KAWA_ROF_DEFAULT_NO_COPY(EnemyType);

public:
  EnemyId id() const noexcept { return _id; }

  const NamespacedKey& key() const noexcept { return _key; }

  SpriteOrAnim sprite() const noexcept { return _sprite; }

  const LuaFuncRef& task() const noexcept { return _task; }

private:
  EnemyId _id;
  NamespacedKey _key;
  SpriteOrAnim _sprite;
  LuaFuncRef _task;
};

class ItemType {
private:
  struct create_t {};

public:
  using id_type = ItemId;
  static constexpr id_type NULL_ID = ITEM_ID_NONE;
  using table_type = RegistryTable<ItemType>;

public:
  static auto register_entry(table_type& tbl, const NamespacedKey& key, SpriteOrAnim sprite)
    -> RegistryExpect<Ref<ItemType>>;

public:
  ItemType(create_t, ItemId id, const NamespacedKey& key, SpriteOrAnim sprite);
  KAWA_ROF_DEFAULT_NO_COPY(ItemType);

public:
  ItemId id() const noexcept { return _id; }

  const NamespacedKey& key() const noexcept { return _key; }

  SpriteOrAnim sprite() const noexcept { return _sprite; }

private:
  ItemId _id;
  NamespacedKey _key;
  SpriteOrAnim _sprite;

public:
  NullSpriteId indicator;
  Optional<LuaFuncRef> on_collect;
  Optional<LuaFuncRef> task;
  f32 hitbox = 1.f; // hitbox <= 0.f marks no hitbox
  bool auto_collect = true;
};

} // namespace kawa
