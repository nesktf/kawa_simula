#include <catch2/catch_test_macros.hpp>

#include "input/input_manager.hpp"
#include "model/registry.hpp"
#include "package/lang_store.hpp"
#include "package/save_store.hpp"
#include "script/context.hpp"
#include "stage/stage.hpp"

#include <sol/sol.hpp>

using namespace kawa;

namespace {

LangKey key(std::string_view id) {
  return *LangKey::resolve(ModId::of("test"), id);
}

class StageFixture {
public:
  StageFixture() : _lang(), _saves(), _script(), _errored() {
    EntityRegistry::initialize();
    const u32 loaded = _script.init(_lang, _saves, {}, _errored);
    REQUIRE(loaded == 0);

    auto lua = _script.lua();
    lua.script(R"(
      enemy_canceled = false
      binder_canceled = false
      function enemy_task(enemy)
        kawa.task_defer(function(canceled)
          enemy_canceled = canceled
        end)
        kawa.task_stall()
      end

      function timeline(stage)
        local enemy = stage:spawn_enemy("test:enemy")
        last_enemy = enemy
        kawa.spawn_task(function()
          kawa.task_defer(function(canceled)
            binder_canceled = canceled
          end)
          kawa.task_bind(enemy)
          kawa.task_stall()
        end)
      end

      function shot_task(player, stage)
        stage:spawn_shot({
          pos = { x = player.pos.x, y = player.pos.y - 8 },
          damage = 2,
        })
        kawa.task_stall()
      end

      function bomb_task(player, stage)
        kawa.task_stall()
      end
    )");

    auto enemy_task = LuaFuncRef::from_object(lua["enemy_task"]);
    REQUIRE(enemy_task);
    auto enemy = EntityRegistry::register_enemy(NamespacedKey::of("test", "enemy"),
                                                SpriteOrAnim::of_sprite(SPRITE_ID_DEFAULT),
                                                std::move(*enemy_task));
    REQUIRE(enemy);

    auto player = EntityRegistry::register_player(
      NamespacedKey::of("test", "player"), key("player.name"),
      SpriteOrAnim::of_sprite(SPRITE_ID_DEFAULT), SpriteOrAnim::of_sprite(SPRITE_ID_DEFAULT));
    REQUIRE(player);

    auto shot = LuaFuncRef::from_object(lua["shot_task"]);
    auto bomb = LuaFuncRef::from_object(lua["bomb_task"]);
    REQUIRE(shot);
    REQUIRE(bomb);
    REQUIRE((**player).add_shot("a", key("shot.name"), key("spell.name"), std::move(*shot),
                                std::move(*bomb)));

    auto timeline = LuaFuncRef::from_object(lua["timeline"]);
    REQUIRE(timeline);
    auto stage = EntityRegistry::register_stage(NamespacedKey::of("test", "stage"),
                                                key("stage.name"), std::move(*timeline));
    REQUIRE(stage);

    _stage.emplace(_script, **stage, **player, static_cast<PlayerShotId>(0), Difficulty::Normal,
                   1234);
  }

  ~StageFixture() {
    _stage.reset();
    EntityRegistry::destroy();
    _script.reset();
  }

public:
  sol::state_view lua() { return _script.lua(); }

  Stage& stage() { return *_stage; }

  ScriptContext& script() { return _script; }

private:
  LangStore _lang;
  SaveStore _saves;
  ScriptContext _script;
  Vec<ModId> _errored;
  Optional<Stage> _stage;
};

EnemyHandle first_enemy(Stage& stage) {
  const auto handle = stage.nearest_enemy({0.f, 0.f}, 1e30f);
  REQUIRE(handle.has_value());
  return *handle;
}

InputState empty_input() {
  return {};
}

} // namespace

TEST_CASE("Stage timeline spawns and updates enemies", "[stage/stage]") {
  StageFixture fixture;
  auto& stage = fixture.stage();

  REQUIRE(stage.entity_count<EntityKind::Enemy>() == 1);
  const auto handle = first_enemy(stage);
  CHECK(stage.entity_at(handle)->pos.x == 0.f);
  CHECK(stage.entity_alive(handle));

  stage.update(empty_input());
  CHECK(stage.entity_count<EntityKind::Enemy>() == 1);
}

TEST_CASE("Enemy task is canceled when the enemy dies", "[stage/stage]") {
  StageFixture fixture;
  auto& stage = fixture.stage();
  const auto handle = first_enemy(stage);

  stage.kill_entity(handle);
  stage.update(empty_input());

  CHECK(stage.entity_count<EntityKind::Enemy>() == 0);
  CHECK(fixture.lua()["enemy_canceled"].get<bool>());
  CHECK(fixture.lua()["binder_canceled"].get<bool>());

  auto alive = fixture.lua().script("return last_enemy:is_alive()");
  REQUIRE(alive.valid());
  CHECK_FALSE(alive.get<bool>());

  auto property = fixture.lua().script("return pcall(function() return last_enemy.pos.x end)");
  REQUIRE(property.valid());
  CHECK_FALSE(property.get<bool>());
}

