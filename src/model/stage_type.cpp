#include "model/stage_type.hpp"

#include "model/registry.hpp"

#include <sol/sol.hpp>

namespace kawa {

StageType::StageType(create_t, StageId id, const NamespacedKey& key, LangKeyView name_key,
                     LuaFuncRef&& timeline) :
    _id(id), _key(key), _name_key{name_key}, _timeline(std::move(timeline)) {
  kawa_assert(_id != NULL_ID);
  kawa_assert(!_timeline.moved_from());
}

auto StageType::register_entry(table_type& tbl, const NamespacedKey& key, LangKeyView name_key,
                               LuaFuncRef&& timeline) -> RegistryExpect<Ref<StageType>> {
  return tbl.emplace(create_t(), key, name_key, std::move(timeline));
}

StoryType::StoryType(create_t, StoryId id, const NamespacedKey& key, LangKeyView name_key,
                     const NamespacedKey& first_stage_key) :
    _id(id), _key(key), _name_key{name_key} {
  _stage_keys.push_back(first_stage_key);
}

auto StoryType::register_entry(table_type& tbl, const NamespacedKey& key, LangKeyView name_key,
                               const NamespacedKey& first_stage_key)
  -> RegistryExpect<Ref<StoryType>> {
  return tbl.emplace(create_t(), key, name_key, first_stage_key);
}

bool StoryType::add_stage(const NamespacedKey& key) {
  if (!EntityRegistry::find_stage_id(key)) {
    return false;
  }
  return _stage_keys.try_push_back(key) != nullptr;
}

sol::protected_function StageType::timeline() const {
  return _timeline.func();
}

} // namespace kawa
