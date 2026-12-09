cmake_minimum_required(VERSION 3.25)
include(ExternalProject)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

project(kawa_simula CXX C)

option(KAWA_BUILD_TESTS "Build tests" ON)

set(LIB_INCLUDE)
set(LIB_LINK)
set(APP_INCLUDE)
set(APP_LINK)
set(APP_SOURCES)
set(LIB_DIR "${CMAKE_CURRENT_LIST_DIR}/lib")
set(SRC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/src")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_ENABLE_EXPORTS ON)
string(APPEND CMAKE_C_FLAGS " $ENV{CFLAGS} -Wall -Wextra -Wpedantic -Wno-psabi")
set(CMAKE_C_FLAGS_DEBUG "-O0 -g2 -ggdb")
set(CMAKE_C_FLAGS_RELEASE "-O3")
string(APPEND CMAKE_CXX_FLAGS " $ENV{CXXFLAGS} -Wall -Wextra -Wpedantic -Wno-psabi -Wno-template-body")
set(CMAKE_CXX_FLAGS_DEBUG "-O0 -g2 -ggdb")
set(CMAKE_CXX_FLAGS_RELEASE "-O3")
set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

# engine sources
set(ENGINE_SOURCES
  "${SRC_DIR}/util/logger.cpp"
  "${SRC_DIR}/util/io.cpp"
  "${SRC_DIR}/util/rng.cpp"
  "${SRC_DIR}/util/identifier.cpp"
  "${SRC_DIR}/package/lang_store.cpp"
  "${SRC_DIR}/package/save_store.cpp"
  "${SRC_DIR}/package/mod_loader.cpp"
  "${SRC_DIR}/assets/asset_manager.cpp"
  "${SRC_DIR}/assets/font.cpp"
  "${SRC_DIR}/assets/sprite.cpp"
  "${SRC_DIR}/render/renderer2d.cpp"
  "${SRC_DIR}/model/boss_type.cpp"
  "${SRC_DIR}/model/entity_type.cpp"
  "${SRC_DIR}/model/player_type.cpp"
  "${SRC_DIR}/model/registry.cpp"
  "${SRC_DIR}/model/stage_type.cpp"
  "${SRC_DIR}/stage/entity_manager.cpp"
  "${SRC_DIR}/stage/player_entity.cpp"
  "${SRC_DIR}/stage/stage.cpp"
  "${SRC_DIR}/script/context.cpp"
  "${SRC_DIR}/script/boss_api.cpp"
  "${SRC_DIR}/script/enemy_api.cpp"
  "${SRC_DIR}/script/item_api.cpp"
  "${SRC_DIR}/script/laser_api.cpp"
  "${SRC_DIR}/script/player_api.cpp"
  "${SRC_DIR}/script/proj_api.cpp"
  "${SRC_DIR}/script/task_api.cpp"
  "${SRC_DIR}/script/stage_api.cpp"
  "${SRC_DIR}/script/draw_api.cpp"
)

# entrypoint & windowing sources
set(ENTRY_SOURCES
  "${SRC_DIR}/main.cpp"
  "${SRC_DIR}/game.cpp"
  "${SRC_DIR}/render/device.cpp"
  "${SRC_DIR}/render/backend/opengl/context.cpp"
)

find_package(PkgConfig REQUIRED)

# openal
pkg_search_module(OPENAL REQUIRED openal)
list(APPEND LIB_INCLUDE ${OPENAL_INCLUDE_DIRS})
list(APPEND LIB_LINK ${OPENAL_LIBRARIES})

# freetype
pkg_search_module(FREETYPE REQUIRED freetype2)
list(APPEND LIB_INCLUDE ${FREETYPE_INCLUDE_DIRS})
list(APPEND LIB_LINK ${FREETYPE_LIBRARIES})

# zzip
pkg_search_module(ZZIP REQUIRED zziplib)
list(APPEND LIB_INCLUDE ${ZZIP_INCLUDE_DIRS})
list(APPEND LIB_LINK ${ZZIP_LIBRARIES})

# luajit
pkg_search_module(LuaJIT REQUIRED luajit)
list(APPEND LIB_INCLUDE ${LuaJIT_INCLUDE_DIRS})
list(APPEND LIB_LINK ${LuaJIT_LIBRARIES})

# libfmt
add_subdirectory("${LIB_DIR}/fmt")
list(APPEND LIB_INCLUDE "${LIB_DIR}/fmt/include")
list(APPEND LIB_LINK fmt)

# ntfstl
add_subdirectory("${LIB_DIR}/ntfstl")
list(APPEND LIB_LINK ntfstl::ntfstl)

# ranmath
add_subdirectory("${LIB_DIR}/ranmath")
list(APPEND LIB_LINK ranmath::ranmath)

# sol2
set(SOL2_ENABLE_INSTALL OFF)
set(SOL2_LUA_VERSION "LuaJIT")
set(SOL2_BUILD_LUA FALSE)
set(SOL2_SYSTEM_INCLUDE OFF)
add_subdirectory("${LIB_DIR}/sol2")
list(APPEND LIB_LINK sol2::sol2)

# chimatools
add_subdirectory("${LIB_DIR}/chimatools")
list(APPEND LIB_LINK chimatools)

# dr_libs
list(APPEND LIB_INCLUDE "${LIB_DIR}/dr_libs/include")

# stb
list(APPEND LIB_INCLUDE "${LIB_DIR}/stb/include")

# engine static library
add_library(kawa_simula_lib STATIC ${ENGINE_SOURCES})
target_include_directories(kawa_simula_lib PUBLIC lib src ${LIB_INCLUDE})
set_target_properties(kawa_simula_lib PROPERTIES CXX_STANDARD 20)
target_link_libraries(kawa_simula_lib PUBLIC ${LIB_LINK})

# windowing backend
if (NINTENDO_SWITCH)
  set(WINDOW_BACKEND "SDL2" CACHE STRING "Windowing backend" FORCE)
else()
  set(WINDOW_BACKEND "GLFW" CACHE STRING "Windowing backend")
endif()
set_property(CACHE WINDOW_BACKEND PROPERTY STRINGS "GLFW" "SDL2")

# imgui
file(GLOB IMGUI_SOURCES "${LIB_DIR}/imgui/*.cpp")
list(APPEND IMGUI_SOURCES "${LIB_DIR}/imgui/backends/imgui_impl_opengl3.cpp")
list(APPEND APP_INCLUDE "${LIB_DIR}/imgui" "${LIB_DIR}/imgui/backends")

if (WINDOW_BACKEND STREQUAL "SDL2")
  pkg_search_module(SDL2 REQUIRED sdl2)
  list(APPEND APP_INCLUDE ${SDL2_INCLUDE_DIRS})
  list(APPEND APP_LINK ${SDL2_LIBRARIES})
  list(APPEND IMGUI_SOURCES "${LIB_DIR}/imgui/backends/imgui_impl_sdl2.cpp")
  list(APPEND ENTRY_SOURCES "${SRC_DIR}/render/display_sdl2.cpp")
else()
  pkg_search_module(GLFW REQUIRED glfw3)
  list(APPEND APP_INCLUDE ${GLFW_INCLUDE_DIRS})
  list(APPEND APP_LINK ${GLFW_LIBRARIES})
  list(APPEND IMGUI_SOURCES "${LIB_DIR}/imgui/backends/imgui_impl_glfw.cpp")
  list(APPEND ENTRY_SOURCES "${SRC_DIR}/render/display_glfw.cpp")
endif()
list(APPEND APP_SOURCES ${IMGUI_SOURCES})

# glad
list(APPEND APP_INCLUDE "${LIB_DIR}/glad/include")
list(APPEND APP_SOURCES "${LIB_DIR}/glad/src/glad.c")

include(KawaGenPackage)
kawa_gen_package(
  NAME "kwassets"
  SRC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/res/assets"
  OUT_DIR "${CMAKE_BINARY_DIR}"
)
kawa_gen_package(
  NAME "testmod"
  SRC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/res/packages/testmod"
  OUT_DIR "${CMAKE_BINARY_DIR}/mods"
)

add_executable(${PROJECT_NAME} ${ENTRY_SOURCES} ${APP_SOURCES})
target_include_directories(${PROJECT_NAME} PRIVATE ${APP_INCLUDE})
set_target_properties(${PROJECT_NAME} PROPERTIES CXX_STANDARD 20)
target_link_libraries(${PROJECT_NAME} PRIVATE kawa_simula_lib ${APP_LINK})
add_dependencies(${PROJECT_NAME} kwassets testmod)

if (KAWA_BUILD_TESTS)
  enable_testing()
  add_subdirectory(test)
endif()
