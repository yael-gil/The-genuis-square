#!/usr/bin/env bash
set -euo pipefail

# Locate and activate Emscripten SDK if em++ is not already in PATH
if ! command -v em++ >/dev/null 2>&1; then
    if [ -f "$HOME/emsdk/emsdk_env.sh" ]; then
        # shellcheck disable=SC1091
        source "$HOME/emsdk/emsdk_env.sh" >/dev/null
    else
        echo "Error: em++ not found. Please install/activate emsdk first." >&2
        exit 1
    fi
fi

mkdir -p web_out

echo "Compiling C++ core (Piece, Board, Solver, wasm_bridge) to WebAssembly..."
em++ -O3 -std=c++17 \
    Piece.cpp Board.cpp Solver.cpp wasm_bridge.cpp \
    -s WASM=1 \
    -s MODULARIZE=1 \
    -s EXPORT_NAME="GeniusSquareEngine" \
    -s ALLOW_MEMORY_GROWTH=1 \
    -s ENVIRONMENT=web,node \
    -s EXPORTED_RUNTIME_METHODS='["ccall","cwrap","UTF8ToString"]' \
    -s EXPORTED_FUNCTIONS='["_engine_init","_engine_roll_dice","_engine_set_blockers","_engine_clear_pieces","_engine_set_difficulty","_engine_get_difficulty","_engine_rotate_piece","_engine_flip_piece","_engine_check_placement","_engine_place_piece","_engine_remove_piece","_engine_can_undo","_engine_undo","_engine_hint_json","_engine_auto_solve_json","_engine_get_state_json"]' \
    -o web_out/engine.js

echo "Build complete:"
ls -lh web_out/engine.js web_out/engine.wasm
