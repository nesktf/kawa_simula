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
          write_str(str, std::get<std::string>(k));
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

template<typename T>
bool read_pod(std::istream& str, T& out) {
  alignas(T) u8 data[sizeof(T)];
  str.read(reinterpret_cast<char*>(data), sizeof(data));
  if (str.gcount() != static_cast<std::streamsize>(sizeof(data))) {
    return false;
  }
  std::memcpy(&out, data, sizeof(T));
  return true;
}

bool read_str(std::istream& str, std::string& out) {
  u32 len = 0;
  if (!read_pod(str, len)) {
    return false;
  }

  static constexpr u32 MAX_STR_LEN = 16 * 1024 * 1024;
  if (len > MAX_STR_LEN) {
    return false;
  }
  out.resize(len);
  if (len > 0) {
    str.read(out.data(), static_cast<std::streamsize>(len));
    if (str.gcount() != static_cast<std::streamsize>(len)) {
      return false;
    }
  }
  return true;
}

SaveExpect<SaveValue> decode_value(std::istream& str, u32 depth) {
  if (depth > SaveStore::MAX_DEPTH) {
    return {unexpect, SaveError::DepthExceeded};
  }
  u8 tag_raw = 0;
  if (!read_pod(str, tag_raw)) {
    return {unexpect, SaveError::InvalidFormat};
  }
  switch (static_cast<Tag>(tag_raw)) {
    case Tag::Bool: {
      u8 v = 0;
      if (!read_pod(str, v)) {
        return {unexpect, SaveError::InvalidFormat};
      }
      return SaveValue{v != 0};
    }
    case Tag::Integer: {
      i64 v = 0;
      if (!read_pod(str, v)) {
        return {unexpect, SaveError::InvalidFormat};
      }
      return SaveValue{v};
    }
    case Tag::Float: {
      f64 v = 0.0;
      if (!read_pod(str, v)) {
        return {unexpect, SaveError::InvalidFormat};
      }
      return SaveValue{v};
    }
    case Tag::String: {
      std::string s;
      if (!read_str(str, s)) {
        return {unexpect, SaveError::InvalidFormat};
      }
      return SaveValue{std::move(s)};
    }
    case Tag::Table: {
      u32 count = 0;
      if (!read_pod(str, count)) {
        return {unexpect, SaveError::InvalidFormat};
      }
      SaveTable table;
      table.reserve(std::min<u32>(count, 1024u));
      for (u32 i = 0; i < count; ++i) {
        u8 ktag_raw = 0;
        if (!read_pod(str, ktag_raw)) {
          return {unexpect, SaveError::InvalidFormat};
        }
        SaveKey key;
        if (static_cast<KeyTag>(ktag_raw) == KeyTag::Int) {
          i64 ik = 0;
          if (!read_pod(str, ik)) {
            return {unexpect, SaveError::InvalidFormat};
          }
          key = ik;
        } else if (static_cast<KeyTag>(ktag_raw) == KeyTag::String) {
          std::string sk;
          if (!read_str(str, sk)) {
            return {unexpect, SaveError::InvalidFormat};
          }
          key = std::move(sk);
        } else {
          return {unexpect, SaveError::InvalidFormat};
        }

        auto val = decode_value(str, depth + 1);
        if (!val) {
          return {unexpect, val.error()};
        }
        table.emplace_back(std::move(key), std::move(*val));
      }
      return SaveValue{std::move(table)};
    }
  }
  return {unexpect, SaveError::InvalidFormat};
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

auto SaveStore::deserialize(std::istream& str) -> SaveExpect<LoadResult> {
  try {
    // check magic number
    Array<char, KAWASAV_MAGIC.size()> buff{};
    str.read(buff.data(), KAWASAV_MAGIC.size());
    if (str.gcount() != static_cast<std::streamsize>(KAWASAV_MAGIC.size()) ||
        std::memcmp(buff.data(), KAWASAV_MAGIC.data(), buff.size()) != 0) {
      return {unexpect, SaveError::InvalidFormat};
    }

    // check version
    u8 version = 0;
    if (!read_pod(str, version) || version != FORMAT_VERSION) {
      return {unexpect, SaveError::InvalidFormat};
    }

    // load mod id string
    u32 mod_id_len = 0;
    if (!read_pod(str, mod_id_len)) {
      return {unexpect, SaveError::InvalidFormat};
    }
    if (mod_id_len > NamespacedKey::MAX_NAMESPACE_LENGTH) {
      return {unexpect, SaveError::InvalidModId};
    }
    Array<char, NamespacedKey::MAX_NAMESPACE_LENGTH> id_buff{};
    str.read(id_buff.data(), mod_id_len);
    if (str.gcount() != static_cast<std::streamsize>(mod_id_len)) {
      return {unexpect, SaveError::InvalidFormat};
    }
    std::string_view id_view{id_buff.data(), mod_id_len};
    if (!ModPackageList::validate_mod_id(id_view)) {
      return {unexpect, SaveError::InvalidModId};
    }

    // load the actual data
    SaveMap parsed;
    while (str.peek() != std::char_traits<char>::eof()) {
      std::string key;
      if (!read_str(str, key)) {
        return {unexpect, SaveError::InvalidFormat};
      }
      auto val = decode_value(str, 0);
      if (!val) {
        return {unexpect, val.error()};
      }
      parsed.insert_or_assign(std::move(key), std::move(*val));
    }

    SaveExpect<LoadResult> res{in_place, ModIdStr::from_view(id_view), std::move(parsed)};
    kawa_assert(res->mod_id.size() == mod_id_len);
    kawa_assert(res->mod_id.size() <= NamespacedKey::MAX_NAMESPACE_LENGTH);
    return res;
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
    auto res = deserialize(fstr);
    if (!res) {
      kawa_error("Failed to parse save file '{}' (code: {})", file.path().c_str(),
                 static_cast<u32>(res.error()));
      continue;
    }
    _store.insert_or_assign(res->mod_id, std::move(res->map));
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
    const auto file_path = saves_dir / (std::string(mod_id.as_view()) + ".kawasav");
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
