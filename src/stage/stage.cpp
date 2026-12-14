#include "stage/stage.hpp"

#include "assets/asset_manager.hpp"
#include "input/input_manager.hpp"
#include "model/entity_type.hpp"
#include "model/registry.hpp"
#include "model/stage_type.hpp"
#include "script/context.hpp"
#include "util/logger.hpp"

#include <sol/sol.hpp>

#include <algorithm>

namespace kawa {

bool Stage::init_stage(Optional<Stage>& stage, ScriptContext& script, const StageType& type,
                       PlayerId player, PlayerShotId player_shot, Difficulty difficulty,
                       u64 seed) {
  kawa_assert(player != PLAYER_ID_NONE);
  kawa_assert(player_shot != PLAYER_SHOT_ID_NONE);

  auto& player_type = EntityRegistry::get_player(player);
  if ((u32)player_shot >= player_type.shots().size()) {
    kawa_error("Selected player shot {} is invalid for current player type '{}'", (u32)player_shot,
               player_type.key().as_view());
    return false;
  }

  auto& tasks = script.tasks();
  tasks.clear();

  StageEvents evs;
  evs.input_confirm = tasks.create_event();
  evs.player_death = tasks.create_event();
  evs.player_bomb = tasks.create_event();
  evs.pause = tasks.create_event();
  evs.resume = tasks.create_event();

  auto& stg = stage.emplace(create_t(), script, type.id(), difficulty, std::move(evs));
  stg._seed = seed;

  stg._playfield_size = type.playfield_size;
  stg._viewport.playfield_size = stg._playfield_size;
  if (type.viewport_pos) {
    stg._viewport.pos = *type.viewport_pos;
  }
  if (type.viewport_scale) {
    stg._viewport.scale = *type.viewport_scale;
  }

  // TODO: keep player pos between stage transitions
  const Vec2f32 player_pos{0.f, stg._playfield_size.y * .35f};
  stg._player.init(tasks, player_type, player_shot, player_pos);
  script.on_stage_load(stg, seed);
  return true;
}

Stage::Stage(create_t, ScriptContext& script, StageId type, Difficulty difficulty,
             StageEvents&& evs) :
    _script(script), _type(type), _difficulty(difficulty), _events(std::move(evs)) {}

Stage::~Stage() {
  _script->on_stage_unload(*this);
}

void Stage::update(const InputState& input) {
  if (_paused) {
    return;
  }

  const auto kill_player = [&]() {
    if (!_player.alive) {
      return;
    }
    if (_player.lives > 0) {
      --_player.lives;
    }
    _player.deathbomb_ticks = 0;
    _player.is_bombing = false;
    _player.is_shooting = false;
    tasks().signal_event(_player.events().death);
    tasks().signal_event(_events.player_death);

    if (_player.lives == 0) {
      _player.alive = false;
      return;
    }

    _player.pos = Vec2f32{0.f, _playfield_size.y * .35f};
    _player.invuln_ticks = 120;
    _player.bombs = 3;
    tasks().signal_event(_player.events().respawn);
  };

  ++_ticks;

  // update player
  [&]() {
    if (!_player.alive) {
      return;
    }

    if (_player.invuln_ticks > 0) {
      --_player.invuln_ticks;
    }
    if (_player.deathbomb_ticks > 0) {
      --_player.deathbomb_ticks;
      if (_player.deathbomb_ticks == 0) {
        kill_player();
        return;
      }
    }

    const auto& stats = _player.stats;
    const bool focused = input.down(InputAction::Focus);
    if (focused != _player.is_focused) {
      _player.is_focused = focused;
      sol::variadic_results args;
      args.push_back(sol::make_object(tasks().lua(), focused));
      tasks().signal_event(_player.events().focus_changed, args);
    }
    const f32 target = focused ? 1.f : 0.f;
    _player.focus_delta += (target - _player.focus_delta) * 0.25f;

    const f32 speed = stats.speed + (stats.focus_speed - stats.speed) * _player.focus_delta;
    Vec2f32 move = input.move;
    const f32 move_len2 = ran::length2(move);
    if (move_len2 > 1.f) {
      move = move / ran::sqrt(move_len2);
    }
    _player.vel = move * speed;
    _player.pos += _player.vel;

    const f32 half_w = _playfield_size.x * 0.5f;
    const f32 half_h = _playfield_size.y * 0.5f;
    _player.pos.x = ran::clamp(_player.pos.x, -half_w, half_w);
    _player.pos.y = ran::clamp(_player.pos.y, -half_h, half_h);

    _player.is_shooting = input.down(InputAction::Shoot);
  }();

  _script->on_player_tick(*this, input);
  tasks().tick();

  // update all entities
  const f32 half_w = _playfield_size.x * 0.5f;
  const f32 half_h = _playfield_size.y * 0.5f;
  const f32 bottom = half_h;
  _enemies.for_each([&](Enemy& enemy, FreelistHandle h) {
    if (enemy.dead) {
      return;
    }
    enemy.movement.update_pos(enemy.pos);
    enemy.anim.advance(enemy.sprite);
    ++enemy.age;
    if (enemy.pos.y > bottom + 64.f) {
      kill_enemy(make_entity_handle<EntityKind::Enemy>(h));
    }
  });
  _enemy_projectiles.for_each([&](Projectile& proj, FreelistHandle h) {
    if (proj.dead) {
      return;
    }
    proj.movement.update_pos(proj.pos);
    proj.rot += proj.ang_speed;
    proj.anim.advance(proj.sprite);
    ++proj.age;
    if (proj.timeout > 0 && proj.age >= proj.timeout) {
      kill_enemy_projectile(make_entity_handle<EntityKind::EnemyProjectile>(h));
      return;
    }
    if (proj.should_auto_remove() && (ran::abs(proj.pos.x) > half_w + proj.offscreen_margin ||
                                      ran::abs(proj.pos.y) > half_h + proj.offscreen_margin)) {
      kill_enemy_projectile(make_entity_handle<EntityKind::EnemyProjectile>(h));
    }
  });
  _player_shots.for_each([&](Projectile& proj, FreelistHandle h) {
    if (proj.dead) {
      return;
    }
    proj.movement.update_pos(proj.pos);
    proj.rot += proj.ang_speed;
    proj.anim.advance(proj.sprite);
    ++proj.age;
    if (proj.timeout > 0 && proj.age >= proj.timeout) {
      kill_player_shot(make_entity_handle<EntityKind::PlayerShot>(h));
      return;
    }
    if (proj.should_auto_remove() && (ran::abs(proj.pos.x) > half_w + proj.offscreen_margin ||
                                      ran::abs(proj.pos.y) > half_h + proj.offscreen_margin)) {
      kill_player_shot(make_entity_handle<EntityKind::PlayerShot>(h));
    }
  });
  _items.for_each([&](Item& item, FreelistHandle h) {
    if (item.dead) {
      return;
    }
    if (item.auto_collect && _player.pos.y <= _player.stats.poc_line) {
      item.magnet = true;
    }
    if (item.magnet && _player.alive) {
      const auto delta = _player.pos - item.pos;
      const f32 dist = ran::length(delta);
      if (dist > 0.001f) {
        item.pos += (delta / dist) * item.magnet_speed;
      }
    } else {
      item.movement.update_pos(item.pos);
    }
    item.anim.advance(item.sprite);
    ++item.age;
    if (item.pos.y > bottom + 32.f) {
      kill_item(make_entity_handle<EntityKind::Item>(h));
    }
  });
  _visual_sprites.for_each([&](VisualSprite& sprite, FreelistHandle h) {
    if (sprite.dead) {
      return;
    }
    sprite.movement.update_pos(sprite.pos);
    sprite.rot += sprite.ang_speed;
    sprite.anim.advance(sprite.sprite);
    ++sprite.age;
    if (sprite.timeout > 0) {
      const f32 t = ran::min(1.f, static_cast<f32>(sprite.age) / static_cast<f32>(sprite.timeout));
      sprite.alpha = (1.f - t) + sprite.alpha_end * t;
    }
    if (sprite.timeout > 0 && sprite.age >= sprite.timeout) {
      kill_visual_sprite(make_entity_handle<EntityKind::VisualSprite>(h));
    }
  });
  _visual_texts.for_each([&](VisualText& text, FreelistHandle h) {
    if (text.dead) {
      return;
    }
    ++text.age;
    if (text.timeout > 0 && text.age >= text.timeout) {
      kill_visual_text(make_entity_handle<EntityKind::VisualText>(h));
    }
  });

  // update collisions
  [&]() {
    if (!_player.alive) {
      return;
    }

    const auto& stats = _player.stats;
    const f32 hitbox = stats.hitbox;
    _enemy_projectiles.for_each([&](Projectile& proj, FreelistHandle) {
      if (proj.dead || proj.age < proj.spawn_delay) {
        return;
      }

      if (proj.can_graze() && !proj.grazed) {
        Vec2f32 graze = proj.graze.radius;
        if (graze.x <= 0.f) {
          graze = proj.hitbox.radius;
        }
        if (Hitbox::point_in_hitbox(
              proj.pos, _player.pos,
              {graze.x + stats.graze_radius, graze.y + stats.graze_radius})) {
          proj.grazed = true;
          ++_player.graze;
          sol::variadic_results args;
          args.push_back(sol::make_object(tasks().lua(), proj.pos));
          tasks().signal_event(_player.events().graze, args);
        }
      }

      if (proj.has_collision() && Hitbox::point_in_hitbox(proj.pos, _player.pos,
                                                          {proj.hitbox.radius.x + hitbox,
                                                           proj.hitbox.radius.y + hitbox})) {
        if (_player.alive && _player.invuln_ticks == 0 && _player.deathbomb_ticks == 0) {
          if (_player.deathbomb_window > 0) {
            _player.deathbomb_ticks = _player.deathbomb_window;
            tasks().signal_event(_player.events().hit);
          } else {
            kill_player();
          }
        }
      }
    });

    _player_shots.for_each([&](Projectile& shot, FreelistHandle shot_h) {
      if (shot.dead) {
        return;
      }
      _enemies.for_each([&](Enemy& enemy, FreelistHandle enemy_h) {
        if (enemy.dead || shot.dead) {
          return;
        }
        if (Hitbox::point_in_hitbox(enemy.pos, shot.pos,
                                    Vec2f32{enemy.hurt_hitbox + shot.hitbox.radius.x,
                                            enemy.hurt_hitbox + shot.hitbox.radius.y})) {
          enemy.hp -= shot.damage;
          if (!shot.is_indestructible()) {
            kill_player_shot(make_entity_handle<EntityKind::PlayerShot>(shot_h));
          }
          if (enemy.hp <= 0.f) {
            kill_enemy(make_entity_handle<EntityKind::Enemy>(enemy_h));
          }
        }
      });
    });

    _items.for_each([&](Item& item, FreelistHandle h) {
      if (item.dead) {
        return;
      }
      const auto delta = _player.pos - item.pos;
      const f32 pickup = stats.pickup_radius + item.hitbox;
      if (ran::length2(delta) <= pickup * pickup) {
        collect_item(make_entity_handle<EntityKind::Item>(h));
      }
    });
  }();

  // flush entities
  for (size_t i = 0; i < _pending_removals.size(); ++i) {
    const auto [handle, cleared] = _pending_removals[i];
    tasks().cancel_bound_tasks(handle);
    switch (handle.kind()) {
      case EntityKind::Enemy: {
        auto& enemy = _enemies[handle.value()];
        tasks().signal_event(enemy.killed_event());
        _enemies.remove(handle.value());
      } break;
      case EntityKind::EnemyProjectile: {
        auto& proj = _enemy_projectiles[handle.value()];
        if (cleared) {
          tasks().signal_event(proj.cleared_event());
        }
        tasks().signal_event(proj.killed_event());
        _enemy_projectiles.remove(handle.value());
      } break;
      case EntityKind::PlayerShot: {
        auto& shot = _player_shots[handle.value()];
        tasks().signal_event(shot.killed_event());
        _player_shots.remove(handle.value());
      } break;
      case EntityKind::Item: {
        auto& item = _items[handle.value()];
        tasks().signal_event(item.killed_event());
        _items.remove(handle.value());
      } break;
      case EntityKind::VisualSprite: {
        auto& sprite = _visual_sprites[handle.value()];
        tasks().signal_event(sprite.killed_event());
        _visual_sprites.remove(handle.value());
      } break;
      case EntityKind::VisualText: {
        auto& text = _visual_texts[handle.value()];
        tasks().signal_event(text.killed_event());
        _visual_texts.remove(handle.value());
      } break;
      case EntityKind::LaserLine:
        [[fallthrough]];
      case EntityKind::CurvyLaser:
        [[fallthrough]];
      case EntityKind::ParametricLaser:
        break;
    }
  }
  _pending_removals.clear();
}

namespace {

ran::Vec4f32 unpack_color(u32 rgba, f32 alpha_mult = 1.f) {
  return {
    static_cast<f32>((rgba >> 24) & 0xFF) / 255.f,
    static_cast<f32>((rgba >> 16) & 0xFF) / 255.f,
    static_cast<f32>((rgba >> 8) & 0xFF) / 255.f,
    (static_cast<f32>(rgba & 0xFF) / 255.f) * ran::clamp(alpha_mult, 0.f, 1.f),
  };
}

} // namespace

void Stage::draw() {
  _enemies.for_each([&](const Enemy& enemy) {
    if (enemy.dead) {
      return;
    }
    SpriteDrawOpts opts{};
    opts.pos = enemy.pos;
    Renderer2D::draw_sprite(DrawLayer::Enemy, enemy.anim.current_sprite(enemy.sprite), opts);
  });

  if (_player.alive) {
    const auto idle = _player.type().anims.idle;
    SpriteId sprite = SPRITE_ID_DEFAULT;
    if (idle.is_anim()) {
      const auto frames = AssetManager::get_anim(idle.as_anim()).frames();
      if (!frames.empty()) {
        sprite = frames[0];
      }
    } else {
      sprite = idle.as_sprite();
    }
    SpriteDrawOpts opts{};
    opts.pos = _player.pos;
    opts.color = unpack_color(0xFFFFFFFFu);
    Renderer2D::draw_sprite(DrawLayer::Player, sprite, opts);
  }

  const auto draw_projectile = [&](const Projectile& proj) {
    if (proj.dead) {
      return;
    }
    SpriteDrawOpts opts{};
    opts.pos = proj.pos;
    opts.scale = proj.scale;
    opts.rot = proj.rot;
    opts.color = unpack_color(proj.color);
    opts.blend = proj.blend;
    Renderer2D::draw_sprite(proj.layer(), proj.anim.current_sprite(proj.sprite), opts);
  };
  _player_shots.for_each(draw_projectile);
  _enemy_projectiles.for_each(draw_projectile);

  _items.for_each([&](const Item& item) {
    if (item.dead) {
      return;
    }
    SpriteDrawOpts opts{};
    opts.pos = item.pos;
    opts.scale = item.scale;
    opts.color = unpack_color(item.color);
    Renderer2D::draw_sprite(DrawLayer::Particle, item.anim.current_sprite(item.sprite), opts);
  });

  _visual_sprites.for_each([&](const VisualSprite& sprite) {
    if (sprite.dead || !sprite.visible) {
      return;
    }
    SpriteDrawOpts opts{};
    opts.pos = sprite.pos;
    opts.scale = sprite.scale;
    opts.rot = sprite.rot;
    opts.color = unpack_color(sprite.color, sprite.alpha);
    opts.blend = sprite.blend;
    Renderer2D::draw_sprite(sprite.layer, sprite.anim.current_sprite(sprite.sprite), opts);
  });

  _visual_texts.for_each([&](const VisualText& text) {
    if (text.dead || !text.visible) {
      return;
    }
    TextDrawOpts opts{};
    opts.pos = text.pos;
    opts.size = text.size;
    opts.align = text.align;
    opts.color = unpack_color(text.color, text.alpha);
    opts.outline_color = unpack_color(text.outline_color, text.alpha);
    opts.outline_size = text.outline_size;
    opts.scale = text.scale;
    Renderer2D::draw_text(text.layer, text.font, text.text, opts);
  });
}

EnemyHandle Stage::spawn_enemy(const EnemyType& type, const Vec2f32& pos) {
  return Enemy::spawn(_enemies, tasks(), type, pos);
}

EnemyProjectileHandle Stage::spawn_enemy_projectile(const Vec2f32& pos) {
  return Projectile::spawn_enemy(_enemy_projectiles, tasks(), pos);
}

PlayerShotHandle Stage::spawn_player_shot(const Vec2f32& pos) {
  return Projectile::spawn_player(_player_shots, tasks(), pos);
}

ItemHandle Stage::spawn_item(const ItemType& type, const Vec2f32& pos) {
  return Item::spawn(_items, tasks(), type, pos);
}

VisualSpriteHandle Stage::spawn_visual_sprite(const Vec2f32& pos) {
  return VisualSprite::spawn(_visual_sprites, tasks(), pos);
}

VisualTextHandle Stage::spawn_visual_text(const Vec2f32& pos) {
  return VisualText::spawn(_visual_texts, tasks(), pos);
}

void Stage::kill_enemy(EnemyHandle handle) {
  auto* enemy = _enemies.get(handle.value());
  if (!enemy || enemy->dead) {
    return;
  }
  enemy->dead = true;
  _pending_removals.emplace_back(handle, false);
}

void Stage::clear_enemy_projectile(EnemyProjectileHandle handle, bool to_items) {
  auto* projectile = _enemy_projectiles.get(handle.value());
  if (!projectile || projectile->dead) {
    return;
  }
  if (to_items && projectile->has_clear_bonus()) {
    const auto item_id = EntityRegistry::find_item_id(NamespacedKey::of("kawa", "cancel"));
    kawa_assert(item_id);
    spawn_item(EntityRegistry::get_item(*item_id), projectile->pos);
  }
  projectile->dead = true;
  _pending_removals.emplace_back(handle, true);
}

void Stage::kill_enemy_projectile(EnemyProjectileHandle handle) {
  auto* projectile = _enemy_projectiles.get(handle.value());
  if (!projectile || projectile->dead) {
    return;
  }
  projectile->dead = true;
  _pending_removals.emplace_back(handle, false);
}

void Stage::clear_projectiles(const Optional<Vec2f32>& pos, f32 radius, bool to_items,
                              bool force) {
  _remove_cache.clear();
  _enemy_projectiles.for_each([&](Projectile& proj, FreelistHandle h) {
    if (proj.dead || (!force && !proj.can_clear())) {
      return;
    }
    if (!pos || ran::length2(proj.pos - *pos) <= radius * radius) {
      _remove_cache.emplace_back(make_entity_handle<EntityKind::EnemyProjectile>(h));
    }
  });
  for (const auto& handle : _remove_cache) {
    clear_enemy_projectile(handle, to_items);
  }
}

void Stage::kill_player_shot(PlayerShotHandle handle) {
  auto* projectile = _player_shots.get(handle.value());
  if (!projectile || projectile->dead) {
    return;
  }
  projectile->dead = true;
  _pending_removals.emplace_back(handle, false);
}

void Stage::collect_item(ItemHandle handle) {
  auto* item = _items.get(handle.value());
  if (!item || item->dead) {
    return;
  }

  const auto& type = item->type();
  f32 value = 1.f;
  const f32 poc = _player.stats.poc_line;
  const f32 bottom = _playfield_size.y * 0.5f;
  if (_player.pos.y > poc) {
    value = ran::clamp(1.f - (_player.pos.y - poc) / std::max(1.f, bottom - poc), 0.1f, 1.f);
  }

  _script->on_item_collect(*this, handle, value);
  tasks().signal_event(item->collected_event());
  if (!type.on_collect) {
    _player.score += static_cast<u64>(100.f * value);
    _player.power = std::min(_player.power + 0.05f, 4.f);
  } else {
    // handled by ScriptContext
  }

  item->dead = true;
  _pending_removals.emplace_back(handle, false);
}

void Stage::kill_item(ItemHandle handle) {
  auto* item = _items.get(handle.value());
  if (!item || item->dead) {
    return;
  }
  item->dead = true;
  _pending_removals.emplace_back(handle, false);
}

void Stage::kill_visual_sprite(VisualSpriteHandle handle) {
  auto* sprite = _visual_sprites.get(handle.value());
  if (!sprite || sprite->dead) {
    return;
  }
  sprite->dead = true;
  _pending_removals.emplace_back(handle, false);
}

void Stage::kill_visual_text(VisualTextHandle handle) {
  auto* text = _visual_texts.get(handle.value());
  if (!text || text->dead) {
    return;
  }
  text->dead = true;
  _pending_removals.emplace_back(handle, false);
}

void Stage::signal_player_bomb() {
  tasks().signal_event(_events.player_bomb);
}

void Stage::collect_all_items() {
  _items.for_each([](Item& item) { item.magnet = true; });
}

bool Stage::entity_alive(EntityHandle handle) const noexcept {
  switch (handle.kind()) {
    case EntityKind::Enemy:
      return _enemies.has(handle.value());
    case EntityKind::EnemyProjectile:
      return _enemy_projectiles.has(handle.value());
    case EntityKind::PlayerShot:
      return _player_shots.has(handle.value());
    case EntityKind::Item:
      return _items.has(handle.value());
    case EntityKind::VisualSprite:
      return _visual_sprites.has(handle.value());
    case EntityKind::VisualText:
      return _visual_texts.has(handle.value());
    case EntityKind::LaserLine:
      [[fallthrough]];
    case EntityKind::CurvyLaser:
      [[fallthrough]];
    case EntityKind::ParametricLaser:
      return false;
  }
  return false;
}

const StageType& Stage::type() const noexcept {
  return EntityRegistry::get_stage(_type);
}

ModId Stage::mod_id() const noexcept {
  return type().key().mod_id();
}

TaskManager& Stage::tasks() const noexcept {
  return _script->tasks();
}

void Stage::toggle_pause() {
  _paused = !_paused;
  tasks().signal_event(_paused ? _events.pause : _events.resume);
}

Optional<EnemyHandle> Stage::nearest_enemy(const Vec2f32& pos, f32 max_dist) const {
  Optional<EnemyHandle> best;
  f32 best_dist = max_dist * max_dist;
  _enemies.for_each([&](const Enemy& enemy, FreelistHandle h) {
    if (enemy.dead) {
      return;
    }
    const f32 dist = ran::length2(enemy.pos - pos);
    if (dist <= best_dist) {
      best_dist = dist;
      best = make_entity_handle<EntityKind::Enemy>(h);
    }
  });
  return best;
}

Vec<EnemyHandle> Stage::enemies_in_radius(const Vec2f32& pos, f32 radius) const {
  Vec<EnemyHandle> result;
  const f32 r2 = radius * radius;
  _enemies.for_each([&](const Enemy& enemy, FreelistHandle h) {
    if (!enemy.dead && ran::length2(enemy.pos - pos) <= r2) {
      result.emplace_back(make_entity_handle<EntityKind::Enemy>(h));
    }
  });
  return result;
}

} // namespace kawa
