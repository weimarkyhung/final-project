@echo off
setlocal
cd /d "%~dp0"

where em++ >nul 2>&1
if errorlevel 1 (
  echo [ERROR] em++ was not found. Run emsdk_env.bat in this CMD first.
  exit /b 1
)

em++ game.cpp -std=c++17 -O2 --no-entry ^
  -sWASM=1 ^
  -sMODULARIZE=1 ^
  -sEXPORT_NAME=createHairGameModule ^
  -sEXPORTED_FUNCTIONS=_game_start,_game_reset,_game_tick,_game_plant,_game_count,_game_time_left,_game_status,_game_valid,_game_hair_id,_game_hair_x,_game_hair_y,_game_revision,_game_recent_clicks,_game_required_clicks,_game_phase,_game_in_grace,_game_slow_warning,_game_slow_progress,_game_total_planted,_game_total_dropped,_game_dropped_count,_game_dropped_x,_game_dropped_y,_game_clear_drops,_game_event_sequence,_game_event_type,_game_event_loss ^
  -sEXPORTED_RUNTIME_METHODS=cwrap ^
  -o wasm_core.js

if errorlevel 1 (
  echo [ERROR] WebAssembly compilation failed.
  exit /b 1
)
echo [OK] Created wasm_core.js and wasm_core.wasm
exit /b 0
