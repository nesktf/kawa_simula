#pragma once

#include "model/registry_table.hpp"
#include "script/lua_types.hpp"
#include "util/identifier.hpp"

namespace kawa {

class StageType {
private:
  struct create_t {};

public:
  static constexpr Vec2f32 DEFAULT_PLAYFIELD_SIZE{384.f, 448.f}; // 2hu standard 6:7 ratio
  using id_type = StageId;
  static constexpr id_type NULL_ID = STAGE_ID_NONE;
  using table_type = RegistryTable<StageType>;

public:
  static auto register_entry(table_type& tbl, const NamespacedKey& key, LangKeyView name_key,
                             LuaFuncRef&& timeline) -> RegistryExpect<Ref<StageType>>;

public:
  StageType(create_t, StageId id, const NamespacedKey& key, LangKeyView name_key,
            LuaFuncRef&& timeline);

  KAWA_ROF_DEFAULT_NO_COPY(StageType);

public:
  StageId id() const noexcept { return _id; }

  const NamespacedKey& key() const noexcept { return _key; }

  LangKeyView name_key() const noexcept { return _name_key; }

  const LuaFuncRef& timeline() const { return _timeline; }

public:
  StageId _id;
  NamespacedKey _key;
  LangKey _name_key;
  LuaFuncRef _timeline;

public:
  Vec2f32 playfield_size = DEFAULT_PLAYFIELD_SIZE;
  Optional<LangKey> desc_key;
  Optional<NamespacedKey> bgm_key;
  Optional<Vec2f32> viewport_pos;
  Optional<Vec2f32> viewport_scale;
  Optional<LuaFuncRef> practice_setup;
};

class StoryType {
private:
  struct create_t {};

public:
  static constexpr size_t MAX_STORY_STAGES = 8;
  using id_type = StoryId;
  static constexpr id_type NULL_ID = STORY_ID_NONE;
  using table_type = RegistryTable<StoryType>;

public:
  static auto register_entry(table_type& tbl, const NamespacedKey& key, LangKeyView name_key,
                             const NamespacedKey& first_stage_key)
    -> RegistryExpect<Ref<StoryType>>;

public:
  StoryType(create_t, StoryId id, const NamespacedKey& key, LangKeyView name_key,
            const NamespacedKey& first_stage_key);

  KAWA_ROF_DEFAULT_NO_COPY(StoryType);

public:
  bool add_stage(const NamespacedKey& key);

public:
  StoryId id() const noexcept { return _id; }

  const NamespacedKey& key() const noexcept { return _key; }

  LangKeyView name_key() const noexcept { return _name_key; }

  const NamespacedKey& first_stage() const noexcept { return _stage_keys[0]; }

  Span<const NamespacedKey> stage_keys() const noexcept {
    return {_stage_keys.data(), _stage_keys.size()};
  }

private:
  StoryId _id;
  NamespacedKey _key;
  LangKey _name_key;
  InlineVec<NamespacedKey, MAX_STORY_STAGES> _stage_keys;

public:
  Optional<LangKey> desc_key;
  Optional<NamespacedKey> extra_stage;
  Optional<NamespacedKey> phantasm_stage;
};

} // namespace kawa
