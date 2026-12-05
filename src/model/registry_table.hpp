#pragma once

#include "util/identifier.hpp"
#include "util/sparse.hpp"

#include <unordered_map>

namespace kawa {

enum class RegistryError {
  RegistryFull,
  KeyExists,
  InvalidArg,
};

template<typename U>
using RegistryExpect = Expected<U, RegistryError>;

template<typename T>
class RegistryTable {
public:
  using id_type = typename T::id_type;
  using NullId = NullInt<id_type, T::NULL_ID>;

  using KeyMap = std::unordered_map<NamespacedKey, id_type, NamespacedKey::Hash>;

public:
  explicit RegistryTable(size_t max_entries) : _entries(max_entries), _key_to_id() {}

public:
  template<typename Tag, typename... Args>
  RegistryExpect<Ref<T>> emplace(const Tag& tag, const NamespacedKey& key, Args&&... args) {
    if (_key_to_id.find(key) != _key_to_id.end()) {
      return {unexpect, RegistryError::KeyExists};
    }
    auto pos = _entries.find_spot();
    if (!pos) {
      return {unexpect, RegistryError::RegistryFull};
    }
    const auto id = static_cast<id_type>(*pos);
    auto& ref = _entries.emplace(*pos, tag, id, key, std::forward<Args>(args)...);
    _key_to_id.emplace(key, id);
    return {in_place, ref};
  }

  NullId find(const NamespacedKey& key) const {
    const auto it = _key_to_id.find(key);
    return it == _key_to_id.end() ? T::NULL_ID : it->second;
  }

  bool has(id_type id) const noexcept {
    if (id == T::NULL_ID) {
      return false;
    }
    const auto idx = static_cast<u32>(id);
    return idx < _entries.capacity() && _entries.has_entry(idx);
  }

  T& get(id_type id) {
    kawa_assert(has(id));
    return _entries[static_cast<u32>(id)];
  }

  void clear() {
    _entries.clear();
    _key_to_id.clear();
  }

public:
  size_t size() const noexcept { return _entries.size(); }

  size_t capacity() const noexcept { return _entries.capacity(); }

  Span<T> entries() noexcept { return _entries.dense(); }

  Span<const T> entries() const noexcept { return _entries.dense(); }

private:
  SparseSet<T> _entries;
  KeyMap _key_to_id;
};

} // namespace kawa
