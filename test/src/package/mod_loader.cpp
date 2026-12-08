#include <catch2/catch_test_macros.hpp>

#include "assets/sprite.hpp"
#include "package/mod_loader.hpp"

#include <atomic>

using namespace kawa;

TEST_CASE("Scan and load testmod.kawa", "[package/mod_loader]") {
  ModPackageList packages;
  std::atomic<bool> ready{false};

  ModPackageList::scan_and_load(KAWA_TEST_MODS_DIR, packages, ready);
  ModPackageList::finalize_thread();

  REQUIRE(ready.load());
  REQUIRE(packages.mods.size() == 1);

  const auto& mod = packages.mods[0];
  CHECK(mod.id == ModId::of("kawa_testmod"));
  CHECK(mod.author == "Kawa Simula");
  CHECK(mod.entrypoint == "main.lua");
  CHECK(mod.name_key.as_str_view() == "kawa_testmod.meta.mod_name");
  REQUIRE(mod.desc_key.has_value());
  CHECK(mod.desc_key->as_str_view() == "kawa_testmod.meta.mod_desc");

  CHECK(packages.lang_store.translate(mod.name_key) == "Test mod");

  auto asset_it = packages.assets.find("kawa_testmod");
  REQUIRE(asset_it != packages.assets.end());
  const auto& assets = asset_it->second;
  CHECK(assets.sprites.size() == 3);
  CHECK(assets.fonts.size() == 1);
  CHECK(assets.atlases.size() == 1);
  CHECK(assets.atlases[0].sprite.size() == 11);
  CHECK(assets.anims.size() == 3);
  CHECK(assets.bgm.size() == 1);
}

TEST_CASE("Missing mods directory handling", "[package/mod_loader]") {
  ModPackageList packages;
  std::atomic<bool> ready{false};

  ModPackageList::scan_and_load("/nonexistent_kawa_mods_dir_xyz", packages, ready);
  ModPackageList::finalize_thread();

  REQUIRE(ready.load());
  CHECK(packages.mods.empty());
}
