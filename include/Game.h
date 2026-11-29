#ifndef GAME_H
#define GAME_H

#include "raylib.h"
#include "Puzzle.h"
#include "Menu.h"
#include "Hint.h"
#include "UI.h"
enum GameState { STATE_START, STATE_LEVELS, STATE_INTRO, STATE_PLAY, STATE_POETRY, STATE_INSPECT, STATE_END };

class Game {
public:
    Game();
    ~Game();

    void Run();

private:
    void Update();
    void Draw();
    void LoadLevel(int level);

    static constexpr int SCREEN_WIDTH = 1152;
    static constexpr int SCREEN_HEIGHT = 648;
    static constexpr int TOTAL_LEVELS = 6;

    PuzzleBoard* board;
    Menu* menu;
    int currentLevel;
    GameState state;
    bool quit;
    Hint hint;
    Font dialogueFont;
    Font headingFont;
    Texture2D deskTexture;
    Texture2D backTexture;
    Texture2D hintTexture;
    bool fontLoaded;
    bool headingLoaded;
    bool deskLoaded;
    bool backLoaded;
    bool hintLoaded;
    float elapsedTime;
    float poetryTime;
    int hintsUsed;
    Font poetryFont;
    bool poetryLoaded;
    Texture2D inspectTexture;
    bool inspectLoaded;
    Texture2D inspectButtonTexture;
    Texture2D nextButtonTexture;
    Texture2D menuButtonTexture;
    Texture2D beginButtonTexture;
    Texture2D finishButtonTexture;
    bool inspectButtonLoaded;
    bool nextButtonLoaded;
    int inspectThought;
    int dialogueStage;     // 0=none, 1=25%, 2=60%, 3=90%
    float storyTime;
    bool introSeen;
    bool musicEnabled;
    bool audioReady;
    bool musicLoaded;
    bool clickLoaded;
    bool fullscreen;
    Music menuMusic;
    Sound clickSound;
    Texture2D musicTexture;
    Texture2D muteTexture;
    Texture2D fullscreenTexture;
    Texture2D smallscreenTexture;
    Texture2D glassTexture;
    Texture2D fingerTexture;
    Texture2D grabTexture;
    bool glassLoaded;
    bool fingerLoaded;
    void UpdateWindowScale();
    void DrawControls();
    void DrawCursor();
    void PlayButtonClick();
    bool IsOverButton() const;
    void DrawGameScreen();
    void DrawPoetryScreen();
    void DrawInspectScreen();
    void DrawEndScreen();
    void DrawIntroScreen();
    void DrawDesk();
};

#endif
