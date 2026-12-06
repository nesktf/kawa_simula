#pragma once

#include "util/identifier.hpp"

#include <filesystem>
#include <iosfwd>
#include <mutex>
#include <unordered_map>
#include <variant>

namespace kawa {

namespace stdfs = std::filesystem;

struct SaveValue;

using SaveKey = std::variant<i64, std::string>;
using SaveTable = Vec<std::pair<SaveKey, SaveValue>>;

struct SaveValue {
  std::variant<bool, i64, f64, std::string, SaveTable> data;

  SaveValue(bool v) : data(v) {}

  SaveValue(f64 v) : data(v) {}

  SaveValue(i64 v) : data(v) {}

  SaveValue(std::string v) : data(std::move(v)) {}

  SaveValue(SaveTable v) : data(std::move(v)) {}

  bool is_bool() const noexcept { return std::holds_alternative<bool>(data); }

  bool is_integer() const noexcept { return std::holds_alternative<i64>(data); }

  bool is_float() const noexcept { return std::holds_alternative<f64>(data); }

  bool is_string() const noexcept { return std::holds_alternative<std::string>(data); }
};

using SaveMap = std::unordered_map<std::string, SaveValue>;

enum class SaveError {
  IoError,
  InvalidFormat,
  DepthExceeded,
  InvalidModId,
};

template<typename T>
using SaveExpect = Expected<T, SaveError>;

class SaveStore {
public:
  static constexpr u32 MAX_DEPTH = 32;
  using ModIdStr = InlineString<NamespacedKey::MAX_NAMESPACE_LENGTH + 1>;
  using StoreMap = std::unordered_map<ModIdStr, SaveMap, ModIdStr::Hash, ModIdStr::Equals>;

  struct LoadResult {
    ModIdStr mod_id;
    SaveMap map;
  };

public:
  static SaveExpect<void> serialize(std::ostream& str, const ModIdStr& mod_id, const SaveMap& map);
  static SaveExpect<LoadResult> deserialize(std::istream& str);

public:
  SaveStore();

public:
  void load_saves(const stdfs::path& saves_dir);
  void sync_saves(const stdfs::path& saves_dir);

public:
  void save(std::string_view mod_id, std::string_view key, const SaveValue& value);
  bool erase(std::string_view mod_id, std::string_view key);
  Optional<SaveValue> load(std::string_view mod_id, std::string_view key);

private:
  StoreMap _store;
  std::mutex _store_mtx;
};

} // namespace kawa
