# Written with the help of Claude (Anthropic's AI assistant). See README.md, "AI assistance".
# Builds:  cau_core (library: the game core), cau (the terminal game), cau_tests (native tests).
#   cmake -S cpp -B cpp/build && cmake --build cpp/build && ./cpp/build/cau_tests
# Visual Studio: File > Open > Folder... on cpp/, then pick "cau.exe" as the startup item.
cmake_minimum_required(VERSION 3.16)
project(cau_semester_survivor CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
if(MSVC)
  add_compile_options(/W4 /utf-8)
else()
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# The game core: rules, campus map and the arena fight. No graphics, no platform code.
# The browser version compiles the same files to WebAssembly (tools/build-wasm.sh).
add_library(cau_core STATIC
  core/json.cpp
  data/game_data.cpp
  rules/stages.cpp rules/grades.cpp rules/tics.cpp
  map/campus_map.cpp
  units/arena.cpp units/player.cpp units/papers.cpp units/boss.cpp
  units/weapons.cpp units/pickups.cpp units/hazards.cpp)
target_include_directories(cau_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

if(NOT EMSCRIPTEN)
  # The terminal game: the core plus ui/, skin/ and game/. Data is built in (data/embedded_data.hpp).
  add_executable(cau
    ui/terminal.cpp ui/text.cpp ui/save.cpp
    skin/glyphs.cpp skin/renderer.cpp
    game/game.cpp game/dialogue.cpp game/stage.cpp game/results.cpp game/main.cpp)
  target_link_libraries(cau PRIVATE cau_core)

  enable_testing()
  add_executable(cau_tests tests/tests.cpp)
  target_link_libraries(cau_tests PRIVATE cau_core)
  if(NOT MSVC)
    target_compile_options(cau_tests PRIVATE -Wno-format-zero-length)
  endif()
  target_compile_definitions(cau_tests PRIVATE CAU_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../src/data")
  add_test(NAME cau_tests COMMAND cau_tests)
endif()
