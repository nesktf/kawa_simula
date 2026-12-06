#include "package/save_store.hpp"

#include "package/mod_loader.hpp"
#include "util/logger.hpp"

#include <cstring>
#include <fstream>

namespace kawa {

SaveStore::SaveStore() : _store(), _store_mtx() {}

namespace {

constexpr auto KAWASAV_MAGIC = to_array<char>({'K', 'A', 'W', 'A', 'S', 'A', 'V'});
constexpr u8 FORMAT_VERSION = 1;

enum class Tag : u8 {
  Bool = 1,
  Integer = 2,
  Float = 3,
  String = 4,
  Table = 5,
};

enum class KeyTag : u8 {
  Int = 0,
  String = 1,
};

template<typename T>
void write_pod(std::ostream& str, const T& val) {
  alignas(T) u8 data[sizeof(T)];
  std::memcpy(&data, &val, sizeof(val));
  str.write(reinterpret_cast<const char*>(data), sizeof(data));
}

void write_str(std::ostream& str, std::string_view s) {
  write_pod(str, (u32)s.size());
  str.write(s.data(), s.size());
}

bool encode_value(std::ostream& str, const SaveValue& save, u32 depth) {
  if (depth > SaveStore::MAX_DEPTH) {
    return false;
  }
  const auto visitor = [&]<typename T>(const T& value) -> bool {
    if constexpr (std::same_as<T, bool>) {
      const u8 v = value ? 1 : 0;
      write_pod(str, (u8)Tag::Bool);
      write_pod(str, v);
      return true;
    } else if constexpr (std::same_as<T, f64>) {
      write_pod(str, (u8)Tag::Float);
      write_pod(str, value);
      return true;
    } else if constexpr (std::same_as<T, i64>) {
      write_pod(str, (u8)Tag::Integer);
      write_pod(str, value);
      return true;
    } else if constexpr (std::same_as<T, std::string>) {
      write_pod(str, (u8)Tag::String);
      write_str(str, value);
      return true;
    } else if (std::same_as<T, SaveTable>) {
      write_pod(str, (u8)Tag::Table);
      write_pod(str, (u32)value.size());
      for (const auto& [k, v] : value) {
        if (std::holds_alternative<i64>(k)) {
          write_pod(str, (u8)KeyTag::Int);
          write_pod(str, std::get<i64>(k));
        } else {
          write_pod(str, (u8)KeyTag::String);
          write_pod(str, std::get<std::string>(k));
        }
        if (!encode_value(str, v, depth + 1)) {
          return false;
        }
      }
      return true;
    }
    return false;
  };
  return std::visit(visitor, save.data);
}

} // namespace

SaveExpect<void> SaveStore::serialize(std::ostream& str, const ModIdStr& mod_id,
                                      const SaveMap& map) {
  try {
    str.write(KAWASAV_MAGIC.data(), KAWASAV_MAGIC.size());
    write_pod(str, FORMAT_VERSION);
    write_str(str, mod_id.as_view());
    for (const auto& [k, v] : map) {
      write_str(str, k);
      if (!encode_value(str, v, 0)) {
        return {unexpect, SaveError::DepthExceeded};
      }
    }
    str.flush();
    return {};
  } catch (...) {
    return {unexpect, SaveError::IoError};
  }
}

SaveExpect<void> SaveStore::deserialize(std::istream& str, ModIdStr& mod_id, SaveMap& map) {
  try {
    // check magic number
    Array<char, KAWASAV_MAGIC.size()> buff{};
    str.read(buff.data(), KAWASAV_MAGIC.size());
    if (std::memcmp(buff.data(), KAWASAV_MAGIC.data(), buff.size()) != 0) {
      return {unexpect, SaveError::InvalidFormat};
    }

    // check version
    str.read(buff.data(), 1);
    if ((u8)buff[0] != FORMAT_VERSION) {
      return {unexpect, SaveError::InvalidFormat};
    }

    // load mod id string
    str.read(buff.data(), sizeof(u32));
    u32 mod_id_len;
    std::memcpy(&mod_id_len, buff.data(), sizeof(u32));
    if (mod_id_len > NamespacedKey::MAX_NAMESPACE_LENGTH) {
      return {unexpect, SaveError::InvalidModId};
    }
    Array<char, NamespacedKey::MAX_NAMESPACE_LENGTH> id_buff{};
    str.read(id_buff.data(), mod_id_len);
    std::string_view id_view{id_buff.data(), mod_id_len};
    if (!ModPackageList::validate_mod_id(id_view)) {
      return {unexpect, SaveError::InvalidModId};
    }

    mod_id = ModIdStr::from_view(id_view);
    kawa_assert(mod_id.size() == mod_id_len);
    kawa_assert(mod_id.size() <= NamespacedKey::MAX_NAMESPACE_LENGTH);

    // TODO: parse tables
    KAWA_UNUSED(map);

    return {};
  } catch (...) {
    return {unexpect, SaveError::IoError};
  }
}

void SaveStore::load_saves(const stdfs::path& saves_dir) {
  std::error_code ec;
  stdfs::create_directories(saves_dir, ec);

  std::lock_guard l{_store_mtx};
  _store.clear();
  for (const auto& file : stdfs::directory_iterator(saves_dir)) {
    if (!file.is_regular_file(ec)) {
      continue;
    }
    if (file.path().extension() != ".kawasav") {
      continue;
    }

    std::ifstream fstr(file.path(), std::ios::binary);
    if (!fstr.is_open()) {
      kawa_error("Failed to open save file '{}'", file.path().c_str());
      continue;
    }
    ModIdStr mod_id;
    SaveMap map;
    auto res = deserialize(fstr, mod_id, map);
    if (!res) {
      kawa_error("Failed to parse save file '{}' (code: {})", file.path().c_str(),
                 static_cast<u32>(res.error()));
      continue;
    }
    _store.insert_or_assign(mod_id, std::move(map));
  }
}

void SaveStore::sync_saves(const stdfs::path& saves_dir) {
  std::error_code ec;
  stdfs::create_directories(saves_dir, ec);

  std::lock_guard l{_store_mtx};
  for (const auto& [mod_id, save_map] : _store) {
    if (save_map.empty()) {
      continue; // don't save anything if we don't have any data
    }
    const auto file_path = saves_dir / mod_id.as_view() / ".kawasav";
    std::ofstream fstr(file_path, std::ios::binary);
    if (!fstr.is_open()) {
      kawa_error("Failed to open save file '{}'", file_path.c_str());
      continue;
    }
    auto res = serialize(fstr, mod_id, save_map);
    if (!res) {
      kawa_error("Failed to sync save file '{}' (code: {})", file_path.c_str(),
                 static_cast<u32>(res.error()));
    }
  }
}

void SaveStore::save(std::string_view mod_id, std::string_view key, const SaveValue& value) {
  const auto mod = ModIdStr::from_view(mod_id);
  if (mod.size() != mod_id.size()) {
    kawa_error("Invalid mod name '{}' in SaveStore", mod_id);
    return;
  }
  std::string key_str{key};

  std::lock_guard l{_store_mtx};
  _store[mod].insert_or_assign(key_str, value);
}

bool SaveStore::erase(std::string_view mod_id, std::string_view key) {
  const auto mod = ModIdStr::from_view(mod_id);
  if (mod.size() != mod_id.size()) {
    kawa_error("Invalid mod name '{}' in SaveStore", mod_id);
    return false;
  }

  std::lock_guard l{_store_mtx};
  auto& map = _store[mod];
  std::string key_str{key};
  auto it = map.find(key_str);
  if (it == map.end()) {
    return false;
  }
  map.erase(it);
  return true;
}

Optional<SaveValue> SaveStore::load(std::string_view mod_id, std::string_view key) {
  const auto mod = ModIdStr::from_view(mod_id);
  if (mod.size() != mod_id.size()) {
    kawa_error("Invalid mod name '{}' in SaveStore", mod_id);
    return nullopt;
  }

  std::lock_guard l{_store_mtx};

  auto map_it = _store.find(mod);
  if (map_it == _store.end()) {
    return nullopt;
  }

  std::string key_str{key};
  auto it = map_it->second.find(key_str);
  if (it == map_it->second.end()) {
    return nullopt;
  }
  return {in_place, it->second};
}

} // namespace kawa
