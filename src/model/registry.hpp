#pragma once

#include "model/registry_table.hpp"
#include "script/lua_types.hpp"
#include "util/identifier.hpp"

namespace kawa {

class PlayerType;
class BossType;
class SpellcardType;
class EnemyType;
class ItemType;
class StageType;
class StoryType;

class EntityRegistry {
private:
  EntityRegistry() = default;

public:
  static constexpr size_t MAX_PLAYER_ENTRIES = 256;
  static constexpr size_t MAX_ENEMY_ENTRIES = 4096;
  static constexpr size_t MAX_ITEM_ENTRIES = 256;
  static constexpr size_t MAX_BOSS_ENTRIES = 4096;
  static constexpr size_t MAX_SPELLCARD_ENTRIES = 16384;
  static constexpr size_t MAX_STAGE_ENTRIES = 4096;
  static constexpr size_t MAX_STORY_ENTRIES = 1024;

public:
  static void initialize();
  static void destroy();
  static void clear();

public:
  static auto register_player(const NamespacedKey& key, LangKeyView name_key,
                              SpriteOrAnim idle_anim, SpriteOrAnim portrait)
    -> RegistryExpect<Ref<PlayerType>>;
  static NullPlayerId find_player_id(const NamespacedKey& key);
  static const PlayerType& get_player(PlayerId id);
  static PlayerType& get_player_mut(PlayerId id);
  static size_t player_count();

public:
  static auto register_enemy(const NamespacedKey& key, SpriteOrAnim sprite, LuaFuncRef&& task)
    -> RegistryExpect<Ref<EnemyType>>;
  static NullEnemyId find_enemy_id(const NamespacedKey& key);
  static const EnemyType& get_enemy(EnemyId id);
  static size_t enemy_count();

public:
  static auto register_item(const NamespacedKey& key, SpriteOrAnim sprite)
    -> RegistryExpect<Ref<ItemType>>;
  static NullItemId find_item_id(const NamespacedKey& key);
  static const ItemType& get_item(ItemId id);
  static ItemType& get_item_mut(ItemId id);
  static size_t item_count();

public:
  static auto register_boss(const NamespacedKey& key, LangKeyView name_key, SpriteOrAnim portrait,
                            LuaFuncRef&& setup_hook, std::string_view unit_id,
                            SpriteOrAnim unit_sprite) -> RegistryExpect<Ref<BossType>>;
  static NullBossId find_boss_id(const NamespacedKey& key);
  static const BossType& get_boss(BossId id);
  static BossType& get_boss_mut(BossId id);
  static size_t boss_count();

public:
  static auto register_spellcard(const NamespacedKey& key, const NamespacedKey& boss_key,
                                 const NamespacedKey& stage_key, LangKeyView name_key,
                                 LuaFuncRef&& task, f32 hp) -> RegistryExpect<Ref<SpellcardType>>;
  static auto register_spellcard_func(const NamespacedKey& key, const NamespacedKey& boss_key,
                                      const NamespacedKey& stage_key, LangKeyView name_key,
                                      LuaFuncRef&& task, LuaFuncRef&& hp_func)
    -> RegistryExpect<Ref<SpellcardType>>;
  static NullSpellcardId find_spellcard_id(const NamespacedKey& key);
  static const SpellcardType& get_spellcard(SpellcardId id);
  static SpellcardType& get_spellcard_mut(SpellcardId id);
  static size_t spellcard_count();

public:
  static auto register_stage(const NamespacedKey& key, LangKeyView name_key, LuaFuncRef&& timeline)
    -> RegistryExpect<Ref<StageType>>;
  static NullStageId find_stage_id(const NamespacedKey& key);
  static const StageType& get_stage(StageId id);
  static StageType& get_stage_mut(StageId id);
  static size_t stage_count();

public:
  static auto register_story(const NamespacedKey& key, LangKeyView name_key,
                             const NamespacedKey& first_stage_key)
    -> RegistryExpect<Ref<StoryType>>;
  static NullStoryId find_story_id(const NamespacedKey& key);
  static const StoryType& get_story(StoryId id);
  static StoryType& get_story_mut(StoryId id);
  static size_t story_count();
};

} // namespace kawa
