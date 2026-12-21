#include "stage/stage.hpp"

#include "assets/asset_manager.hpp"
#include "input/input_manager.hpp"
#include "model/entity_type.hpp"
#include "model/registry.hpp"
#include "model/stage_type.hpp"
#include "script/context.hpp"

#include <sol/sol.hpp>

namespace kawa {

namespace {

Stage::StageEvents make_events(TaskManager& tasks) {
  Stage::StageEvents evs;
  evs.input_confirm = tasks.create_event();
  evs.player_death = tasks.create_event();
  evs.player_bomb = tasks.create_event();
  evs.pause = tasks.create_event();
  evs.resume = tasks.create_event();
  return evs;
}

StageViewport viewport_from_type(const StageType& type) {
  StageViewport viewport{};
  if (type.viewport_pos) {
    viewport.pos = *type.viewport_pos;
  }
  if (type.viewport_scale) {
    viewport.scale = *type.viewport_scale;
  }
  return viewport;
}

} // namespace

Stage::Stage(ScriptContext& script, const StageType& type, const PlayerType& player_type,
             PlayerShotId player_shot, Difficulty difficulty, u64 seed) :
    _script(script), _type(type.id()), _difficulty(difficulty),
    _events(make_events(script.tasks())), _viewport(viewport_from_type(type)),
    _playfield_size(type.playfield_size), _ticks(0), _seed(seed), _paused(false),
    _finished(false) {
  kawa_assert(player_shot != PLAYER_SHOT_ID_NONE);
  kawa_assert((size_t)player_shot < player_type.shots().size());

  // TODO: keep player pos between stage transitions
  const Vec2f32 player_pos{0.f, _playfield_size.y * .35f};
  _entities.player.init(tasks(), player_type, player_shot, player_pos);
  _script->on_stage_load(*this, seed);
}

Stage::~Stage() {
  _script->on_stage_unload(*this);
}

namespace {

void kill_player(PlayerState& player, TaskManager& tasks, const Stage::StageEvents& evs,
                 const Vec2f32& playfield_size) {
  if (!player.alive) {
    return;
  }
  if (player.lives > 0) {
    --player.lives;
  }
  player.deathbomb_ticks = 0;
  player.is_bombing = false;
  player.is_shooting = false;
  tasks.signal_event(player.events().death);
  tasks.signal_event(evs.player_death);

  if (player.lives == 0) {
    player.alive = false;
    return;
  }

  player.pos = Vec2f32{0.f, playfield_size.y * .35f};
  player.invuln_ticks = 120;
  player.bombs = 3;
  tasks.signal_event(player.events().respawn);
}

void update_player(PlayerState& player, TaskManager& tasks, const InputState& input,
                   const Stage::StageEvents& evs, const Vec2f32& playfield_size) {
  if (!player.alive) {
    return;
  }

  if (player.invuln_ticks > 0) {
    --player.invuln_ticks;
  }
  if (player.deathbomb_ticks > 0) {
    --player.deathbomb_ticks;
    if (player.deathbomb_ticks == 0) {
      kill_player(player, tasks, evs, playfield_size);
      return;
    }
  }

  const auto& stats = player.stats;
  const bool focused = input.down(InputAction::Focus);
  if (focused != player.is_focused) {
    player.is_focused = focused;
    sol::variadic_results args;
    args.push_back(sol::make_object(tasks.lua(), focused));
    tasks.signal_event(player.events().focus_changed, args);
  }
  const f32 target = focused ? 1.f : 0.f;
  player.focus_delta += (target - player.focus_delta) * 0.25f;

  const f32 speed = stats.speed + (stats.focus_speed - stats.speed) * player.focus_delta;
  Vec2f32 move = input.move;
  const f32 move_len2 = ran::length2(move);
  if (move_len2 > 1.f) {
    move = move / ran::sqrt(move_len2);
  }
  player.vel = move * speed;
  player.pos += player.vel;

  const f32 half_w = playfield_size.x * 0.5f;
  const f32 half_h = playfield_size.y * 0.5f;
  player.pos.x = ran::clamp(player.pos.x, -half_w, half_w);
  player.pos.y = ran::clamp(player.pos.y, -half_h, half_h);

  player.is_shooting = input.down(InputAction::Shoot);
}

void update_entities(Stage::EntityState& ents, TaskManager& tasks, const Vec2f32& playfield_size) {
  KAWA_UNUSED(tasks);
  const f32 half_w = playfield_size.x * 0.5f;
  const f32 half_h = playfield_size.y * 0.5f;
  const f32 bottom = half_h;
  ents.enemies.for_each([&](Enemy& enemy, FreelistHandle h) {
    if (enemy.dead) {
      return;
    }
    enemy.movement.update_pos(enemy.pos);
    enemy.anim.advance(enemy.sprite);
    ++enemy.age;
    if (enemy.pos.y > bottom + 64.f) {
      ents.kill(make_entity_handle<EntityKind::Enemy>(h));
    }
  });
  ents.enemy_projectiles.for_each([&](Projectile& proj, FreelistHandle h) {
    if (proj.dead) {
      return;
    }
    proj.movement.update_pos(proj.pos);
    proj.rot += proj.ang_speed;
    proj.anim.advance(proj.sprite);
    ++proj.age;
    if (proj.timeout > 0 && proj.age >= proj.timeout) {
      ents.kill(make_entity_handle<EntityKind::EnemyProjectile>(h));
      return;
    }
    if (proj.should_auto_remove() && (ran::abs(proj.pos.x) > half_w + proj.offscreen_margin ||
                                      ran::abs(proj.pos.y) > half_h + proj.offscreen_margin)) {
      ents.kill(make_entity_handle<EntityKind::EnemyProjectile>(h));
    }
  });
  ents.player_shots.for_each([&](Projectile& proj, FreelistHandle h) {
    if (proj.dead) {
      return;
    }
    proj.movement.update_pos(proj.pos);
    proj.rot += proj.ang_speed;
    proj.anim.advance(proj.sprite);
    ++proj.age;
    if (proj.timeout > 0 && proj.age >= proj.timeout) {
      ents.kill(make_entity_handle<EntityKind::PlayerShot>(h));
      return;
    }
    if (proj.should_auto_remove() && (ran::abs(proj.pos.x) > half_w + proj.offscreen_margin ||
                                      ran::abs(proj.pos.y) > half_h + proj.offscreen_margin)) {
      ents.kill(make_entity_handle<EntityKind::PlayerShot>(h));
    }
  });
  ents.items.for_each([&](Item& item, FreelistHandle h) {
    if (item.dead) {
      return;
    }
    if (item.auto_collect && ents.player.pos.y <= ents.player.stats.poc_line) {
      item.magnet = true;
    }
    if (item.magnet && ents.player.alive) {
      const auto delta = ents.player.pos - item.pos;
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
      ents.kill(make_entity_handle<EntityKind::Item>(h));
    }
  });
  ents.visual_sprites.for_each([&](VisualSprite& sprite, FreelistHandle h) {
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
      ents.kill(make_entity_handle<EntityKind::VisualSprite>(h));
    }
  });
  ents.visual_texts.for_each([&](VisualText& text, FreelistHandle h) {
    if (text.dead) {
      return;
    }
    ++text.age;
    if (text.timeout > 0 && text.age >= text.timeout) {
      ents.kill(make_entity_handle<EntityKind::VisualText>(h));
    }
  });
}

void resolve_collisions(Stage& self, Stage::EntityState& ents, TaskManager& tasks,
                        const Stage::StageEvents& evs, const Vec2f32& playfield_size) {

  auto& player = ents.player;
  if (!player.alive) {
    return;
  }

  const auto& stats = player.stats;
  const f32 hitbox = stats.hitbox;
  ents.enemy_projectiles.for_each([&](Projectile& proj) {
    if (proj.dead || proj.age < proj.spawn_delay) {
      return;
    }

    if (proj.can_graze() && !proj.grazed) {
      Vec2f32 graze = proj.graze.radius;
      if (graze.x <= 0.f) {
        graze = proj.hitbox.radius;
      }
      if (Hitbox::point_in_hitbox(proj.pos, player.pos,
                                  {graze.x + stats.graze_radius, graze.y + stats.graze_radius})) {
        proj.grazed = true;
        ++player.graze;
        sol::variadic_results args;
        args.push_back(sol::make_object(tasks.lua(), proj.pos));
        tasks.signal_event(player.events().graze, args);
      }
    }

    if (proj.has_collision() &&
        Hitbox::point_in_hitbox(proj.pos, player.pos,
                                {proj.hitbox.radius.x + hitbox, proj.hitbox.radius.y + hitbox})) {
      if (player.alive && player.invuln_ticks == 0 && player.deathbomb_ticks == 0) {
        if (player.deathbomb_window > 0) {
          player.deathbomb_ticks = player.deathbomb_window;
          tasks.signal_event(player.events().hit);
        } else {
          kill_player(player, tasks, evs, playfield_size);
        }
      }
    }
  });

  ents.player_shots.for_each([&](Projectile& shot, FreelistHandle shot_h) {
    if (shot.dead) {
      return;
    }
    ents.enemies.for_each([&](Enemy& enemy, FreelistHandle enemy_h) {
      if (enemy.dead || shot.dead) {
        return;
      }
      if (Hitbox::point_in_hitbox(enemy.pos, shot.pos,
                                  Vec2f32{enemy.hurt_hitbox + shot.hitbox.radius.x,
                                          enemy.hurt_hitbox + shot.hitbox.radius.y})) {
        enemy.hp -= shot.damage;
        if (!shot.is_indestructible()) {
          ents.kill(make_entity_handle<EntityKind::PlayerShot>(shot_h));
        }
        if (enemy.hp <= 0.f) {
          ents.kill(make_entity_handle<EntityKind::Enemy>(enemy_h));
        }
      }
    });
  });

  ents.items.for_each([&](Item& item, FreelistHandle h) {
    if (item.dead) {
      return;
    }
    const auto delta = player.pos - item.pos;
    const f32 pickup = stats.pickup_radius + item.hitbox;
    if (ran::length2(delta) <= pickup * pickup) {
      self.collect_item(make_entity_handle<EntityKind::Item>(h));
    }
  });
}

template<typename T>
struct clearable_ent : public std::false_type {};

template<>
struct clearable_ent<Projectile> : public std::true_type {};

void flush_entities(Stage::EntityState& ents, TaskManager& tasks) {
  const auto flush_and_clear = [&tasks]<typename T>(Freelist<T>& ent_list, EntityHandle h,
                                                    [[maybe_unused]] bool cleared) {
    auto& ent = ent_list[h.value()];
    if constexpr (clearable_ent<T>::value) {
      if (cleared) {
        tasks.signal_event(ent.cleared_event());
      }
    }
    tasks.signal_event(ent.killed_event());
    ent_list.remove(h.value());
  };

  for (size_t i = 0; i < ents.pending_removals.size(); ++i) {
    const auto [handle, cleared] = ents.pending_removals[i];
    tasks.cancel_bound_tasks(handle);
    switch (handle.kind()) {
      case EntityKind::Enemy: {
        flush_and_clear(ents.enemies, handle, cleared);
      } break;
      case EntityKind::EnemyProjectile: {
        flush_and_clear(ents.enemy_projectiles, handle, cleared);
      } break;
      case EntityKind::PlayerShot: {
        flush_and_clear(ents.player_shots, handle, false);
      } break;
      case EntityKind::Item: {
        flush_and_clear(ents.items, handle, cleared);
      } break;
      case EntityKind::VisualSprite: {
        flush_and_clear(ents.visual_sprites, handle, cleared);
      } break;
      case EntityKind::VisualText: {
        flush_and_clear(ents.visual_texts, handle, cleared);
      } break;
      case EntityKind::LaserLine:
        [[fallthrough]];
      case EntityKind::CurvyLaser:
        [[fallthrough]];
      case EntityKind::ParametricLaser:
        break;
    }
  }
  ents.pending_removals.clear();
}

} // namespace

