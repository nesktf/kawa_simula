#include "model/registry.hpp"

#include "model/boss_type.hpp"
#include "model/entity_type.hpp"
#include "model/player_type.hpp"
#include "model/stage_type.hpp"

#include "util/logger.hpp"

namespace kawa {

namespace {

struct Self {
  PlayerType::table_type players{EntityRegistry::MAX_PLAYER_ENTRIES};
  EnemyType::table_type enemies{EntityRegistry::MAX_ENEMY_ENTRIES};
  ItemType::table_type items{EntityRegistry::MAX_ITEM_ENTRIES};
  BossType::table_type bosses{EntityRegistry::MAX_BOSS_ENTRIES};
  SpellcardType::table_type spellcards{EntityRegistry::MAX_SPELLCARD_ENTRIES};
  StageType::table_type stages{EntityRegistry::MAX_STAGE_ENTRIES};
  StoryType::table_type stories{EntityRegistry::MAX_STORY_ENTRIES};
};

Optional<Self> self;

} // namespace

void EntityRegistry::initialize() {
  self.emplace();

  const auto add_default_item = [](std::string_view name) {
    auto entry = ItemType::register_entry(self->items, NamespacedKey::of("kawa", name),
                                          SpriteOrAnim::of_sprite(SPRITE_ID_DEFAULT));
    if (!entry) {
      kawa_panic("Failed to initialize default item");
    }
    (**entry).auto_collect = true;
    (**entry).hitbox = .6f;
  };

  // cancel/point items are used by the projectile clearing path.
  add_default_item("cancel");
  add_default_item("point");
}

void EntityRegistry::destroy() {
  if (!self) {
    return;
  }
  clear();
  self.reset();
}

void EntityRegistry::clear() {
  kawa_assert(self.has_value(), "Entity registry uninitialized");
  self->stories.clear();
  self->stages.clear();
  self->items.clear();
  self->spellcards.clear();
  self->bosses.clear();
  self->enemies.clear();
  self->players.clear();
}

auto EntityRegistry::register_player(const NamespacedKey& key, LangKeyView name_key,
                                     SpriteOrAnim idle_anim, SpriteOrAnim portrait)
  -> RegistryExpect<Ref<PlayerType>> {
  kawa_assert(self.has_value(), "Entity registry uninitialized");
  auto res = PlayerType::register_entry(self->players, key, name_key, idle_anim, portrait);
  if (res) {
    kawa_info("Player type '{}' registered", key.as_view());
  }
  return res;
}

NullPlayerId EntityRegistry::find_player_id(const NamespacedKey& key) {
  kawa_assert(self.has_value(), "Entity registry uninitialized");
  return self->players.find(key);
}

const PlayerType& EntityRegistry::get_player(PlayerId id) {
  kawa_assert(self.has_value(), "Entity registry uninitialized");
  kawa_assert(self->players.has(id));
  return self->players.get(id);
}

PlayerType& EntityRegistry::get_player_mut(PlayerId id) {
  kawa_assert(self.has_value(), "Entity registry uninitialized");
  kawa_assert(self->players.has(id));
  return self->players.get(id);
}

size_t EntityRegistry::player_count() {
  kawa_assert(self.has_value(), "Entity registry uninitialized");
  return self->players.size();
}

auto EntityRegistry::register_enemy(const NamespacedKey& key, SpriteOrAnim sprite,
                                    LuaFuncRef&& task) -> RegistryExpect<Ref<EnemyType>> {
  kawa_assert(self.has_value(), "Entity registry uninitialized");
  auto res = EnemyType::register_entry(self->enemies, key, sprite, std::move(task));
  if (res) {
    kawa_info("Enemy type '{}' registered", key.as_view());
  }
  return res;
}

NullEnemyId EntityRegistry::find_enemy_id(const NamespacedKey& key) {
  kawa_assert(self.has_value(), "Entity registry uninitialized");
  return self->enemies.find(key);
}

const EnemyType& EntityRegistry::get_enemy(EnemyId id) {
  kawa_assert(self.has_value(), "Entity registry uninitialized");
  kawa_assert(self->enemies.has(id));
  return self->enemies.get(id);
}

size_t EntityRegistry::enemy_count() {
  kawa_assert(self.has_value(), "Entity registry uninitialized");
  return self->enemies.size();
}

auto EntityRegistry::register_item(const NamespacedKey& key, SpriteOrAnim sprite)
  -> RegistryExpect<Ref<ItemType>> {
  kawa_assert(self.has_value(), "Entity registry uninitialized");
  auto res = ItemType::register_entry(self->items, key, sprite);
  if (res) {
    kawa_info("Item type '{}' registered", key.as_view());
  }
  return res;
}

NullItemId EntityRegistry::find_item_id(const NamespacedKey& key) {
  kawa_assert(self.has_value(), "Entity registry uninitialized");
  return self->items.find(key);
}

const ItemType& EntityRegistry::get_item(ItemId id) {
  kawa_assert(self.has_value(), "Entity registry uninitialized");
  kawa_assert(self->items.has(id));
  return self->items.get(id);
}

ItemType& EntityRegistry::get_item_mut(ItemId id) {
  kawa_assert(self.has_value(), "Entity registry uninitialized");
  kawa_assert(self->items.has(id));
  return self->items.get(id);
}

size_t EntityRegistry::item_count() {
  kawa_assert(self.has_value(), "Entity registry uninitialized");
  return self->items.size();
}

auto EntityRegistry::register_boss(const NamespacedKey& key, LangKeyView name_key,
                                   SpriteOrAnim portrait, LuaFuncRef&& setup_hook,
                                   std::string_view unit_id, SpriteOrAnim unit_sprite)
  -> RegistryExpect<Ref<BossType>> {
  kawa_assert(self.has_value(), "Entity registry uninitialized");
  auto res = BossType::register_entry(self->bosses, key, name_key, portrait, std::move(setup_hook),
                                      unit_id, unit_sprite);
  if (res) {
    kawa_info("Boss type '{}' registered", key.as_view());
    kawa_info("Unit '{}' added to boss type '{}'", unit_id, key.as_view());
  }
  return res;
}

NullBossId EntityRegistry::find_boss_id(const NamespacedKey& key) {
  kawa_assert(self.has_value(), "Entity registry uninitialized");
  return self->bosses.find(key);
}

const BossType& EntityRegistry::get_boss(BossId id) {
  kawa_assert(self.has_value(), "Entity registry uninitialized");
  kawa_assert(self->bosses.has(id));
  return self->bosses.get(id);
}

BossType& EntityRegistry::get_boss_mut(BossId id) {
  kawa_assert(self.has_value(), "Entity registry uninitialized");
  kawa_assert(self->bosses.has(id));
  return self->bosses.get(id);
}

size_t EntityRegistry::boss_count() {
  kawa_assert(self.has_value(), "Entity registry uninitialized");
  return self->bosses.size();
}

auto EntityRegistry::register_spellcard(const NamespacedKey& key, const NamespacedKey& boss_key,
                                        const NamespacedKey& stage_key, LangKeyView name_key,
                                        LuaFuncRef&& task, f32 hp)
  -> RegistryExpect<Ref<SpellcardType>> {
  kawa_assert(self.has_value(), "Entity registry uninitialized");

  // make sure to register all bosses and stages before spellcards.
  // the lua context should retain the table arguments and register entries
  // only after collecting all arguments for all the loaded mods.
  if (!self->bosses.find(boss_key)) {
    return {unexpect, RegistryError::InvalidArg};
  }
  if (!self->stages.find(stage_key)) {
    return {unexpect, RegistryError::InvalidArg};
  }
  hp = ran::max(hp, 1.f); // min 1 hp point

  SpellcardType::HpMap map;
  map.fill(hp);
  SpellcardType::HpData hp_data{std::in_place_type<SpellcardType::HpMap>, map};
  auto res = SpellcardType::register_entry(self->spellcards, key, boss_key, stage_key, name_key,
                                           std::move(hp_data), std::move(task));
  if (res) {
    kawa_info("Spellcard type '{}' registered", key.as_view());
  }
  return res;
}

auto EntityRegistry::register_spellcard_func(const NamespacedKey& key,
                                             const NamespacedKey& boss_key,
                                             const NamespacedKey& stage_key, LangKeyView name_key,
                                             LuaFuncRef&& task, LuaFuncRef&& hp_func)
  -> RegistryExpect<Ref<SpellcardType>> {
  kawa_assert(self.has_value(), "Entity registry uninitialized");
  kawa_assert(!hp_func.moved_from());

  // make sure to register all bosses and stages before spellcards
  // the lua context should retain the table arguments and register entries
  // only after collecting all arguments for all the loaded mods
  if (!self->bosses.find(boss_key)) {
    return {unexpect, RegistryError::InvalidArg};
  }
  if (!self->stages.find(stage_key)) {
    return {unexpect, RegistryError::InvalidArg};
  }
  SpellcardType::HpData hp_data{std::in_place_type<LuaFuncRef>, std::move(hp_func)};
  auto res = SpellcardType::register_entry(self->spellcards, key, boss_key, stage_key, name_key,
                                           std::move(hp_data), std::move(task));
  if (res) {
    kawa_info("Spellcard type '{}' registered", key.as_view());
  }
  return res;
}

NullSpellcardId EntityRegistry::find_spellcard_id(const NamespacedKey& key) {
  kawa_assert(self.has_value(), "Entity registry uninitialized");
  return self->spellcards.find(key);
}

const SpellcardType& EntityRegistry::get_spellcard(SpellcardId id) {
  kawa_assert(self.has_value(), "Entity registry uninitialized");
  return self->spellcards.get(id);
}

SpellcardType& EntityRegistry::get_spellcard_mut(SpellcardId id) {
  kawa_assert(self.has_value(), "Entity registry uninitialized");
  return self->spellcards.get(id);
}

size_t EntityRegistry::spellcard_count() {
  kawa_assert(self.has_value(), "Entity registry uninitialized");
  return self->spellcards.size();
}

auto EntityRegistry::register_stage(const NamespacedKey& key, LangKeyView name_key,
                                    LuaFuncRef&& timeline) -> RegistryExpect<Ref<StageType>> {
  kawa_assert(self.has_value(), "Entity registry uninitialized");
  auto res = StageType::register_entry(self->stages, key, name_key, std::move(timeline));
  if (res) {
    kawa_info("Stage type '{}' registered", key.as_view());
  }
  return res;
}

NullStageId EntityRegistry::find_stage_id(const NamespacedKey& key) {
  kawa_assert(self.has_value(), "Entity registry uninitialized");
  return self->stages.find(key);
}

const StageType& EntityRegistry::get_stage(StageId id) {
  kawa_assert(self.has_value(), "Entity registry uninitialized");
  return self->stages.get(id);
}

StageType& EntityRegistry::get_stage_mut(StageId id) {
  kawa_assert(self.has_value(), "Entity registry uninitialized");
  return self->stages.get(id);
}

size_t EntityRegistry::stage_count() {
  kawa_assert(self.has_value(), "Entity registry uninitialized");
  return self->stages.size();
}

auto EntityRegistry::register_story(const NamespacedKey& key, LangKeyView name_key,
                                    const NamespacedKey& first_stage_key)
  -> RegistryExpect<Ref<StoryType>> {
  kawa_assert(self.has_value(), "Entity registry uninitialized");

  if (!self->stages.find(first_stage_key)) {
    return {unexpect, RegistryError::InvalidArg};
  }

  auto res = StoryType::register_entry(self->stories, key, name_key, first_stage_key);
  if (res) {
    kawa_info("Story type '{}' registered", key.as_view());
  }
  return res;
}

NullStoryId EntityRegistry::find_story_id(const NamespacedKey& key) {
  kawa_assert(self.has_value(), "Entity registry uninitialized");
  return self->stories.find(key);
}

const StoryType& EntityRegistry::get_story(StoryId id) {
  kawa_assert(self.has_value(), "Entity registry uninitialized");
  return self->stories.get(id);
}

StoryType& EntityRegistry::get_story_mut(StoryId id) {
  kawa_assert(self.has_value(), "Entity registry uninitialized");
  return self->stories.get(id);
}

size_t EntityRegistry::story_count() {
  kawa_assert(self.has_value(), "Entity registry uninitialized");
  return self->stories.size();
}

} // namespace kawa
