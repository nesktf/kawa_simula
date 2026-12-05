#include "model/entity_type.hpp"

namespace kawa {

EnemyType::EnemyType(create_t, EnemyId id, const NamespacedKey& key, SpriteOrAnim sprite,
                     LuaFuncRef&& task) :
    _id(id), _key(key), _sprite(sprite), _task(std::move(task)) {
  kawa_assert(_id != NULL_ID);
  kawa_assert(!_task.moved_from());
}

auto EnemyType::register_entry(table_type& tbl, const NamespacedKey& key, SpriteOrAnim sprite,
                               LuaFuncRef&& task) -> RegistryExpect<Ref<EnemyType>> {
  return tbl.emplace(create_t(), key, sprite, std::move(task));
}

ItemType::ItemType(create_t, ItemId id, const NamespacedKey& key, SpriteOrAnim sprite) :
    _id(id), _key(key), _sprite(sprite) {
  kawa_assert(_id != NULL_ID);
}

auto ItemType::register_entry(table_type& tbl, const NamespacedKey& key, SpriteOrAnim sprite)
  -> RegistryExpect<Ref<ItemType>> {
  return tbl.emplace(create_t(), key, sprite);
}

} // namespace kawa