void Stage::update(const InputState& input) {
  if (_paused) {
    return;
  }

  ++_ticks;

  auto& tsks = tasks();
  update_player(_entities.player, tsks, input, _events, _playfield_size);

  _script->on_player_tick(*this, input);
  tsks.tick();

  update_entities(_entities, tsks, _playfield_size);
  resolve_collisions(*this, _entities, tsks, _events, _playfield_size);
  flush_entities(_entities, tsks);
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
  _entities.enemies.for_each([&](const Enemy& enemy) {
    if (enemy.dead) {
      return;
    }
    SpriteDrawOpts opts{};
    opts.pos = enemy.pos;
    Renderer2D::draw_sprite(DrawLayer::Enemy, enemy.anim.current_sprite(enemy.sprite), opts);
  });

  if (_entities.player.alive) {
    const auto idle = _entities.player.type().anims.idle;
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
    opts.pos = _entities.player.pos;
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
  _entities.player_shots.for_each(draw_projectile);
  _entities.enemy_projectiles.for_each(draw_projectile);

  _entities.items.for_each([&](const Item& item) {
    if (item.dead) {
      return;
    }
    SpriteDrawOpts opts{};
    opts.pos = item.pos;
    opts.scale = item.scale;
    opts.color = unpack_color(item.color);
    Renderer2D::draw_sprite(DrawLayer::Particle, item.anim.current_sprite(item.sprite), opts);
  });

  _entities.visual_sprites.for_each([&](const VisualSprite& sprite) {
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

  _entities.visual_texts.for_each([&](const VisualText& text) {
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
  return Enemy::spawn(_entities.enemies, tasks(), type, pos);
}

EnemyProjectileHandle Stage::spawn_enemy_projectile(const Vec2f32& pos) {
  return Projectile::spawn_enemy(_entities.enemy_projectiles, tasks(), pos);
}

PlayerShotHandle Stage::spawn_player_shot(const Vec2f32& pos) {
  return Projectile::spawn_player(_entities.player_shots, tasks(), pos);
}

ItemHandle Stage::spawn_item(const ItemType& type, const Vec2f32& pos) {
  return Item::spawn(_entities.items, tasks(), type, pos);
}

VisualSpriteHandle Stage::spawn_visual_sprite(const Vec2f32& pos) {
  return VisualSprite::spawn(_entities.visual_sprites, tasks(), pos);
}

VisualTextHandle Stage::spawn_visual_text(const Vec2f32& pos) {
  return VisualText::spawn(_entities.visual_texts, tasks(), pos);
}

void Stage::collect_item(ItemHandle handle) {
  auto& _player = _entities.player;
  _entities.kill(handle, false, [&](Item& item, ItemHandle h) {
    const auto& type = item.type();
    f32 value = 1.f;
    const f32 poc = _player.stats.poc_line;
    const f32 bottom = _playfield_size.y * 0.5f;
    if (_player.pos.y > poc) {
      value = ran::clamp(1.f - (_player.pos.y - poc) / ran::max(1.f, bottom - poc), 0.1f, 1.f);
    }

    _script->on_item_collect(*this, h, value);
    tasks().signal_event(item.collected_event());
    if (!type.on_collect) {
      _player.score += static_cast<u64>(100.f * value);
      _player.power = ran::min(_player.power + 0.05f, 4.f);
    } else {
      // handled by ScriptContext
    }
  });
}

void Stage::clear_enemy_projectile(EnemyProjectileHandle handle, bool to_items) {
  _entities.kill(handle, true, [&](Projectile& projectile) {
    if (to_items && projectile.has_clear_bonus()) {
      const auto item_id = EntityRegistry::find_item_id(NamespacedKey::of("kawa", "cancel"));
      kawa_assert(item_id);
      spawn_item(EntityRegistry::get_item(*item_id), projectile.pos);
    }
  });
}

void Stage::clear_projectiles(const Optional<Vec2f32>& pos, f32 radius, bool to_items,
                              bool force) {
  _entities.remove_cache.clear();
  _entities.enemy_projectiles.for_each([&](Projectile& proj, FreelistHandle h) {
    if (proj.dead || (!force && !proj.can_clear())) {
      return;
    }
    if (!pos || ran::length2(proj.pos - *pos) <= radius * radius) {
      _entities.remove_cache.emplace_back(make_entity_handle<EntityKind::EnemyProjectile>(h));
    }
  });
  for (const auto& handle : _entities.remove_cache) {
    clear_enemy_projectile(handle, to_items);
  }
}

void Stage::signal_player_bomb() {
  tasks().signal_event(_events.player_bomb);
}

void Stage::collect_all_items() {
  _entities.items.for_each([](Item& item) { item.magnet = true; });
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
  _entities.enemies.for_each([&](const Enemy& enemy, FreelistHandle h) {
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

u32 Stage::enemies_in_radius(Vec<EnemyHandle>& out, const Vec2f32& pos, f32 radius) const {
  const f32 r2 = radius * radius;
  u32 count = 0;
  _entities.enemies.for_each([&](const Enemy& enemy, FreelistHandle h) {
    if (!enemy.dead && ran::length2(enemy.pos - pos) <= r2) {
      out.emplace_back(make_entity_handle<EntityKind::Enemy>(h));
    }
  });
  return count;
}

} // namespace kawa
