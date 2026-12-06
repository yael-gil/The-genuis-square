// main.cpp
#include "raylib.h"
#include "Board.h"
#include "GameUI.h"

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#endif

static Board* gBoard = nullptr;
static GameUI* gUI = nullptr;

static void UpdateDrawFrame() {
    gUI->update(*gBoard);

    BeginDrawing();
    gUI->draw(*gBoard);
    EndDrawing();
}

int main() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(GameUI::VIRTUAL_WIDTH, GameUI::VIRTUAL_HEIGHT, "The Genius Square");
    SetWindowMinSize(760, 440);
    InitAudioDevice();

    Board board;
    board.rollDiceAndPlaceBlockers();

    GameUI ui;

    gBoard = &board;
    gUI = &ui;

#ifdef __EMSCRIPTEN__
    emscripten_set_main_loop(UpdateDrawFrame, 0, 1);
#else
    SetTargetFPS(60);
    while (!WindowShouldClose() && !ui.shouldQuit()) {
        UpdateDrawFrame();
    }
#endif

    CloseAudioDevice();
    CloseWindow();
    return 0;
}
