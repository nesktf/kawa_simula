#include "model/boss_type.hpp"

#include "util/logger.hpp"

namespace kawa {

BossType::BossUnit::BossUnit(std::string_view id, SpriteOrAnim sprite_) :
    _id{id}, sprite(sprite_) {
  kawa_assert(!_id.empty());
}

BossType::BossType(create_t, BossId id, const NamespacedKey& key, LangKeyView name_key,
                   SpriteOrAnim portrait, LuaFuncRef&& setup_hook, std::string_view unit_id,
                   SpriteOrAnim unit_sprite) :
    _id(id), _key(key), _name_key{name_key}, _portrait(portrait),
    _setup_hook(std::move(setup_hook)) {
  kawa_assert(_id != NULL_ID);
  kawa_assert(!_setup_hook.moved_from());
  _units.emplace_back(unit_id, unit_sprite);
}

auto BossType::register_entry(table_type& tbl, const NamespacedKey& key, LangKeyView name_key,
                              SpriteOrAnim portrait, LuaFuncRef&& setup_hook,
                              std::string_view unit_id, SpriteOrAnim unit_sprite)
  -> RegistryExpect<Ref<BossType>> {
  kawa_assert(!setup_hook.moved_from());
  if (unit_id.empty()) {
    return {unexpect, RegistryError::InvalidArg};
  }
  return tbl.emplace(create_t(), key, name_key, portrait, std::move(setup_hook), unit_id,
                     unit_sprite);
}

auto BossType::add_unit(std::string_view id, SpriteOrAnim sprite)
  -> RegistryExpect<Ref<BossUnit>> {
  if (id.empty()) {
    return {unexpect, RegistryError::InvalidArg};
  }
  auto* ref = _units.try_emplace_back(id, sprite);
  if (!ref) {
    return {unexpect, RegistryError::RegistryFull};
  }
  kawa_info("Unit '{}' added to Boss type '{}'", id, _key.as_view());
  return {in_place, *ref};
}

SpellcardType::SpellcardType(create_t, SpellcardId id, const NamespacedKey& key,
                             const NamespacedKey& boss_key, const NamespacedKey& stage_key,
                             LangKeyView name_key, HpData&& hp, LuaFuncRef&& task) :
    _id(id), _key(key), _boss_key(boss_key), _stage_key(stage_key),
    _name_keys{
      LangKey{name_key}, LangKey{name_key}, LangKey{name_key},
      LangKey{name_key}, LangKey{name_key}, LangKey{name_key},
    },
    _hp(std::move(hp)), _task(std::move(task)) {
  kawa_assert(!_task.moved_from());
  active_units.fill(true);
  unit_pos.fill(Vec2f32{0.f, 0.f});
}

auto SpellcardType::register_entry(table_type& tbl, const NamespacedKey& key,
                                   const NamespacedKey& boss_key, const NamespacedKey& stage_key,
                                   LangKeyView name_key, HpData&& hp, LuaFuncRef&& task)
  -> RegistryExpect<Ref<SpellcardType>> {
  kawa_assert(!task.moved_from());
  return tbl.emplace(create_t(), key, boss_key, stage_key, name_key, std::move(hp),
                     std::move(task));
}

void SpellcardType::set_name_key(Difficulty diff, LangKeyView name_key) {
  const auto idx = static_cast<u32>(diff);
  kawa_assert(idx < _name_keys.size());
  _name_keys[idx] = LangKey{name_key};
}

} // namespace kawa
