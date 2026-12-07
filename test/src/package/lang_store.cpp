#include <catch2/catch_test_macros.hpp>

#include "package/lang_store.hpp"

#include <sstream>

using namespace kawa;

TEST_CASE("LangStore prefixing, fallback, and unescaping", "[package/lang]") {
  LangStore store;
  std::istringstream ss("meta.mod_name = Test mod\n"
                        "multi.line = Hello\\nWorld\n"
                        "fmt.msg = Score: %d (%s)\n"
                        "bad_line_without_equals\n");

  const size_t n = store.load_stream(ss, ModId::of("kawa_testmod"));
  CHECK(n == 3);

  const auto k_name = LangKey::of("kawa_testmod", "meta.mod_name");
  const auto k_multi = LangKey::of("kawa_testmod", "multi.line");
  const auto k_missing = LangKey::of("kawa_testmod", "missing.key");

  CHECK(store.translate(k_name) == "Test mod");
  CHECK(store.translate(k_multi) == "Hello\nWorld");
  CHECK_FALSE(store.lookup(k_missing).has_value());
  CHECK(store.translate(k_missing) == "kawa_testmod.missing.key");
}

TEST_CASE("LangStore streams from testmod.kawa with locale override", "[package/lang]") {
  auto dir = open_zip_dir(KAWA_TESTMOD_PATH);
  REQUIRE(dir.has_value());

  LangStore store;
  store.locale = "en_US";
  const size_t loaded = store.load_from_zip(dir->get(), ModId::of("kawa_testmod"), "lang");
  CHECK(loaded > 10);

  CHECK(store.translate(LangKey::of("kawa_testmod", "meta.mod_name")) == "Test mod");
  CHECK(store.translate(LangKey::of("kawa_testmod", "boss.cirno.desc")) == "バカ");

  const auto missing = LangKey::of("kawa_testmod", "does.not.exist");
  CHECK(store.translate(missing) == missing.as_str_view());
}
