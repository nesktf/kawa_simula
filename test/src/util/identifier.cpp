#include <catch2/catch_test_macros.hpp>

#include "util/identifier.hpp"

using namespace kawa;

TEST_CASE("NamespacedKey parsing and resolution", "[util/identifier]") {
  SECTION("valid keys including uppercase names") {
    auto k1 = NamespacedKey::parse("kawa_testmod:IzayoiMonospaced");
    REQUIRE(k1.has_value());
    CHECK(k1->key_namespace() == "kawa_testmod");
    CHECK(k1->key_name() == "IzayoiMonospaced");
    CHECK(k1->as_view() == "kawa_testmod:IzayoiMonospaced");

    auto k2 = NamespacedKey::parse("mod-1:fairy_idle.0");
    REQUIRE(k2.has_value());
    CHECK(k2->key_namespace() == "mod-1");
    CHECK(k2->key_name() == "fairy_idle.0");
  }

  SECTION("invalid keys are rejected") {
    CHECK_FALSE(NamespacedKey::parse("").has_value());
    CHECK_FALSE(NamespacedKey::parse("no_colon").has_value());
    CHECK_FALSE(NamespacedKey::parse(":name").has_value());
    CHECK_FALSE(NamespacedKey::parse("ns:").has_value());
    CHECK_FALSE(NamespacedKey::parse("UpperNS:name").has_value());
    CHECK_FALSE(NamespacedKey::parse("ns:bad name!").has_value());
  }

  SECTION("resolve builds validated key from namespace and name") {
    auto k1 = NamespacedKey::resolve("kawa_testmod", "marisa_p");
    REQUIRE(k1.has_value());
    CHECK(k1->as_view() == "kawa_testmod:marisa_p");

    CHECK_FALSE(NamespacedKey::resolve("", "marisa_p").has_value());
    CHECK_FALSE(NamespacedKey::resolve("kawa_testmod", "").has_value());
    CHECK_FALSE(NamespacedKey::resolve("UpperNS", "marisa_p").has_value());
  }
}

TEST_CASE("LangKey parsing, construction, and LangKeyView loading", "[util/identifier]") {
  SECTION("of and view conversion") {
    auto k = LangKey::of("kawa_testmod", "meta.mod_name");
    CHECK(k.key_namespace() == "kawa_testmod");
    CHECK(k.key_value() == "meta.mod_name");
    CHECK(k.as_str_view() == "kawa_testmod.meta.mod_name");

    LangKeyView v = k;
    CHECK(v.hash() == k.hash());
    CHECK(v.key_namespace() == "kawa_testmod");
    CHECK(v.key_value() == "meta.mod_name");

    LangKey copy{v};
    CHECK(copy == k);
    CHECK(copy.hash() == k.hash());
  }

  SECTION("parse and resolve valid and invalid lang keys") {
    auto ok = LangKey::parse("kawa_testmod.stage0.dialog1");
    REQUIRE(ok.has_value());
    CHECK(ok->key_namespace() == "kawa_testmod");
    CHECK(ok->key_value() == "stage0.dialog1");

    auto res = LangKey::resolve("kawa_testmod", "meta.mod_name");
    REQUIRE(res.has_value());
    CHECK(res->as_str_view() == "kawa_testmod.meta.mod_name");

    CHECK_FALSE(LangKey::parse("").has_value());
    CHECK_FALSE(LangKey::parse("no_dot").has_value());
    CHECK_FALSE(LangKey::parse(".missing_ns").has_value());
    CHECK_FALSE(LangKey::parse("ns.").has_value());
    CHECK_FALSE(LangKey::parse("UpperNS.key").has_value());
    CHECK_FALSE(LangKey::parse("ns.bad key!").has_value());
    CHECK_FALSE(LangKey::resolve("kawa_testmod", "").has_value());
  }
}

TEST_CASE("Mod id validation", "[util/identifier]") {
  CHECK(ModId::parse("kawa_testmod").has_value());
  CHECK(ModId::parse("mod-01").has_value());

  CHECK_FALSE(ModId::parse("").has_value());
  CHECK_FALSE(ModId::parse("UpperCase").has_value());
  CHECK_FALSE(ModId::parse("bad.id").has_value());
  CHECK_FALSE(ModId::parse("too_long_mod_identifier_exceeding_max_len").has_value());
}
