#!/usr/bin/env bash
set -euo pipefail
emcc game.cpp -O2 \
  -s WASM=1 -s MODULARIZE=1 -s EXPORT_NAME=createHairGameModule \
  -s EXPORTED_FUNCTIONS='["_game_start","_game_reset","_game_tick","_game_plant","_game_count","_game_time_left","_game_status","_game_valid","_game_hair_x","_game_hair_y"]' \
  -s EXPORTED_RUNTIME_METHODS='["cwrap"]' \
  -o wasm_core.js
printf 'Build completed. Serve index.html with a local web server.\n'
