#ifndef GAME_H
#define GAME_H

#include "raylib.h"
#include "Puzzle.h"

// Game owns the window and the main loop.
// It never touches pieces directly. It only asks the board to Update and Draw.
class Game {
public:
    Game();
    ~Game();

    void Run();

private:
    void Update();
    void Draw();

    static const int SCREEN_WIDTH = 1280;
    static const int SCREEN_HEIGHT = 720;

    PuzzleBoard* board;   // created with new AFTER the window exists
};

#endif