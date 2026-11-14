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
        DrawText("Drag: pull a piece out  |  Shift+Drag: move group  |  G: graph  |  H: peek  |  R: reset",
                 20, SCREEN_HEIGHT - 30, 18, RAYWHITE);
    } else {
        DrawText("Could not load assets/evidence/level1.png", 40, 40, 24, RED);
    }

    // Build tag: if you do not see this, you are running an OLD game.exe.
    DrawText("BUILD: S4-v2", GetScreenWidth() - 210, 12, 18, SKYBLUE);

    EndDrawing();
}