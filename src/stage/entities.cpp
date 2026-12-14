#include "stage/entities.hpp"

#include "assets/asset_manager.hpp"
#include "model/entity_type.hpp"
#include "model/registry.hpp"

namespace kawa {

bool Hitbox::point_in_hitbox(const Vec2f32& center, const Vec2f32& point, const Vec2f32& radius) {
  if (radius.x <= 0.f || radius.y <= 0.f) {
    return false;
  }
  const f32 dx = point.x - center.x;
  const f32 dy = point.y - center.y;
  return (dx * dx) / (radius.x * radius.x) + (dy * dy) / (radius.y * radius.y) <= 1.f;
}

void AnimState::advance(SpriteOrAnim sprite, u32 ticks) {
  if (!sprite.is_anim()) {
    return;
  }
  const auto& anim = AssetManager::get_anim(sprite.as_anim());
  const auto delays = anim.delays();
  const auto frames = anim.frames();
  if (frames.empty() || delays.empty()) {
    return;
  }

  tick += ticks;
  while (true) {
    const u16 delay = std::max<u16>(1, delays[std::min<size_t>(frame, delays.size() - 1)]);
    if (tick < delay) {
      break;
    }
    tick -= delay;
    ++frame;
    if (frame >= frames.size()) {
      if (anim.loop()) {
        frame = 0;
      } else {
        frame = static_cast<u16>(frames.size() - 1);
        tick = 0;
        break;
      }
    }
  }
}

SpriteId AnimState::current_sprite(SpriteOrAnim sprite) const {
  if (!sprite.is_anim()) {
    return sprite.as_sprite();
  }
  const auto& anim = AssetManager::get_anim(sprite.as_anim());
  const auto frames = anim.frames();
  if (frames.empty()) {
    return SPRITE_ID_DEFAULT;
  }
  return frames[std::min<size_t>(frame, frames.size() - 1)];
}

bool Hitbox::contains(const Vec2f32& center, const Vec2f32& point) const {
  return point_in_hitbox(center, point, radius);
}

Enemy::Enemy(create_t, EnemyId type, EventHandle killed, const Vec2f32& pos_) :
    _type(type), _killed(killed), pos(pos_) {}

EnemyHandle Enemy::spawn(container_type& cont, TaskManager& tasks, const EnemyType& type,
                         const Vec2f32& pos) {
  const auto killed = tasks.create_event();
  const auto h = cont.emplace(create_t(), type.id(), killed, pos);
  auto& enemy = *cont.get(h);
  enemy.sprite = type.sprite();
  enemy.max_hp = enemy.hp;
  return make_entity_handle<EntityKind::Enemy>(h);
}

const EnemyType& Enemy::type() const {
  return EntityRegistry::get_enemy(_type);
}

Projectile::Projectile(create_t, EventHandle killed, EventHandle cleared, DrawLayer layer,
                       const Vec2f32& pos_) :
    _killed(killed), _cleared(cleared), _layer(layer), pos(pos_) {}

EnemyProjectileHandle Projectile::spawn_enemy(container_type& cont, TaskManager& tasks,
                                              const Vec2f32& pos) {
  const auto killed = tasks.create_event();
  const auto cleared = tasks.create_event();
  const auto h = cont.emplace(create_t(), killed, cleared, DrawLayer::Bullet, pos);
  return make_entity_handle<EntityKind::EnemyProjectile>(h);
}

PlayerShotHandle Projectile::spawn_player(container_type& cont, TaskManager& tasks,
                                          const Vec2f32& pos) {
  const auto killed = tasks.create_event();
  const auto cleared = tasks.create_event();
  const auto h = cont.emplace(create_t(), killed, cleared, DrawLayer::Player, pos);
  return make_entity_handle<EntityKind::PlayerShot>(h);
}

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

PlayerState::PlayerState() = default;

void PlayerState::init(TaskManager& tasks, const PlayerType& type, PlayerShotId shot,
                       const Vec2f32& pos) {
  reset();
  {
    const auto shoot = tasks.create_event();
    const auto bomb_used = tasks.create_event();
    const auto hit = tasks.create_event();
    const auto death = tasks.create_event();
    const auto respawn = tasks.create_event();
    const auto focus_changed = tasks.create_event();
    const auto power_changed = tasks.create_event();
    const auto graze = tasks.create_event();
    const auto item_collected = tasks.create_event();
    _events.emplace(shoot, bomb_used, hit, death, respawn, focus_changed, power_changed, graze,
                    item_collected);
  }
  _type = type.id();
  kawa_assert((size_t)shot < type.shots().size()); // delegate this to the stage
  _shot = shot;
  stats = type.shots()[shot].stats_override.value_or(type.stats);
  deathbomb_window = stats.deathbomb_ticks;
  bomb_duration = type.shots()[shot].bomb_duration;
  this->pos = pos;
}

void PlayerState::reset() {
  _type.reset();
  _shot.reset();
  _events.reset(); // we assume the task manager was also reset
  stats = {};
  shot_task.reset();
  bomb_task.reset();
  controller_task.reset();
  pos = {};
  vel = {};
  focus_delta = 0.f;
  is_focused = false;
  is_shooting = false;
  alive = true;
  lives = 3;
  bombs = 3;
  power = 0.f;
  score = 0;
  graze = 0;
  invuln_ticks = 0;
  deathbomb_ticks = 0;
  deathbomb_window = 8;
  bomb_duration = 180;
}

const PlayerType& PlayerState::type() const {
  kawa_assert(_type.has_value(), "Player not initialized");
  return EntityRegistry::get_player(*_type);
}

const PlayerType::ShotType& PlayerState::shot() const {
  kawa_assert(_shot.has_value(), "Player not initialized");
  return type().shots()[*_shot];
}

const PlayerState::PlayerEvents& PlayerState::events() const {
  kawa_assert(_events.has_value(), "Player not initialized");
  return *_events;
}

} // namespace kawa
