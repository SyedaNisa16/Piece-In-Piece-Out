#include "Game.h"
#include "rlgl.h"

Game::Game() : board(nullptr) {
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Piece-In-Piece-Out");
    SetTargetFPS(60);

    // Draw triangles regardless of which way they wind. Needed for our custom
    // piece rendering, and it will keep working for torn polygons later.
    rlDisableBackfaceCulling();

    // Textures need the window to exist first, so the board is created here.
    board = new PuzzleBoard("assets/evidence/level1.png");
}

Game::~Game() {
    delete board;     // frees the texture (the board's destructor runs)
    CloseWindow();
}

void Game::Run() {
    while (!WindowShouldClose()) {
        Update();
        Draw();
    }
}

void Game::Update() {
    board->Update();
}

void Game::Draw() {
    BeginDrawing();
    ClearBackground(DARKBROWN);

    if (board->IsLoaded()) {
        board->Draw();
        DrawText("Drag: move piece   Shift+Drag: move group   G: joints   D: debug   H: peek   R: reset",
                 20, SCREEN_HEIGHT - 30, 18, Fade(RAYWHITE, 0.85f));
    } else {
        DrawText("Could not load assets/evidence/level1.png", 40, 40, 24, RED);
    }

    // Build tag: if this does not say S4-v4, you are running an OLD game.exe.
    DrawText("BUILD: S4-v4", GetScreenWidth() - 150, 12, 16, Fade(SKYBLUE, 0.8f));

    EndDrawing();
}