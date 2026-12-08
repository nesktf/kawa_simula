#include "util/io.hpp"

namespace kawa {

namespace {

std::string_view trim_ws(std::string_view sv) {
  while (!sv.empty() && (sv.front() == ' ' || sv.front() == '\t' || sv.front() == '\r')) {
    sv.remove_prefix(1);
  }
  while (!sv.empty() && (sv.back() == ' ' || sv.back() == '\t' || sv.back() == '\r')) {
    sv.remove_suffix(1);
  }
  return sv;
}

std::string unescape_value(std::string_view sv) {
  std::string out;
  out.reserve(sv.size());
  for (size_t i = 0; i < sv.size(); ++i) {
    if (sv[i] == '\\' && i + 1 < sv.size()) {
      const char next = sv[i + 1];
      if (next == 'n') {
        out.push_back('\n');
        ++i;
        continue;
      }
      if (next == 't') {
        out.push_back('\t');
        ++i;
        continue;
      }
      if (next == '\\') {
        out.push_back('\\');
        ++i;
        continue;
      }
    }
    out.push_back(sv[i]);
  }
  return out;
}

template<typename Fn>
void read_key_pairs(std::istream& stream, char sep, Fn&& func) {
  std::string line;
  while (std::getline(stream, line)) {
    const std::string_view trimmed = trim_ws(line);
    if (trimmed.empty() || trimmed.front() == '#') {
      continue;
    }
    const auto pos = trimmed.find(sep);
    if (pos != std::string_view::npos) {
      const auto key = trim_ws(trimmed.substr(0, pos));
      const auto val = trim_ws(trimmed.substr(pos + 1));
      if (!key.empty()) {
        func(key, unescape_value(val));
      }
    }
  }
}

} // namespace

size_t LangParser::parse_file(LangMap& map, std::istream& stream, std::string_view key_prefix) {
  if (!key_prefix.empty() && key_prefix.back() == '.') {
    key_prefix.remove_suffix(1);
  }
  const size_t sz = map.size();
  read_key_pairs(stream, '=', [&](std::string_view key, std::string value) {
    if (!key_prefix.empty()) {
      map.insert_or_assign(LangKey::of(key_prefix, key), std::move(value));
    } else if (auto parsed = LangKey::parse(key)) {
      map.insert_or_assign(std::move(*parsed), std::move(value));
    }
  });
  return map.size() - sz;
}

ZZipExpect<ZZipDir> open_zip_dir(const char* path) {
  zzip_error_t err = ZZIP_NO_ERROR;
  ZZIP_DIR* dir = zzip_dir_open(path, &err);
  if (!dir) {
    return unexpected(err != ZZIP_NO_ERROR ? err : static_cast<zzip_error_t>(ZZIP_ERROR));
  }
  return ZZipDir(dir);
}

ZZipExpect<ZZipFile> open_zip_file(ZZIP_DIR* dir, const char* path, i32 flags) {
  if (!dir) {
    return unexpected(static_cast<zzip_error_t>(ZZIP_ERROR));
  }
  ZZIP_FILE* fp = zzip_file_open(dir, path, flags);
  if (!fp) {
    const auto err = static_cast<zzip_error_t>(zzip_error(dir));
    return unexpected(err != ZZIP_NO_ERROR ? err : static_cast<zzip_error_t>(ZZIP_ERROR));
  }
  return ZZipFile(fp);
}

ZZipStreamBuf::ZZipStreamBuf(ZZIP_FILE* fp, size_t buffer_size, size_t putback_size) :
    _fp(fp), _buffer(make_unique_array<char>(buffer_size)), _buffsz(buffer_size),
    _putback(putback_size) {}

auto ZZipStreamBuf::underflow() -> int_type {
  if (gptr() < egptr()) {
    return traits_type::to_int_type(*gptr());
  }

  if (!_fp) {
    return traits_type::eof();
  }

  char* base = _buffer.data();
  char* start = base;

  if (eback() == base) {
    size_t num_putback = std::min(static_cast<size_t>(egptr() - base), _putback);
    if (num_putback > 0) {
      std::memmove(base, egptr() - num_putback, num_putback);
      start += num_putback;
    }
  }

  zzip_ssize_t bytes_read = zzip_file_read(_fp, start, _buffsz - (start - base));
  if (bytes_read <= 0) {
    return traits_type::eof();
  }

  setg(base, start, start + bytes_read);

  return traits_type::to_int_type(*gptr());
}

ZZipInStream::ZZipInStream(ZZIP_FILE* fp, size_t buffer_size) :
    ZZipInStreamBase(fp, buffer_size), std::istream(&_buf) {}

ZZipChimaLoader::ZZipChimaLoader(ZZIP_DIR* dp) : _dp(dp) {
  kawa_assert(_dp);
}

namespace {

struct ZZipChimaStream {
  ZZIP_FILE* fp;
  bool eof;
};

constexpr chima_StreamFunc CHIMA_ZIP_FUNCS{
  .read = [](void* buff, size_t sz, size_t nmemb, void* src) -> size_t {
    auto& st = *static_cast<ZZipChimaStream*>(src);
    kawa_assert(st.fp);
    if (sz == 0 || nmemb == 0) {
      return 0;
    }
    const auto n = zzip_file_read(st.fp, buff, sz * nmemb);
    if (n <= 0) {
      st.eof = true;
      return 0;
    }
    return static_cast<size_t>(n) / sz;
  },
  .seek = [](void* src, long offset, int origin) -> int {
    auto& st = *static_cast<ZZipChimaStream*>(src);
    kawa_assert(st.fp);
    int flag = SEEK_SET;
    switch (origin) {
      case CHIMA_SEEK_SET: {
        flag = SEEK_SET;
      } break;
      case CHIMA_SEEK_CUR: {
        flag = SEEK_CUR;
      } break;
      case CHIMA_SEEK_END: {
        flag = SEEK_END;
      } break;
    }
    if (zzip_seek(st.fp, offset, flag) < 0) {
      return -1;
    }
    st.eof = false;
    return 0;
  },
  .tell = [](void* src) -> long {
    auto& st = *static_cast<ZZipChimaStream*>(src);
    kawa_assert(st.fp);
    return static_cast<long>(zzip_tell(st.fp));
  },
  .eof = [](void* src) -> int {
    auto& st = *static_cast<ZZipChimaStream*>(src);
    return st.eof;
  },
};

} // namespace

chima::Expected<chima::Image>
ZZipChimaLoader::load_image_file(const char* path, chima::ImageDepth depth, u32 flags) {
  kawa_assert(path);
  auto file = open_zip_file(_dp, path);
  if (!file) {
    return {chima::unexpect, CHIMA_ERROR_IO};
  }
  ZZipChimaStream stream{file->get(), false};
  return chima::Image::load(CHIMA_ZIP_FUNCS, &stream, depth, flags);
}

} // namespace kawa
