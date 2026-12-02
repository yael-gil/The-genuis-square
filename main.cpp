// main.cpp
#include "raylib.h"
#include "Board.h"
#include "GameUI.h"

int main() {
    // Enable smooth anti-aliasing and user-resizable window
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);

    InitWindow(GameUI::VIRTUAL_WIDTH, GameUI::VIRTUAL_HEIGHT, "The Genius Square");
    SetWindowMinSize(760, 440);
    SetExitKey(KEY_NULL); // Let ESC close internal dialogs without abruptly killing the app
    InitAudioDevice();
    SetTargetFPS(60);

    {
        Board board;
        board.rollDiceAndPlaceBlockers();

        GameUI ui;

        while (!WindowShouldClose() && !ui.shouldClose()) {
            ui.update(board);

            BeginDrawing();
            ui.draw(board);
            EndDrawing();
        }
    }

    CloseAudioDevice();
    CloseWindow();
    return 0;
}