TEST_CASE("Player shots damage and kill enemies", "[stage/stage]") {
  StageFixture fixture;
  auto& stage = fixture.stage();
  const auto enemy = first_enemy(stage);

  const auto shot_handle = stage.spawn_player_shot(stage.entity_at(enemy)->pos);
  auto* shot = stage.entity_at(shot_handle);
  REQUIRE(shot != nullptr);
  shot->hitbox.radius = {8.f, 8.f};
  shot->damage = 10.f;
  stage.update(empty_input());

  CHECK(stage.entity_count<EntityKind::Enemy>() == 0);
}

TEST_CASE("Player shooting spawns a shot task", "[stage/stage]") {
  StageFixture fixture;
  auto& stage = fixture.stage();

  InputState input{};
  input.actions[static_cast<size_t>(InputAction::Shoot)].down = true;
  stage.update(input);
  CHECK(stage.entity_count<EntityKind::PlayerShot>() == 1);

  stage.update(input);
  CHECK(stage.entity_count<EntityKind::PlayerShot>() == 1);
}

TEST_CASE("Clearing projectiles to items spawns cancel items", "[stage/stage]") {
  StageFixture fixture;
  auto& stage = fixture.stage();

  (void)stage.spawn_enemy_projectile({10.f, 20.f});
  REQUIRE(stage.entity_count<EntityKind::EnemyProjectile>() == 1);

  stage.clear_projectiles(nullopt, 0.f, true, false);
  CHECK(stage.entity_count<EntityKind::Item>() == 1);

  stage.update(empty_input());
  CHECK(stage.entity_count<EntityKind::EnemyProjectile>() == 0);
  CHECK(stage.entity_count<EntityKind::Item>() == 1);
}

TEST_CASE("Player hit starts deathbomb and then respawns", "[stage/stage]") {
  StageFixture fixture;
  auto& stage = fixture.stage();

  const auto handle = stage.spawn_enemy_projectile(stage.player().pos);
  auto* projectile = stage.entity_at(handle);
  REQUIRE(projectile != nullptr);
  projectile->hitbox.radius = {8.f, 8.f};
  stage.player().invuln_ticks = 0;

  stage.update(empty_input());
  CHECK(stage.player().deathbomb_ticks > 0);
  CHECK(stage.player().lives == 3);

  for (u32 i = 0; i < stage.player().deathbomb_window; ++i) {
    stage.update(empty_input());
  }
  CHECK(stage.player().lives == 2);
  CHECK(stage.player().alive);
}

TEST_CASE("Player bomb input starts a bomb task", "[stage/stage]") {
  StageFixture fixture;
  auto& stage = fixture.stage();

  InputState input{};
  input.actions[static_cast<size_t>(InputAction::Bomb)].down = true;
  input.actions[static_cast<size_t>(InputAction::Bomb)].just_pressed = true;
  stage.update(input);

  CHECK(stage.player().bombs == 2);
  CHECK(stage.player().is_bombing);
  CHECK(stage.player().invuln_ticks >= stage.player().bomb_duration);
}

TEST_CASE("Spawn items returns items and populates the pool", "[stage/stage]") {
  StageFixture fixture;
  auto& stage = fixture.stage();

  auto result = fixture.lua().script(R"(
    local stage = kawa.current_stage()
    return stage:spawn_items({ x = 0, y = 0 }, { ["kawa:point"] = 2 })
  )");
  REQUIRE(result.valid());
  CHECK(result.get<sol::table>().size() == 2);
  CHECK(stage.entity_count<EntityKind::Item>() == 2);
}

TEST_CASE("Laser line activates, collides, and expires", "[stage/laser]") {
  StageFixture fixture;
  auto lua = fixture.lua();
  auto& stage = fixture.stage();
  stage.player().pos = {0.f, 0.f};

  REQUIRE(lua
            .script(R"(
    stage = kawa.current_stage()
    laser_hit = stage:spawn_laser_line {
      pos = { x = -100, y = 0 },
      target = { x = 100, y = 0 },
      width = 16,
      charge_ticks = 0,
      duration_ticks = 30,
      color = kawa.color_rgb(255, 80, 120, 255),
    }
  )")
            .valid());
  CHECK(stage.entity_count<EntityKind::LaserLine>() == 1);
  stage.update(empty_input());
  auto active = lua.script("return laser_hit.collision_active");
  REQUIRE(active.valid());
  CHECK(active.get<bool>());
  CHECK(stage.player().deathbomb_ticks > 0);
}

