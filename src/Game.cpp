#include "Game.h"
#include "rlgl.h"
#include <string>

static const std::string ASSET_DIR =
    "/Users/rubasmustafa/Documents/Piece-In-Piece-Out-main/assets/evidence/";

// One entry per level: the clue that was found, and the two lines of verse.
struct LevelClue {
    const char* title;
    const char* line1;
    const char* line2;
};

static const LevelClue CLUES[6] = {
    { "The Daily Telegraph",
      "Five bear the curse of one man's deeds,",
      "Bodies lie cold on the baker's street." },
    { "A picture found in the box",
      "Locked in a box, a stranger's face,",
      "The killer leaves a hidden trace." },
    { "A map on the study table",
      "A location pinned on a crumpled map,",
      "Is the sinner falling in his own trap." },
    { "A receipt for a gun",
      "A paper trail of powder and lead,",
      "The buyer's name is signed in red." },
    { "A marked calendar",
      "A date marked red in careful ink,",
      "The killer planned it, more than you think." },
    { "A secret letter",
      "A secret letter, sealed with care,",
      "The killer's last words are written there." }
};

static void DrawCentredLine(const char* text, float cx, float y, int size, Color c) {
    DrawText(text, (int)(cx - MeasureText(text, size) / 2.0f), (int)y, size, c);
}

// Shown in the empty right-hand area once the puzzle is solved.
static void DrawCluePanel(int level, bool lastLevel) {
    const LevelClue& clue = CLUES[level - 1];
    Rectangle r = { 640.0f, 200.0f, 600.0f, 300.0f };
    float cx = r.x + r.width / 2.0f;

    DrawRectangleRec(r, Fade(BLACK, 0.88f));
    DrawRectangleLinesEx(r, 3.0f, GOLD);

    DrawCentredLine(TextFormat("LEVEL %d SOLVED", level), cx, r.y + 22, 20, Fade(RAYWHITE, 0.7f));
    DrawCentredLine(clue.title, cx, r.y + 56, 30, GOLD);
    DrawLine((int)r.x + 40, (int)r.y + 105, (int)(r.x + r.width) - 40, (int)r.y + 105, Fade(GOLD, 0.6f));

    DrawCentredLine(clue.line1, cx, r.y + 130, 24, RAYWHITE);
    DrawCentredLine(clue.line2, cx, r.y + 170, 24, RAYWHITE);

    DrawCentredLine(lastLevel ? "Press ENTER to return to the levels"
                              : "Press ENTER for the next case",
                    cx, r.y + 245, 20, Fade(RAYWHITE, 0.8f));
}

static Rectangle PlayBackButton() {
    return { (float)GetScreenWidth() - 150.0f, 40.0f, 130.0f, 40.0f };
}

Game::Game()
    : board(nullptr), menu(nullptr), currentLevel(1), state(STATE_START), quit(false) {
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Piece-In-Piece-Out");
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);
    rlDisableBackfaceCulling();

    std::string bg = ASSET_DIR + "background.png";
    menu = new Menu(bg.c_str());
}

Game::~Game() {
    delete board;
    delete menu;
    CloseWindow();
}

void Game::LoadLevel(int level) {
    delete board;
    board = nullptr;
    currentLevel = level;
    std::string path = ASSET_DIR + "level_" + std::to_string(level) + ".png";
    board = new PuzzleBoard(path.c_str());
        hint.Reset();   // fresh shuffled stack for every level
    state = STATE_PLAY;
}

void Game::Run() {
    while (!WindowShouldClose() && !quit) {
        Update();
        Draw();
    }
}

void Game::Update() {
    switch (state) {
    case STATE_START: {
        MenuAction a = menu->UpdateStart();
        if (a == MenuAction::PLAY)             LoadLevel(menu->HighestUnlocked());
        else if (a == MenuAction::OPEN_LEVELS) state = STATE_LEVELS;
        else if (a == MenuAction::QUIT)        quit = true;
        break;
    }
    case STATE_LEVELS: {
        MenuAction a = menu->UpdateLevels();
        if (a == MenuAction::SELECT_LEVEL) LoadLevel(menu->GetChosenLevel());
        else if (a == MenuAction::BACK)    state = STATE_START;
        break;
    }
    case STATE_PLAY: {
        // BACK button or ESC: return to the level page (frees this level's texture).
        bool backClicked = IsMouseButtonPressed(MOUSE_LEFT_BUTTON) &&
                           CheckCollisionPointRec(GetMousePosition(), PlayBackButton());
        if (backClicked || IsKeyPressed(KEY_ESCAPE)) {
            delete board;
            board = nullptr;
            state = STATE_LEVELS;
            break;
        }

        // ENTER is checked BEFORE board->Update(), because the board resets itself on ENTER.
        if (board->IsSolved() && IsKeyPressed(KEY_ENTER)) {
            if (currentLevel < TOTAL_LEVELS) {
                LoadLevel(currentLevel + 1);
            } else {
                delete board;
                board = nullptr;
                state = STATE_LEVELS;
            }
            break;
        }

        board->Update();
        hint.Update(*board);
        if (hint.ButtonClicked()) hint.Request(*board);
        if (board->IsSolved()) menu->CompleteLevel(currentLevel);

        if (IsKeyPressed(KEY_N) && currentLevel < TOTAL_LEVELS) {   // testing shortcut, remove before submitting
            LoadLevel(currentLevel + 1);
        }
        break;
    }
    }
}

void Game::Draw() {
    BeginDrawing();

    switch (state) {
    case STATE_START:
        menu->DrawStart();
        break;
    case STATE_LEVELS:
        menu->DrawLevels();
        break;
    case STATE_PLAY:
        ClearBackground(DARKBROWN);
        if (board->IsLoaded()) {
                    {
            Rectangle b = PlayBackButton();
            bool hover = CheckCollisionPointRec(GetMousePosition(), b);
            DrawRectangleRounded(b, 0.25f, 8, hover ? Color{ 230, 190, 80, 255 } : Color{ 200, 160, 60, 255 });
            DrawRectangleRoundedLinesEx(b, 0.25f, 8, 2, Color{ 90, 60, 20, 255 });
            int tw = MeasureText("BACK", 22);
            DrawText("BACK", (int)(b.x + (b.width - tw) / 2), (int)(b.y + (b.height - 22) / 2), 22, Color{ 40, 25, 10, 255 });
        }
            board->Draw();
                        hint.Draw(*board);
DrawText(TextFormat("Level %d / %d", currentLevel, TOTAL_LEVELS), 20, 80, 22, RAYWHITE);            DrawText("Drag: move piece   Shift+Drag: move group   G: joints   D: debug   H: peek   R: reset   N: next   ESC: levels",
                     20, SCREEN_HEIGHT - 30, 18, Fade(RAYWHITE, 0.85f));
            if (board->IsSolved()) DrawCluePanel(currentLevel, currentLevel == TOTAL_LEVELS);
        } else {
            DrawText(TextFormat("Could not load level_%d.png", currentLevel), 40, 40, 24, RED);
        }
        break;
    }

    DrawText("BUILD: S4-v4", GetScreenWidth() - 150, 12, 16, Fade(SKYBLUE, 0.8f));
    EndDrawing();
}