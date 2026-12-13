#include "model/player_type.hpp"

#include "util/logger.hpp"

#include <sol/sol.hpp>

namespace kawa {

PlayerType::ShotType::ShotType(std::string_view id, LangKeyView name_key,
                               LangKeyView spell_name_key, LuaFuncRef&& shot_task,
                               LuaFuncRef&& bomb_task) :
    _id(id), _name_key{name_key}, _spell_name_key{spell_name_key},
    _shot_task(std::move(shot_task)), _bomb_task(std::move(bomb_task)) {
  kawa_assert(!_id.empty());
  kawa_assert(!_shot_task.moved_from());
  kawa_assert(!_bomb_task.moved_from());
}

PlayerType::PlayerType(create_t, PlayerId id, const NamespacedKey& key, LangKeyView name_key,
                       SpriteOrAnim idle_anim, SpriteOrAnim portrait) :
    _id(id), _key(key), _name_key{name_key}, _portrait(portrait), _shots(), desc_key(),
    anims{idle_anim}, stats() {
  kawa_assert(id != NULL_ID);
}

auto PlayerType::register_entry(table_type& tbl, const NamespacedKey& key, LangKeyView name_key,
                                SpriteOrAnim idle_anim, SpriteOrAnim portrait)
  -> RegistryExpect<Ref<PlayerType>> {
  return tbl.emplace(create_t(), key, name_key, idle_anim, portrait);
}

auto PlayerType::add_shot(std::string_view id, LangKeyView name_key, LangKeyView spell_name_key,
                          LuaFuncRef&& shot_task, LuaFuncRef&& bomb_task)
  -> RegistryExpect<Ref<ShotType>> {
  kawa_assert(!shot_task.moved_from());
  kawa_assert(!bomb_task.moved_from());
  if (id.empty()) {
    return {unexpect, RegistryError::InvalidArg};
  }
  auto* ref = _shots.try_emplace_back(id, name_key, spell_name_key, std::move(shot_task),
                                      std::move(bomb_task));
  if (!ref) {
    return {unexpect, RegistryError::RegistryFull};
  }
  kawa_info("Shot type '{}' registered for player '{}'", id, _key.as_view());
  return {in_place, *ref};
}

sol::protected_function PlayerType::ShotType::shot_task() const noexcept {
  return _shot_task.func();
}

sol::protected_function PlayerType::ShotType::bomb_task() const noexcept {
  return _bomb_task.func();
}

} // namespace kawa
