#pragma once

#include "util/identifier.hpp"

#include <chimatools/chimatools.hpp>
#include <zzip/zzip.h>

#include <iostream>
#include <string>
#include <unordered_map>

namespace kawa {

using LangMap = std::unordered_map<LangKey, std::string, LangKey::Hash>;

class LangParser {
public:
  static size_t parse_file(LangMap& map, std::istream& stream, std::string_view key_prefix = {});
};

template<typename T>
using ZZipExpect = Expected<T, zzip_error_t>;

struct ZZipDirClose {
  void operator()(ZZIP_DIR* dir) { zzip_closedir(dir); }
};

using ZZipDir = Unq<ZZIP_DIR, ZZipDirClose>;

struct ZZipFileClose {
  void operator()(ZZIP_FILE* fp) { zzip_file_close(fp); }
};

using ZZipFile = Unq<ZZIP_FILE, ZZipFileClose>;

ZZipExpect<ZZipDir> open_zip_dir(const char* path);
ZZipExpect<ZZipFile> open_zip_file(ZZIP_DIR* dir, const char* path, i32 flags = 0);

class ZZipStreamBuf final : public std::streambuf {
public:
  ZZipStreamBuf(ZZIP_FILE* fp, size_t buffer_size = 1024, size_t putback_size = 4);

public:
  int_type underflow() override;

private:
  ZZIP_FILE* _fp;
  UnqArray<char> _buffer;
  size_t _buffsz;
  size_t _putback;
};

class ZZipInStreamBase {
protected:
  ZZipStreamBuf _buf;

  explicit ZZipInStreamBase(ZZIP_FILE* fp, size_t buffer_size) : _buf(fp, buffer_size) {}
};

class ZZipInStream final : private ZZipInStreamBase, public std::istream {
public:
  explicit ZZipInStream(ZZIP_FILE* fp, size_t buffer_size = 1024);
};

class ZZipChimaLoader {
public:
  ZZipChimaLoader(ZZIP_DIR* dp);

public:
  chima::Expected<chima::Image> load_image_file(const char* path, chima::ImageDepth depth,
                                                u32 flags = 0);

private:
  ZZIP_DIR* _dp;
};

} // namespace kawa