TEST_CASE("Laser line activated event fires after charge", "[stage/laser]") {
  StageFixture fixture;
  auto lua = fixture.lua();
  auto& stage = fixture.stage();
  lua.script(R"(
    stage = kawa.current_stage()
    laser_activated = false
    laser_event = stage:spawn_laser_line {
      pos = { x = -100, y = 100 },
      target = { x = 100, y = 100 },
      width = 8,
      charge_ticks = 10,
      duration_ticks = 80,
      task = function(laser)
        kawa.task_wait_once(laser.events.activated)
        laser_activated = true
        kawa.task_stall()
      end,
    }
  )");
  for (u32 i = 0; i < 10; ++i) {
    stage.update(empty_input());
  }
  CHECK_FALSE(lua["laser_activated"].get<bool>());
  stage.update(empty_input());
  CHECK(lua["laser_activated"].get<bool>());

  for (u32 i = 0; i < 80; ++i) {
    stage.update(empty_input());
  }
  CHECK(stage.entity_count<EntityKind::LaserLine>() == 0);
  CHECK_FALSE(lua.script("return laser_event:is_alive()").get<bool>());
}

TEST_CASE("Clearing lasers spawns items and removes beams", "[stage/laser]") {
  StageFixture fixture;
  auto lua = fixture.lua();
  auto& stage = fixture.stage();
  REQUIRE(lua
            .script(R"(
    stage = kawa.current_stage()
    cleared_laser = stage:spawn_laser_line {
      pos = { x = -100, y = 200 },
      target = { x = 100, y = 200 },
      width = 8,
      charge_ticks = 0,
      duration_ticks = 60,
    }
  )")
            .valid());
  lua.script("stage:clear_lasers({})");
  CHECK(stage.entity_count<EntityKind::Item>() > 0);
  const auto items = stage.entity_count<EntityKind::Item>();
  stage.update(empty_input());
  CHECK(stage.entity_count<EntityKind::LaserLine>() == 0);
  CHECK(stage.entity_count<EntityKind::Item>() == items);
}

TEST_CASE("Laser grazing and collision flags are respected", "[stage/laser]") {
  StageFixture fixture;
  auto lua = fixture.lua();
  auto& stage = fixture.stage();
  stage.player().pos = {0.f, 0.f};
  REQUIRE(lua
            .script(R"(
    stage = kawa.current_stage()
    grazing_laser = stage:spawn_laser_line {
      pos = { x = -100, y = 20 },
      target = { x = 100, y = 20 },
      width = 4,
      charge_ticks = 0,
      duration_ticks = 30,
      flags = { no_collision = true },
    }
  )")
            .valid());
  const u64 graze = stage.player().graze;
  stage.update(empty_input());
  CHECK(stage.player().deathbomb_ticks == 0);
  CHECK(stage.player().graze == graze + 1);
}

TEST_CASE("Curvy laser activates, follows movement, and collides", "[stage/laser]") {
  StageFixture fixture;
  auto lua = fixture.lua();
  auto& stage = fixture.stage();
  stage.player().pos = {0.f, 0.f};
  REQUIRE(lua
            .script(R"(
    stage = kawa.current_stage()
    curvy_laser = stage:spawn_laser_curvy {
      pos = { x = 0, y = 0 },
      movement = kawa.ent_move_linear(0, 0),
      length_ticks = 8,
      duration_ticks = 30,
      width = 16,
    }
  )")
            .valid());
  stage.update(empty_input());
  auto active = lua.script("return curvy_laser.collision_active");
  REQUIRE(active.valid());
  CHECK(active.get<bool>());
  CHECK(stage.entity_count<EntityKind::CurvyLaser>() == 1);
  CHECK(stage.player().deathbomb_ticks > 0);
}

TEST_CASE("Parametric lasers sample native and Lua laser rules", "[stage/laser]") {
  StageFixture fixture;
  auto lua = fixture.lua();
  auto& stage = fixture.stage();
  stage.player().pos = {0.f, 0.f};
  REQUIRE(lua
            .script(R"(
    stage = kawa.current_stage()
    linear_rule = kawa.laser_rule_linear(kawa.vec2(1, 0))
    parametric_laser = stage:spawn_laser_parametric {
      pos = { x = 0, y = 0 },
      rule = linear_rule,
      timespan = 10,
      duration_ticks = 30,
      timeshift = -1,
      width = 8,
    }
    function lua_rule(t)
      return kawa.vec2(t * 2, 0)
    end
    custom_rule = kawa.laser_rule(lua_rule)
    custom_laser = stage:spawn_laser_parametric {
      pos = { x = 0, y = 200 },
      rule = custom_rule,
      timespan = 10,
      duration_ticks = 30,
      width = 8,
    }
  )")
            .valid());
  auto x = lua.script("return parametric_laser:pos_at(5).x");
  REQUIRE(x.valid());
  CHECK(x.get<f32>() == 5.f);
  auto custom_x = lua.script("return custom_laser:pos_at(5).x");
  REQUIRE(custom_x.valid());
  CHECK(custom_x.get<f32>() == 10.f);

  stage.update(empty_input());
  CHECK(stage.entity_count<EntityKind::ParametricLaser>() == 2);
  CHECK(stage.player().deathbomb_ticks > 0);
}
