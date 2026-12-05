cmake_minimum_required(VERSION 3.25)
include(ExternalProject)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

project(kawa_simula CXX C)

set(LIB_INCLUDE)
set(LIB_LINK)
set(LIB_SOURCES)
set(LIB_DIR "${CMAKE_CURRENT_LIST_DIR}/lib")
set(SRC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/src")

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_ENABLE_EXPORTS ON)
string(APPEND CMAKE_C_FLAGS " $ENV{CFLAGS} -Wall -Wextra -Wpedantic -Wno-psabi")
set(CMAKE_C_FLAGS_DEBUG "-O0 -g2 -ggdb")
set(CMAKE_C_FLAGS_RELEASE "-O3")
string(APPEND CMAKE_CXX_FLAGS " $ENV{CXXFLAGS} -Wall -Wextra -Wpedantic -Wno-psabi -Wno-template-body")
set(CMAKE_CXX_FLAGS_DEBUG "-O0 -g2 -ggdb")
set(CMAKE_CXX_FLAGS_RELEASE "-O3")

# project sources
set(SOURCE_FILES
  "${SRC_DIR}/main.cpp"
  "${SRC_DIR}/game.cpp"
  "${SRC_DIR}/util/io.cpp"
  "${SRC_DIR}/entity/registry.cpp"
  "${SRC_DIR}/entity/player_entity.cpp"
  "${SRC_DIR}/stage/entity_manager.cpp"
  "${SRC_DIR}/stage/player_entity.cpp"
  "${SRC_DIR}/stage/stage.cpp"
  "${SRC_DIR}/script/context.cpp"
  "${SRC_DIR}/script/entity_api.cpp"
  "${SRC_DIR}/script/boss_api.cpp"
  "${SRC_DIR}/script/enemy_api.cpp"
  "${SRC_DIR}/script/item_api.cpp"
  "${SRC_DIR}/script/laser_api.cpp"
  "${SRC_DIR}/script/player_api.cpp"
  "${SRC_DIR}/script/proj_api.cpp"
)

find_package(PkgConfig REQUIRED)

# openal
pkg_search_module(OPENAL REQUIRED openal)
list(APPEND LIB_INCLUDE ${OPENAL_INCLUDE_DIRS})
list(APPEND LIB_LINK ${OPENAL_LIBRARIES})

# libfmt
add_subdirectory("${LIB_DIR}/fmt")
list(APPEND LIB_INCLUDE "${LIB_DIR}/fmt/include")
list(APPEND LIB_LINK fmt)

# luajit
find_package(PkgConfig REQUIRED)
pkg_search_module(LuaJIT REQUIRED luajit)
list(APPEND LIB_INCLUDE ${LuaJIT_INCLUDE_DIRS})
list(APPEND LIB_LINK ${LuaJIT_LIBRARIES})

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
list(APPEND LIB_INCLUDE sol2::sol2)

if (NINTENDO_SWITCH)
  set(WINDOW_BACKEND "SDL2" CACHE STRING "Windowing backend" FORCE)
else()
  set(WINDOW_BACKEND "GLFW" CACHE STRING "Windowing backend")
endif()
set_property(CACHE WINDOW_BACKEND PROPERTY STRINGS "GLFW" "SDL2")

# imgui
file(GLOB IMGUI_SOURCES "${LIB_DIR}/imgui/*.cpp")
list(APPEND IMGUI_SOURCES "${LIB_DIR}/imgui/backends/imgui_impl_opengl3.cpp")
list(APPEND LIB_INCLUDE "${LIB_DIR}/imgui" "${LIB_DIR}/imgui/backends")

if (WINDOW_BACKEND STREQUAL "SDL2")
  # sdl2
  pkg_search_module(SDL2 REQUIRED sdl2)
  list(APPEND LIB_INCLUDE ${SDL2_INCLUDE_DIRS})
  list(APPEND LIB_LINK ${SDL2_LIBRARIES})
  list(APPEND IMGUI_SOURCES "${LIB_DIR}/imgui/backends/imgui_impl_sdl2.cpp")
  list(APPEND SOURCE_FILES "${SRC_DIR}/render/display_sdl2.cpp")
else()
  # glfw
  pkg_search_module(GLFW REQUIRED glfw3)
  list(APPEND LIB_INCLUDE ${GLFW_INCLUDE_DIRS})
  list(APPEND LIB_LINK ${GLFW_LIBRARIES})
  list(APPEND IMGUI_SOURCES "${LIB_DIR}/imgui/backends/imgui_impl_glfw.cpp")
  list(APPEND SOURCE_FILES "${SRC_DIR}/render/display_glfw.cpp")
endif()
list(APPEND LIB_SOURCES ${IMGUI_SOURCES})

# glad
list(APPEND LIB_INCLUDE "${LIB_DIR}/glad/include")
list(APPEND LIB_SOURCES "${LIB_DIR}/glad/src/glad.c")

# chimatools
add_subdirectory("${LIB_DIR}/chimatools")
list(APPEND LIB_LINK chimatools)

# zzip
pkg_search_module(ZZIP REQUIRED zziplib)
list(APPEND LIB_INCLUDE ${ZZIP_INCLUDE_DIRS})
list(APPEND LIB_LINK ${ZZIP_LIBRARIES})

# openal
pkg_search_module(OPENAL REQUIRED openal)
list(APPEND LIB_INCLUDE ${OPENAL_INCLUDE_DIRS})
list(APPEND LIB_LINK ${OPENAL_LIBRARIES})

# dr_libs
list(APPEND LIB_INCLUDE "${LIB_DIR}/dr_libs/include")

# stb
list(APPEND LIB_INCLUDE "${LIB_DIR}/stb/include")

add_executable(${PROJECT_NAME} ${SOURCE_FILES} ${LIB_SOURCES})
target_include_directories(${PROJECT_NAME} PUBLIC lib src ${LIB_INCLUDE})
set_target_properties(${PROJECT_NAME} PROPERTIES CXX_STANDARD 20)
target_link_libraries(${PROJECT_NAME} ${LIB_LINK})
