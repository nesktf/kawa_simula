#include "stage/item_entity.hpp"

#include "model/entity_type.hpp"
#include "model/registry.hpp"

namespace kawa {

Item::Item(create_t, ItemId type, EventHandle collected, EventHandle killed, const Vec2f32& pos_) :
    _type(type), _collected(collected), _killed(killed), pos(pos_) {}

ItemHandle Item::spawn(container_type& cont, TaskManager& tasks, const ItemType& type,
                       const Vec2f32& pos) {
  const auto collected = tasks.create_event();
  const auto killed = tasks.create_event();
  const auto h = cont.emplace(create_t(), type.id(), collected, killed, pos);
  auto& item = *cont.get(h);
  item.sprite = type.sprite();
  item.hitbox = type.hitbox;
  item.auto_collect = type.auto_collect;
  return make_entity_handle<EntityKind::Item>(h);
}

const ItemType& Item::type() const {
  return EntityRegistry::get_item(_type);
}

} // namespace kawa
