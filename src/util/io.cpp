#include "util/io.hpp"

namespace kawa {

namespace {

template<typename Fn>
void read_key_pairs(std::istream& stream, char sep, Fn&& func) {
  std::string line;
  while (std::getline(stream, line)) {
    if (line.empty()) {
      continue;
    }
    const auto pos = line.find(sep);
    if (pos != std::string::npos) {
      const auto key = std::string_view(line).substr(0, pos);
      auto value = line.substr(pos + 1);
      if (!value.empty() && value.back() == '\r') {
        value.pop_back();
      }
      func(key, value);
    }
  }
}

} // namespace

size_t LangParser::parse_file(LangMap& map, std::istream& stream) {
  const size_t sz = map.size();
  read_key_pairs(stream, '=', [&](std::string_view key, std::string_view value) {
    map.try_emplace(std::string(key), std::string(value));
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
  if (bytes_read == 0) {
    return traits_type::eof();
  }

  setg(base, start, start + bytes_read);

  return traits_type::to_int_type(*gptr());
}

ZZipInStream::ZZipInStream(ZZIP_FILE* fp, size_t buffer_size) :
    ZZipInStreamBase(fp, buffer_size), std::istream(&_buf) {}

} // namespace kawa
