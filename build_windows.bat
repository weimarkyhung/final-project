@echo off
setlocal
cd /d "%~dp0"

where em++ >nul 2>&1
if errorlevel 1 (
  echo [ERROR] em++ is not available in this CMD window.
  echo Open the Emscripten CMD, or run emsdk_env.bat first.
  exit /b 1
)

em++ game.cpp -O2 --no-entry ^
  -sWASM=1 ^
  -sMODULARIZE=1 ^
  -sEXPORT_NAME=createHairGameModule ^
  -sEXPORTED_FUNCTIONS=_game_start,_game_reset,_game_tick,_game_plant,_game_count,_game_time_left,_game_status,_game_valid,_game_hair_x,_game_hair_y ^
  -sEXPORTED_RUNTIME_METHODS=cwrap ^
  -o wasm_core.js

if errorlevel 1 (
  echo [ERROR] WebAssembly compilation failed.
  exit /b 1
)

echo [OK] Created wasm_core.js and wasm_core.wasm
exit /b 0
