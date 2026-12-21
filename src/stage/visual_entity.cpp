#include "stage/visual_entity.hpp"

namespace kawa {

VisualSprite::VisualSprite(create_t, EventHandle killed, const Vec2f32& pos_) :
    _killed(killed), pos(pos_) {}

VisualSpriteHandle VisualSprite::spawn(container_type& cont, TaskManager& tasks,
                                       const Vec2f32& pos) {
  const auto killed = tasks.create_event();
  const auto h = cont.emplace(create_t(), killed, pos);
  return make_entity_handle<EntityKind::VisualSprite>(h);
}

VisualText::VisualText(create_t, EventHandle killed, const Vec2f32& pos_) :
    _killed(killed), pos(pos_) {}

VisualTextHandle VisualText::spawn(container_type& cont, TaskManager& tasks, const Vec2f32& pos) {
  const auto killed = tasks.create_event();
  const auto h = cont.emplace(create_t(), killed, pos);
  return make_entity_handle<EntityKind::VisualText>(h);
}

} // namespace kawa
