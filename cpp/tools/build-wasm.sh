#!/usr/bin/env bash
# Written with the help of Claude (Anthropic's AI assistant). See README.md, "AI assistance".
# Build the C++ game core to WebAssembly for the browser.
# Needs the Emscripten SDK (https://emscripten.org/docs/getting_started/downloads.html):
#   source /path/to/emsdk/emsdk_env.sh && bash cpp/tools/build-wasm.sh
# Output: src/core/generated/cau_core.mjs (JavaScript + embedded wasm, committed so the web
# game runs without Emscripten installed).
set -euo pipefail
cpp="$(cd "$(dirname "$0")/.." && pwd)"
out="$cpp/../src/core/generated"
mkdir -p "$out"
# The game core only (no terminal front end), plus the JavaScript bindings.
core=(core/json.cpp data/game_data.cpp rules/stages.cpp rules/grades.cpp rules/tics.cpp map/campus_map.cpp
      units/arena.cpp units/player.cpp units/papers.cpp units/boss.cpp units/weapons.cpp units/pickups.cpp units/hazards.cpp
      web/bindings.cpp)
em++ -O2 -std=c++17 -fwasm-exceptions -lembind -I "$cpp" \
  "${core[@]/#/$cpp/}" \
  -sMODULARIZE=1 -sEXPORT_ES6=1 -sEXPORT_NAME=createCauCore -sSINGLE_FILE=1 \
  -sENVIRONMENT=web,node -sALLOW_MEMORY_GROWTH=1 -sFILESYSTEM=0 \
  -o "$out/cau_core.mjs"
ls -l "$out/cau_core.mjs"
