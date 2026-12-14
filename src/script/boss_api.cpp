#include "script/context_impl.hpp"

#include "model/boss_type.hpp"
#include "model/registry.hpp"
#include "util/logger.hpp"

#include <sol/sol.hpp>

#include <string>

namespace kawa {

namespace {

constexpr Array<std::string_view, DIFF_COUNT> DIFFICULTY_NAMES = {
  "easy", "normal", "hard", "lunatic", "extra", "phantasm",
};

Optional<LuaFuncRef> parse_function(sol::object obj) {
  if (obj.get_type() != sol::type::function) {
    return nullopt;
  }
  return LuaFuncRef::from_object(obj);
}

Optional<SpriteOrAnim> parse_portrait(sol::object obj) {
  return LuaContext::parse_sprite_or_anim(obj);
}

u8 parse_difficulty_mask(sol::object obj) {
  if (obj.get_type() != sol::type::table) {
    return DIFF_MASK_MAIN;
  }
  u8 mask = DIFF_MASK_NONE;
  for (const auto& [_, value] : obj.as<sol::table>()) {
    if (value.get_type() != sol::type::string) {
      continue;
    }
    const auto name = value.as<std::string_view>();
    for (u32 i = 0; i < DIFFICULTY_NAMES.size(); ++i) {
      if (name == DIFFICULTY_NAMES[i]) {
        mask |= static_cast<u8>(1 << i);
      }
    }
  }
  return mask == DIFF_MASK_NONE ? static_cast<u8>(DIFF_MASK_MAIN) : mask;
}

Optional<NamespacedKey> resolve_ref(const NamespacedKey& id, std::string_view name) {
  return NamespacedKey::resolve(id.mod_id(), name);
}

Optional<f32> parse_hp_value(sol::object obj) {
  if (obj.get_type() == sol::type::number) {
    return static_cast<f32>(obj.as<f64>());
  }
  return nullopt;
}

} // namespace

void LuaContext::register_boss(const NamespacedKey& id, sol::table args) {
  const auto name_key = LuaContext::lang_key_or(id, args["name"]);
  auto setup = parse_function(args["setup"]);
  if (!setup) {
    kawa_error("Boss type '{}' has no setup function", id.as_view());
    return;
  }

  Optional<SpriteOrAnim> portrait;
  if (const auto parsed = parse_portrait(args["portrait"])) {
    portrait = *parsed;
  }

  const bool is_multi = args["units"].get_type() == sol::type::table;
  if (is_multi) {
    sol::table units = args["units"];
    if (units.empty() || units.size() > BossType::MAX_UNITS) {
      kawa_error("Boss type '{}' has an invalid units list", id.as_view());
      return;
    }

    const auto first = units[1];
    if (first.get_type() != sol::type::table) {
      kawa_error("Boss type '{}' has an invalid first unit", id.as_view());
      return;
    }
    sol::table first_unit = first;
    const auto first_sprite = LuaContext::parse_sprite_or_anim(first_unit["sprite"]);
    const auto first_id = first_unit.get_or("id", std::string{});
    if (!first_sprite || first_id.empty()) {
      kawa_error("Boss type '{}' first unit is missing sprite/id", id.as_view());
      return;
    }
    if (!portrait) {
      portrait = *first_sprite;
    }

    auto result = EntityRegistry::register_boss(id, name_key, *portrait, std::move(*setup),
                                                first_id, *first_sprite);
    if (!result) {
      kawa_error("Failed to register boss type '{}'", id.as_view());
      return;
    }
    auto& boss = **result;
    if (const auto desc = LuaContext::parse_lang_key(id, args["desc"])) {
      boss.desc_key = *desc;
    }
    boss.main_unit().shot_hitbox = first_unit.get_or("shot_hitbox", boss.main_unit().shot_hitbox);
    boss.main_unit().hurt_hitbox = first_unit.get_or("hurt_hitbox", boss.main_unit().hurt_hitbox);
    boss.main_unit().damage_mult = first_unit.get_or("damage_mult", boss.main_unit().damage_mult);
    boss.main_unit().bomb_mult = first_unit.get_or("bomb_mult", boss.main_unit().bomb_mult);
    boss.main_unit().active = first_unit.get_or("active", boss.main_unit().active);

    for (size_t i = 2; i <= units.size(); ++i) {
      const auto value = units[i];
      if (value.get_type() != sol::type::table) {
        kawa_error("Boss type '{}' has an invalid unit", id.as_view());
        continue;
      }
      sol::table unit = value;
      const auto sprite = LuaContext::parse_sprite_or_anim(unit["sprite"]);
      const auto unit_id = unit.get_or("id", std::string{});
      if (!sprite || unit_id.empty()) {
        kawa_error("Boss type '{}' unit is missing sprite/id", id.as_view());
        continue;
      }
      auto added = boss.add_unit(unit_id, *sprite);
      if (!added) {
        kawa_error("Boss type '{}' has too many units", id.as_view());
        break;
      }
      auto& unit_ref = **added;
      unit_ref.shot_hitbox = unit.get_or("shot_hitbox", unit_ref.shot_hitbox);
      unit_ref.hurt_hitbox = unit.get_or("hurt_hitbox", unit_ref.hurt_hitbox);
      unit_ref.damage_mult = unit.get_or("damage_mult", unit_ref.damage_mult);
      unit_ref.bomb_mult = unit.get_or("bomb_mult", unit_ref.bomb_mult);
      unit_ref.active = unit.get_or("active", unit_ref.active);
    }
    return;
  }

  const auto sprite = LuaContext::parse_sprite_or_anim(args["sprite"]);
  if (!sprite || !portrait) {
    kawa_error("Boss type '{}' requires sprite and portrait", id.as_view());
    return;
  }

  auto result =
    EntityRegistry::register_boss(id, name_key, *portrait, std::move(*setup), "main", *sprite);
  if (!result) {
    kawa_error("Failed to register boss type '{}'", id.as_view());
    return;
  }
  auto& boss = **result;
  if (const auto desc = LuaContext::parse_lang_key(id, args["desc"])) {
    boss.desc_key = *desc;
  }
  boss.main_unit().shot_hitbox = args.get_or("shot_hitbox", boss.main_unit().shot_hitbox);
  boss.main_unit().hurt_hitbox = args.get_or("hurt_hitbox", boss.main_unit().hurt_hitbox);
}

void LuaContext::register_spell(const NamespacedKey& id, sol::table args) {
  if (args["boss"].get_type() != sol::type::string ||
      args["stage"].get_type() != sol::type::string) {
    kawa_error("Spellcard type '{}' requires boss and stage", id.as_view());
    return;
  }
  const auto boss_key = resolve_ref(id, args["boss"].get<std::string>());
  const auto stage_key = resolve_ref(id, args["stage"].get<std::string>());
  if (!boss_key || !stage_key) {
    kawa_error("Spellcard type '{}' has an invalid boss or stage id", id.as_view());
    return;
  }
  if (!EntityRegistry::find_boss_id(*boss_key)) {
    kawa_error("Spellcard type '{}' references unknown boss '{}'", id.as_view(),
               boss_key->as_view());
    return;
  }
  if (!EntityRegistry::find_stage_id(*stage_key)) {
    kawa_error("Spellcard type '{}' references unknown stage '{}'", id.as_view(),
               stage_key->as_view());
    return;
  }

  auto task = parse_function(args["task"]);
  if (!task) {
    kawa_error("Spellcard type '{}' has no task function", id.as_view());
    return;
  }

  auto hp_func = parse_function(args["hp"]);
  auto hp_value = parse_hp_value(args["hp"]);
  if (!hp_func && !hp_value) {
    kawa_error("Spellcard type '{}' has no valid hp", id.as_view());
    return;
  }

  const auto& boss = EntityRegistry::get_boss(*EntityRegistry::find_boss_id(*boss_key));

  if (args["drops"].get_type() == sol::type::table) {
    sol::table drops = args["drops"];
    for (const auto& [key, _] : drops) {
      if (key.get_type() != sol::type::string) {
        continue;
      }
      const auto item_key = resolve_ref(id, key.as<std::string>());
      if (!item_key || !EntityRegistry::find_item_id(*item_key)) {
        kawa_error("Spellcard type '{}' references an invalid drop item", id.as_view());
        return;
      }
    }
  }

  const auto unit_exists = [&](std::string_view unit_id) {
    for (const auto& unit : boss.units()) {
      if (unit.id() == unit_id) {
        return true;
      }
    }
    return false;
  };

  if (args["active_units"].get_type() == sol::type::table) {
    sol::table active_units = args["active_units"];
    for (const auto& [_, value] : active_units) {
      if (value.get_type() != sol::type::string) {
        continue;
      }
      if (!unit_exists(value.as<std::string_view>())) {
        kawa_error("Spellcard type '{}' references an unknown unit", id.as_view());
        return;
      }
    }
  }

  if (args["unit_pos"].get_type() == sol::type::table) {
    sol::table unit_pos = args["unit_pos"];
    for (const auto& [key, _] : unit_pos) {
      if (key.get_type() != sol::type::string) {
        continue;
      }
      if (!unit_exists(key.as<std::string_view>())) {
        kawa_error("Spellcard type '{}' references an unknown unit", id.as_view());
        return;
      }
    }
  }

  Optional<NamespacedKey> practice_bgm;
  if (args["bgm"].get_type() == sol::type::string) {
    practice_bgm = resolve_ref(id, args["bgm"].get<std::string>());
    if (!practice_bgm) {
      kawa_error("Spellcard type '{}' has an invalid bgm key", id.as_view());
      return;
    }
  }

  const auto name_key = LuaContext::lang_key_or(id, args["name"]);
  RegistryExpect<Ref<SpellcardType>> result =
    hp_func ? EntityRegistry::register_spellcard_func(id, *boss_key, *stage_key, name_key,
                                                      std::move(*task), std::move(*hp_func))
            : EntityRegistry::register_spellcard(id, *boss_key, *stage_key, name_key,
                                                 std::move(*task), *hp_value);
  if (!result) {
    kawa_error("Failed to register spellcard type '{}'", id.as_view());
    return;
  }
  auto& spell = **result;

  if (args["name"].get_type() == sol::type::table) {
    sol::table names = args["name"];
    for (u32 i = 0; i < DIFF_COUNT; ++i) {
      if (const auto key = LuaContext::parse_lang_key(id, names[DIFFICULTY_NAMES[i]])) {
        spell.set_name_key(static_cast<Difficulty>(i), *key);
      }
    }
  }

  if (args["timeout"].valid()) {
    spell.timeout = static_cast<u32>(args.get_or("timeout", 30.f) * TICKRATE);
  }
  if (args["start_delay"].valid()) {
    spell.start_delay = args.get_or("start_delay", spell.start_delay);
  }
  if (args["end_delay"].valid()) {
    spell.end_delay = args.get_or("end_delay", spell.end_delay);
  }
  spell.damage_mult = args.get_or("damage_mult", spell.damage_mult);
  spell.bomb_mult = args.get_or("bomb_mult", spell.bomb_mult);
  spell.survival = args.get_or("survival", spell.survival);
  spell.bonus_base = args.get_or("bonus_base", spell.bonus_base);
  spell.difficulties_mask = parse_difficulty_mask(args["difficulties"]);
  spell.active_units.fill(true);
  if (args["portrait"].valid()) {
    if (auto portrait = parse_portrait(args["portrait"])) {
      spell.portrait_override = *portrait;
    }
  }

  if (args["practice"].get_type() == sol::type::boolean && !args.get_or("practice", true)) {
    // practice is disabled by default
  } else if (practice_bgm) {
    SpellcardType::PracticeOpts practice{*practice_bgm};
    spell.practice = practice;
  }

  if (args["drops"].get_type() == sol::type::table) {
    sol::table drops = args["drops"];
    for (const auto& [key, value] : drops) {
      if (key.get_type() != sol::type::string) {
        continue;
      }
      const auto item_key = resolve_ref(id, key.as<std::string>());
      if (!item_key || !EntityRegistry::find_item_id(*item_key)) {
        kawa_error("Spellcard type '{}' references an invalid drop item", id.as_view());
        continue;
      }
      spell.drops.emplace(*item_key, value.as<u32>());
    }
  }

  if (args["active_units"].get_type() == sol::type::table) {
    spell.active_units.fill(false);
    sol::table active_units = args["active_units"];
    for (const auto& [_, value] : active_units) {
      if (value.get_type() != sol::type::string) {
        continue;
      }
      const auto unit_id = value.as<std::string_view>();
      for (u32 i = 0; i < boss.units().size(); ++i) {
        if (boss.units()[i].id() == unit_id) {
          spell.active_units[i] = true;
          break;
        }
      }
    }
  }

  if (args["unit_pos"].get_type() == sol::type::table) {
    sol::table unit_pos = args["unit_pos"];
    for (const auto& [key, value] : unit_pos) {
      if (key.get_type() != sol::type::string) {
        continue;
      }
      const auto unit_id = key.as<std::string_view>();
      const auto pos = LuaContext::parse_vec2(value);
      if (!pos) {
        continue;
      }
      for (u32 i = 0; i < boss.units().size(); ++i) {
        if (boss.units()[i].id() == unit_id) {
          spell.unit_pos[i] = *pos;
          break;
        }
      }
    }
  }
}

} // namespace kawa
