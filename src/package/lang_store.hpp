#pragma once

#include "util/identifier.hpp"
#include "util/io.hpp"

#include <string>
#include <string_view>

namespace kawa {

class LangStore {
public:
  static constexpr std::string_view DEFAULT_LOCALE = "en_US";

public:
  LangStore();

public:
  size_t load_stream(std::istream& stream, std::string_view mod_id);
  size_t load_from_zip(ZZIP_DIR* dir, std::string_view mod_id, std::string_view lang_dir = "lang");
  Optional<std::string_view> lookup(LangKeyView key) const;
  std::string_view translate(LangKeyView key) const;

public:
  size_t size() const noexcept { return _entries.size(); }

  void clear() { _entries.clear(); }

private:
  LangMap _entries;

public:
  std::string locale;
};

} // namespace kawa
