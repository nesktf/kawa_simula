cmake_minimum_required(VERSION 3.25)
include(FetchContent)

project(kawa_simula_test CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_FLAGS_DEBUG "$ENV{CXXFLAGS} -Wall -Wextra -Wpedantic -O0 -g2 -ggdb -Wno-psabi")
set(CMAKE_CXX_FLAGS_RELEASE "$ENV{CXXFLAGS} -Wall -Wextra -Wpedantic -O3 -Wno-psabi")

file(GLOB_RECURSE TEST_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

find_package(Catch2 3 QUIET)
if (NOT TARGET Catch2::Catch2WithMain)
  message(STATUS "kawa_simula_test: Fetching Catch2 contents...")
  FetchContent_Declare(
    Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG v3.8.1
  )
  FetchContent_MakeAvailable(Catch2)
endif()

set(CATCH_BUILD_TESTING OFF)
enable_testing()

add_executable(${PROJECT_NAME} ${TEST_SOURCES})
target_include_directories(${PROJECT_NAME} PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/../src")
target_compile_definitions(${PROJECT_NAME} PRIVATE
  KAWA_TESTMOD_PATH="${CMAKE_BINARY_DIR}/mods/testmod.kawa"
  KAWA_TEST_MODS_DIR="${CMAKE_BINARY_DIR}/mods"
  KAWA_ASSET_DIR="${CMAKE_BINARY_DIR}"
)
set_target_properties(${PROJECT_NAME} PROPERTIES CXX_STANDARD 20)

target_link_libraries(${PROJECT_NAME} PRIVATE kawa_simula_lib Catch2::Catch2WithMain)
add_dependencies(${PROJECT_NAME} testmod)

if (DEFINED catch2_SOURCE_DIR)
  list(APPEND CMAKE_MODULE_PATH "${catch2_SOURCE_DIR}/extras")
endif()
include(CTest)
include(Catch)
catch_discover_tests(${PROJECT_NAME})
