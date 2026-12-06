#include "package/lang_store.hpp"

#include "util/logger.hpp"

namespace kawa {

LangStore::LangStore() : _entries(), locale{DEFAULT_LOCALE} {}

size_t LangStore::load_stream(std::istream& stream, std::string_view mod_id) {
  return LangParser::parse_file(_entries, stream, mod_id);
}

size_t LangStore::load_from_zip(ZZIP_DIR* dir, std::string_view mod_id,
                                std::string_view lang_dir) {
  kawa_assert(dir);
  kawa_assert(!lang_dir.empty());

  size_t loaded = 0;
  std::string path;
  const auto load_one = [&](std::string_view loc) {
    path.clear();
    path.append(lang_dir);
    if (path.back() != '/') {
      path.push_back('/');
    }
    path.append(loc);
    path.append(".lang");

    auto file = open_zip_file(dir, path.c_str());
    if (!file) {
      kawa_error("Lang file '{}' not found for mod '{}'", path, mod_id);
      return;
    }
    ZZipInStream stream(file->get());
    loaded += load_stream(stream, mod_id);
  };

  // load fallback first, then load the actual local for overrides
  load_one(DEFAULT_LOCALE);
  if (locale != DEFAULT_LOCALE) {
    load_one(locale);
  }
  return loaded;
}

Optional<std::string_view> LangStore::lookup(LangKeyView key) const {
  if (auto it = _entries.find(LangKey{key}); it != _entries.end()) {
    return std::string_view{it->second};
  }
  return nullopt;
}

std::string_view LangStore::translate(LangKeyView key) const {
  if (auto val = lookup(key)) {
    return *val;
  }
  return key.as_str_view();
}

} // namespace kawa
