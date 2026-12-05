#pragma once

#include "util/identifier.hpp"

namespace kawa {

class BGMData {
public:
  BGMData(BGMId id, const NamespacedKey& key) : _id(id), _key(key) {}

public:
  BGMId id() const noexcept { return _id; }

  const NamespacedKey& key() const noexcept { return _key; }

private:
  BGMId _id;
  NamespacedKey _key;

public:
  Optional<LangKey> title_key;
  Optional<LangKey> desc_key;
  Optional<LangKey> artist_key;
  f32 loop_start = 0.f; // in secs
  f32 loop_end = 0.f;   // in secs
  f32 volume = 1.f;
};

class SFXData {
public:
  SFXData(SFXId id, const NamespacedKey& key) : _id(id), _key(key) {}

public:
  SFXId id() const noexcept { return _id; }

  const NamespacedKey& key() const noexcept { return _key; }

private:
  SFXId _id;
  NamespacedKey _key;

public:
  u32 cooldown = 0;
  f32 volume = 1.f;
  bool loopable = false;
};

} // namespace kawa
