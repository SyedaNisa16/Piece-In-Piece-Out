#ifndef GAME_H
#define GAME_H

#include "raylib.h"
#include "Puzzle.h"
#include "Menu.h"
#include "Hint.h"
enum GameState { STATE_START, STATE_LEVELS, STATE_PLAY };

class Game {
public:
    Game();
    ~Game();

    void Run();

private:
    void Update();
    void Draw();
    void LoadLevel(int level);

    static constexpr int SCREEN_WIDTH = 1280;
    static constexpr int SCREEN_HEIGHT = 720;
    static constexpr int TOTAL_LEVELS = 6;

    PuzzleBoard* board;
    Menu* menu;
    int currentLevel;
    GameState state;
    bool quit;
        Hint hint;
};

#endif