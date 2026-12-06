#include <catch2/catch_test_macros.hpp>

#include "package/save_store.hpp"

#include <filesystem>
#include <sstream>

using namespace kawa;

namespace stdfs = std::filesystem;

TEST_CASE("SaveStore serialize and deserialize from data stream", "[package/save]") {
  const auto mod_id = SaveStore::ModIdStr::from_view("kawa_testmod");

  SaveMap input;
  input.insert_or_assign("flag", SaveValue{true});
  input.insert_or_assign("hi_score", SaveValue{i64{999900}});
  input.insert_or_assign("volume", SaveValue{0.75});
  input.insert_or_assign("player", SaveValue{std::string("marisa")});

  SaveTable inner;
  inner.emplace_back(SaveKey{i64{1}}, SaveValue{i64{10}});
  inner.emplace_back(SaveKey{std::string("extra")}, SaveValue{true});

  SaveTable nested;
  nested.emplace_back(SaveKey{std::string("unlocks")}, SaveValue{std::move(inner)});
  nested.emplace_back(SaveKey{i64{2}}, SaveValue{std::string("stage2")});
  input.insert_or_assign("meta", SaveValue{std::move(nested)});

  std::stringstream ss(std::ios::in | std::ios::out | std::ios::binary);
  auto ser = SaveStore::serialize(ss, mod_id, input);
  REQUIRE(ser.has_value());

  auto deser = SaveStore::deserialize(ss);
  REQUIRE(deser.has_value());
  const auto& out_mod = deser->mod_id;
  const auto& output = deser->map;

  CHECK(out_mod.as_view() == "kawa_testmod");
  REQUIRE(output.size() == input.size());
  CHECK(std::get<bool>(output.at("flag").data) == true);
  CHECK(std::get<i64>(output.at("hi_score").data) == 999900);
  CHECK(std::get<f64>(output.at("volume").data) == 0.75);
  CHECK(std::get<std::string>(output.at("player").data) == "marisa");

  const auto& out_meta = std::get<SaveTable>(output.at("meta").data);
  REQUIRE(out_meta.size() == 2);
  CHECK(std::get<std::string>(out_meta[0].first) == "unlocks");
  const auto& out_inner = std::get<SaveTable>(out_meta[0].second.data);
  REQUIRE(out_inner.size() == 2);
  CHECK(std::get<i64>(out_inner[0].first) == 1);
  CHECK(std::get<i64>(out_inner[0].second.data) == 10);
  CHECK(std::get<std::string>(out_inner[1].first) == "extra");
  CHECK(std::get<bool>(out_inner[1].second.data) == true);
  CHECK(std::get<i64>(out_meta[1].first) == 2);
  CHECK(std::get<std::string>(out_meta[1].second.data) == "stage2");
}

TEST_CASE("SaveStore deserialize error handling", "[package/save]") {
  SECTION("invalid magic") {
    std::istringstream ss("YAMASAV", std::ios::binary); // save file from the evil Yama Simula
    auto res = SaveStore::deserialize(ss);
    REQUIRE_FALSE(res.has_value());
    CHECK(res.error() == SaveError::InvalidFormat);
  }

  SECTION("truncated stream") {
    std::istringstream ss("KAWASAV\x01\x04\x00\x00\x00ab", std::ios::binary);
    auto res = SaveStore::deserialize(ss);
    REQUIRE_FALSE(res.has_value());
    CHECK(res.error() == SaveError::InvalidFormat);
  }

  SECTION("depth exceeded") {
    SaveValue deep{i64{1}};
    for (u32 i = 0; i <= SaveStore::MAX_DEPTH + 1; ++i) {
      SaveTable t;
      t.emplace_back(SaveKey{i64{1}}, std::move(deep));
      deep = SaveValue{std::move(t)};
    }
    SaveMap map;
    map.insert_or_assign("deep", std::move(deep));
    std::stringstream ss(std::ios::in | std::ios::out | std::ios::binary);
    auto res = SaveStore::serialize(ss, SaveStore::ModIdStr::from_view("test_mod"), map);
    REQUIRE_FALSE(res.has_value());
    CHECK(res.error() == SaveError::DepthExceeded);
  }
}

TEST_CASE("SaveStore disk saving and loading", "[package/save]") {
  const auto tmp_dir = stdfs::temp_directory_path() / "kawa_save_store_test";
  stdfs::remove_all(tmp_dir);

  {
    SaveStore store;
    store.save("test_mod", "score", SaveValue{i64{123456}});
    store.save("test_mod", "cleared", SaveValue{true});
    store.save("test_mod", "player", SaveValue{std::string("marisa")});
    store.sync_saves(tmp_dir);
  }

  {
    SaveStore store;
    store.load_saves(tmp_dir);

    auto score = store.load("test_mod", "score");
    REQUIRE(score.has_value());
    CHECK(std::get<i64>(score->data) == 123456);

    auto cleared = store.load("test_mod", "cleared");
    REQUIRE(cleared.has_value());
    CHECK(std::get<bool>(cleared->data) == true);

    auto player = store.load("test_mod", "player");
    REQUIRE(player.has_value());
    CHECK(std::get<std::string>(player->data) == "marisa");

    CHECK(store.erase("test_mod", "score") == true);
    CHECK_FALSE(store.load("test_mod", "score").has_value());
  }

  stdfs::remove_all(tmp_dir);
}
