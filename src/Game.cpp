#include "Game.h"
#include "rlgl.h"
#include <string>
#include <iostream>

using namespace std;

static const string ASSET_DIR =
    "assets/evidence/";

// One entry per level: the clue that was found, and the two lines of verse.
struct LevelClue {
    const char* title;
    const char* line1;
    const char* line2;
};

static const LevelClue CLUES[6] = {
    { "The Daily Telegraph",
      "Five bear the curse of one man's deeds,",
      "Bodies lie cold on the Baker's street." },
    { "A picture found in the box",
      "Detective finds a picture of someone he loved,",
      "Is this all vengeance for their blood?" },
    { "Not an ordinary map",
      "A location pinned on a crumpled map,",
      "Is the sinner falling in his own trap." },
    { "A receipt for a gun",
      "A paper trail of powder and lead,",
      "Bought just days before five lay dead."  },
    { "A forgotten police report",
      "Five names emerge from years gone by,",
      "One mother dead, and none could say why." },
    { "A secret letter",
      "All the peices join to reveal the matter,",
      "The plot was uncovered in this secret letter." }
};

static Rectangle PlayBackButton() { return {20, 18, 126, 54}; }
static Rectangle HintButton() { return {960, 21, 48, 48}; }
static Rectangle MusicButton() { return {1020, 21, 48, 48}; }
static Rectangle FullscreenButton() { return {1080, 21, 48, 48}; }
static const int CANVAS_W = 1152;
static const int CANVAS_H = 648;

static void DrawSprite(Texture2D tex, Rectangle dst) {
    if (tex.id == 0) return;
    DrawTexturePro(tex, {0, 0, (float)tex.width, (float)tex.height},
                   dst, {0, 0}, 0, WHITE);
}

static float PoetryButtonStart(int level) {
    return (1152.0f - (153 + (level == 6 ? 153 : 126) + 126 + 20)) / 2;
}
static Rectangle InspectButton(int level) { return {PoetryButtonStart(level), 550, 153, 54}; }
static Rectangle NextButton(int level) { return {PoetryButtonStart(level) + 163, 550, level == 6 ? 153.0f : 126.0f, 54}; }
static Rectangle MenuButton(int level) { return {PoetryButtonStart(level) + 173 + (level == 6 ? 153 : 126), 550, 126, 54}; }
static Rectangle InspectBackButton() { return {1000, 575, 126, 54}; }
static Rectangle EndMenuButton() { return {513, 485, 126, 54}; }
static Rectangle IntroContinueButton() { return {505.5f, 531, 141, 54}; }
static Rectangle InspectDialogueArea() { return {18, 510, 940, 120}; }
static Rectangle InspectViewArea() { return {16, 83, 1120, 414}; }

struct DetectiveThought {
    const char* line1;
    const char* line2;
};

// Separate story text from the level clues, so both use the same typing effect.
static const char* INTRO_LINES[4] = {
    "In London's fog, five men lie dead,",
    "On Baker Street, where whispers spread.",
    "A box of fragments hides the key,",
    "Piece them together. What will you see?"
};

static const char* END_LINES[2] = {
    "Was it justice,",
    "or was it revenge?"
};

static const float STORY_SPEED = 26.0f;
static const int STORY_PAUSE = 14;

// Short thoughts as the restored fragments begin to reveal the evidence.
// Intentionally avoid revealing an answer before INSPECT.
static const DetectiveThought PLAY_THOUGHTS[6][3] = {
    { {"Five men... all on one street.", "A strange coincidence."},
      {"These fragments tell of the same night.", "There must be a connection."},
      {"The account is nearly complete.", "Who would target them all?"} },
    { {"A woman's portrait...", "Why keep this with the evidence?"},
      {"Someone cared enough to preserve it.", "Perhaps this is personal."},
      {"The photograph is taking shape.", "Her identity may matter."} },
    { {"A map of the city...", "But why these markings?"},
      {"The red ink follows several streets.", "These routes were deliberate."},
      {"The marked locations are emerging.", "criminal planned a murder for 7 AUG"} },
    { {"A receipt from a gunsmith.", "Something was purchased..."},
      {"A date and a weapon are visible.", "The timing deserves attention."},
      {"The buyer left a paper trail.", "I should inspect every detail."} },
    { {"An old police document...", "Why place it here?"},
      {"A case closed years ago.", "But the past may not be buried."},
      {"Several names appear in the report.", "I must compare them carefully."} },
    { {"A handwritten letter...", "The final piece of the mystery?"},
      {"These words feel painfully personal.", "Someone has much to confess."},
      {"The letter is almost whole.", "Will it explain the five deaths?"} }
};

static const DetectiveThought INSPECT_THOUGHTS[6][3] = {
    {
        {"August 7, 1880. Five men murdered", "on Baker Street in a single night."},
        {"No witnesses, no clear motive...", "Yet all five died the same night."},
        {"This wasn't chance. Whoever did this", "had a reason to target them."}
    },
    {
        {"An old photograph of a woman...", "Why hide it among the evidence?"},
        {"This might be Criminal's Mother", "the date year is 1874 which is important detail"},
        {"'My dearest Mother'", "Someone kept this for a reason."}
    },
    {
        {"Baker Street again. These red marks", "look like routes, not decoration."},
        {"Five places marked so carefully...", "Could they lead to the victims?"},
        {"The killer studied these streets.", "This was planned in advance."}
    },
    {
        {"A receipt from a London gunsmith.", "A revolver and cartridges..."},
        {"August 5, 1880. Just two days", "before the five murders."},
        {"The weapon was bought beforehand.", "This was no sudden act."}
    },
    {
        {"A police report from six years ago.", "FIVE MEN mentioned again, hmm... sus"},
        {"Eleanor Hartwell was killed in 1874.", "The case was closed without arrests."},
        {"Something was attached on top right","may be the photo of mother from case 2 belongs here"}
    },
    {
        {"A confession, signed Edward Hartwell.", "The name from the police report..."},
        {"Eleanor was his mother. He says", "the five men escaped punishment."},
        {"He killed them to avenge her.", "But does revenge make it justice?"}
    }
};


static bool Clicked(Rectangle r) {
    return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
           CheckCollisionPointRec(GetMousePosition(), r);
}

static void DrawLabelButton(Rectangle r, const char* label, Font font) {
    Color fill = CheckCollisionPointRec(GetMousePosition(), r)
        ? Color{224, 184, 90, 255} : Color{201, 154, 58, 255};
    DrawRectangleRounded(r, 0.2f, 5, fill);
    DrawRectangleRoundedLinesEx(r, 0.2f, 5, 2, Color{43, 29, 22, 255});
    Vector2 size = MeasureTextEx(font, label, 25, 1);
    DrawTextEx(font, label, {r.x + (r.width-size.x)/2, r.y + (r.height-size.y)/2},
               25, 1, Color{30, 20, 16, 255});
}

static void DrawCentered(Font font, const char* str, float y, float wantedSize, Color color) {
    float size = wantedSize;
    Vector2 bounds = MeasureTextEx(font, str, size, 1);
    if (bounds.x > 1040 && bounds.x > 0) {
        size *= 1040.0f / bounds.x;
        bounds = MeasureTextEx(font, str, size, 1);
    }
    Vector2 pos = {(1152.0f - bounds.x) / 2, y};
    DrawTextEx(font, str, {pos.x + 2, pos.y + 3}, size, 1, Fade(BLACK, 0.75f));
    DrawTextEx(font, str, pos, size, 1, color);
}

// The intro and ending use the same typewriter timing as the poetry screen.
static float StoryDuration(const char* const lines[], int count) {
    int characters = STORY_PAUSE * (count - 1);
    for (int i = 0; i < count; i++) characters += (int)string(lines[i]).size();
    return characters / STORY_SPEED;
}

static void DrawTypedStory(const char* const lines[], int count, float time,
                           float firstY, float gap, float textSize, Font font) {
    int visible = (int)(time * STORY_SPEED);
    for (int i = 0; i < count; i++) {
        int length = (int)string(lines[i]).size();
        int shown = visible;
        if (shown < 0) shown = 0;
        if (shown > length) shown = length;
        string part(lines[i], shown);
        DrawCentered(font, part.c_str(), firstY + gap * i, textSize,
                     Color{234, 218, 186, 255});
        visible -= length + STORY_PAUSE;
    }
}

Game::Game()
    : board(nullptr), menu(nullptr), currentLevel(1), state(STATE_START),
      quit(false), dialogueFont{}, headingFont{}, deskTexture{}, backTexture{},
      hintTexture{}, fontLoaded(false), headingLoaded(false), deskLoaded(false),
      backLoaded(false), hintLoaded(false), elapsedTime(0.0f),
      poetryTime(0.0f), hintsUsed(0), poetryFont{}, poetryLoaded(false),
      inspectTexture{}, inspectLoaded(false), inspectButtonTexture{},
      nextButtonTexture{}, inspectButtonLoaded(false), nextButtonLoaded(false),
      inspectThought(0), dialogueStage(0), storyTime(0.0f), introSeen(false),
      musicEnabled(true), audioReady(false), musicLoaded(false), clickLoaded(false),
      fullscreen(false), menuMusic{}, clickSound{}, musicTexture{}, muteTexture{},
      fullscreenTexture{}, smallscreenTexture{}, glassTexture{}, fingerTexture{},
      glassLoaded(false), fingerLoaded(false) {
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Piece-In-Piece-Out");
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);
    rlDisableBackfaceCulling();

    string bg = "assets/backgrounds/bg.png";
    if (!FileExists(bg.c_str())) bg = ASSET_DIR + "background.png";
    menu = new Menu(bg.c_str());
    introSeen = menu->IntroSeen();

    dialogueFont = LoadFontEx("assets/fonts/PixelatedElegance.ttf", 32, nullptr, 0);
    headingFont = LoadFontEx("assets/fonts/Pixelta.ttf", 42, nullptr, 0);
    fontLoaded = dialogueFont.texture.id != 0;
    headingLoaded = headingFont.texture.id != 0;
    if (fontLoaded) SetTextureFilter(dialogueFont.texture, TEXTURE_FILTER_POINT);
    if (headingLoaded) SetTextureFilter(headingFont.texture, TEXTURE_FILTER_POINT);

    if (FileExists("assets/backgrounds/game.png")) {
        deskTexture = LoadTexture("assets/backgrounds/game.png");
        deskLoaded = deskTexture.id != 0;
        if (deskLoaded) SetTextureFilter(deskTexture, TEXTURE_FILTER_POINT);
    }
    backTexture = LoadTexture("assets/ui/back.png");
    hintTexture = LoadTexture("assets/ui/hint.png");
    backLoaded = backTexture.id != 0;
    hintLoaded = hintTexture.id != 0;
    if (backLoaded) SetTextureFilter(backTexture, TEXTURE_FILTER_POINT);
    if (hintLoaded) SetTextureFilter(hintTexture, TEXTURE_FILTER_POINT);

    poetryFont = LoadFontEx("assets/fonts/BirchLeaf.ttf", 60, nullptr, 0);
    poetryLoaded = poetryFont.texture.id != 0;
    if (poetryLoaded) SetTextureFilter(poetryFont.texture, TEXTURE_FILTER_BILINEAR);
    inspectButtonTexture = LoadTexture("assets/ui/inspect.png");
    nextButtonTexture = LoadTexture("assets/ui/next.png");
    inspectButtonLoaded = inspectButtonTexture.id != 0;
    nextButtonLoaded = nextButtonTexture.id != 0;
    if (inspectButtonLoaded) SetTextureFilter(inspectButtonTexture, TEXTURE_FILTER_POINT);
    if (nextButtonLoaded) SetTextureFilter(nextButtonTexture, TEXTURE_FILTER_POINT);

    beginButtonTexture = LoadTexture("assets/ui/begin.png");
    finishButtonTexture = LoadTexture("assets/ui/finish.png");
    menuButtonTexture = LoadTexture("assets/ui/menu.png");
    if (beginButtonTexture.id) SetTextureFilter(beginButtonTexture, TEXTURE_FILTER_POINT);
    if (finishButtonTexture.id) SetTextureFilter(finishButtonTexture, TEXTURE_FILTER_POINT);
    if (menuButtonTexture.id) SetTextureFilter(menuButtonTexture, TEXTURE_FILTER_POINT);

    musicTexture = LoadTexture("assets/ui/music.png");
    muteTexture = LoadTexture("assets/ui/mute.png");
    fullscreenTexture = LoadTexture("assets/ui/fullscreen.png");
    smallscreenTexture = LoadTexture("assets/ui/smallscreen.png");
    if (musicTexture.id) SetTextureFilter(musicTexture, TEXTURE_FILTER_POINT);
    if (muteTexture.id) SetTextureFilter(muteTexture, TEXTURE_FILTER_POINT);
    if (fullscreenTexture.id) SetTextureFilter(fullscreenTexture, TEXTURE_FILTER_POINT);
    if (smallscreenTexture.id) SetTextureFilter(smallscreenTexture, TEXTURE_FILTER_POINT);

    glassTexture = LoadTexture("assets/cursor/glass.png");
    fingerTexture = LoadTexture("assets/cursor/finger.png");
    glassLoaded = glassTexture.id != 0;
    fingerLoaded = fingerTexture.id != 0;
    if (glassLoaded) SetTextureFilter(glassTexture, TEXTURE_FILTER_POINT);
    if (fingerLoaded) SetTextureFilter(fingerTexture, TEXTURE_FILTER_POINT);
    if (glassLoaded || fingerLoaded) HideCursor();
    grabTexture = LoadTexture("assets/cursor/grab.png");
    if (grabTexture.id) SetTextureFilter(grabTexture, TEXTURE_FILTER_POINT);

    InitAudioDevice();
    audioReady = IsAudioDeviceReady();
    cout << "[AUDIO] Working directory: " << GetWorkingDirectory() << endl;
    cout << "[AUDIO] Device: " << (audioReady ? "READY" : "FAILED") << endl;

    const char* musicPath = "assets/audio/start_page_Sherlock_Holmes_zimmer.mp3";
    const char* clickPath = "assets/audio/click.mp3";
    cout << "[AUDIO] Music file: " << (FileExists(musicPath) ? "FOUND" : "NOT FOUND") << endl;
    cout << "[AUDIO] Click file: " << (FileExists(clickPath) ? "FOUND" : "NOT FOUND") << endl;

    if (audioReady) {
        if (FileExists(musicPath)) {
            menuMusic = LoadMusicStream(musicPath);
            musicLoaded = menuMusic.ctxData != nullptr;
            cout << "[AUDIO] Music decoded: " << (musicLoaded ? "YES" : "NO") << endl;
            if (musicLoaded) {
                menuMusic.looping = true;
                SetMusicVolume(menuMusic, 0.65f);
                PlayMusicStream(menuMusic);
                cout << "[AUDIO] Music playback started" << endl;
            }
        }
        if (FileExists(clickPath)) {
            clickSound = LoadSound(clickPath);
            clickLoaded = clickSound.frameCount > 0;
            cout << "[AUDIO] Click decoded: " << (clickLoaded ? "YES" : "NO") << endl;
            if (clickLoaded) SetSoundVolume(clickSound, 0.85f);
        }
    }

}

Game::~Game() {
    delete board;
    delete menu;
    if (fontLoaded) UnloadFont(dialogueFont);
    if (headingLoaded) UnloadFont(headingFont);
    if (deskLoaded) UnloadTexture(deskTexture);
    if (backLoaded) UnloadTexture(backTexture);
    if (hintLoaded) UnloadTexture(hintTexture);
    if (poetryLoaded) UnloadFont(poetryFont);
    if (inspectLoaded) UnloadTexture(inspectTexture);
    if (inspectButtonLoaded) UnloadTexture(inspectButtonTexture);
    if (nextButtonLoaded) UnloadTexture(nextButtonTexture);
    if (beginButtonTexture.id) UnloadTexture(beginButtonTexture);
    if (finishButtonTexture.id) UnloadTexture(finishButtonTexture);
    if (menuButtonTexture.id) UnloadTexture(menuButtonTexture);
    if (musicTexture.id) UnloadTexture(musicTexture);
    if (muteTexture.id) UnloadTexture(muteTexture);
    if (fullscreenTexture.id) UnloadTexture(fullscreenTexture);
    if (smallscreenTexture.id) UnloadTexture(smallscreenTexture);
    if (glassLoaded) UnloadTexture(glassTexture);
    if (fingerLoaded) UnloadTexture(fingerTexture);
    if (grabTexture.id) UnloadTexture(grabTexture);
    if (audioReady) {
        if (musicLoaded) UnloadMusicStream(menuMusic);
        if (clickLoaded) UnloadSound(clickSound);
        CloseAudioDevice();
    }
    ShowCursor();
    CloseWindow();
}

void Game::LoadLevel(int level) {
    delete board;
    board = nullptr;
    currentLevel = level;
    string path = ASSET_DIR + "level_" + to_string(level) + ".png";
    if (inspectLoaded) UnloadTexture(inspectTexture);
    inspectTexture = {};
    inspectLoaded = false;
    board = new PuzzleBoard(path.c_str());
    // The full-resolution image is also used by INSPECT.
    if (FileExists(path.c_str())) {
        inspectTexture = LoadTexture(path.c_str());
        inspectLoaded = inspectTexture.id != 0;
        if (inspectLoaded) SetTextureFilter(inspectTexture, TEXTURE_FILTER_BILINEAR);
    }
    hint.Reset();
    elapsedTime = 0.0f;
    poetryTime = 0.0f;
    hintsUsed = 0;
    inspectThought = 0;
    dialogueStage = 0;
    state = STATE_PLAY;
}

void Game::Run() {
    while (!WindowShouldClose() && !quit) {
        UpdateWindowScale();
        if (musicLoaded && musicEnabled) UpdateMusicStream(menuMusic);
        Update();
        Draw();
    }
}

void Game::Update() {
    if (Clicked(MusicButton())) {
        musicEnabled = !musicEnabled;
        PlayButtonClick();
        if (musicLoaded) {
            if (musicEnabled) ResumeMusicStream(menuMusic);
            else PauseMusicStream(menuMusic);
        }
        return;
    }
    if (Clicked(FullscreenButton()) || IsKeyPressed(KEY_F11)) {
        PlayButtonClick();
        fullscreen = !fullscreen;
        ToggleFullscreen();
        UpdateWindowScale();
        return;
    }
    switch (state) {
    case STATE_START: {
        MenuAction a = menu->UpdateStart();
        if (a != MenuAction::NONE) PlayButtonClick();
        if (a == MenuAction::PLAY) {
            if (!introSeen && menu->HighestUnlocked() == 1) {
                storyTime = 0.0f;
                state = STATE_INTRO;
            } else LoadLevel(menu->HighestUnlocked());
        }
        else if (a == MenuAction::OPEN_LEVELS) state = STATE_LEVELS;
        else if (a == MenuAction::QUIT) quit = true;
        break;
    }
    case STATE_INTRO: {
        float duration = StoryDuration(INTRO_LINES, 4);
        bool ready = storyTime >= duration;
        if (IsKeyPressed(KEY_ESCAPE)) { state = STATE_START; break; }
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) ||
            (ready && Clicked(IntroContinueButton()))) {
            if (!ready) storyTime = duration + 0.1f;
            else {
                introSeen = true;
                menu->MarkIntroSeen();
                LoadLevel(1);
            }
            break;
        }
        if (!ready) storyTime += GetFrameTime();
        break;
    }
    case STATE_LEVELS: {
        MenuAction a = menu->UpdateLevels();
        if (a != MenuAction::NONE) PlayButtonClick();
        if (a == MenuAction::SELECT_LEVEL) LoadLevel(menu->GetChosenLevel());
        else if (a == MenuAction::BACK) state = STATE_START;
        break;
    }
    case STATE_PLAY: {
        // Debug: skip current level
        if (IsKeyPressed(KEY_W)) {
            if (currentLevel < TOTAL_LEVELS)
                LoadLevel(currentLevel + 1);
            else
                state = STATE_POETRY;

            break;
        }
        if (!board || !board->IsLoaded()) break;
        bool backClicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
                          CheckCollisionPointRec(GetMousePosition(), PlayBackButton());
        if (backClicked || IsKeyPressed(KEY_ESCAPE)) {
            if (backClicked) PlayButtonClick();
            delete board;
            board = nullptr;
            state = STATE_START;
            break;
        }

        if (!board->IsSolved()) elapsedTime += GetFrameTime();
        board->Update();
        hint.Update(*board);
        if (hint.ButtonClicked()) { if (hint.Request(*board)) PlayButtonClick(); }
        // Compare how many pieces share the same correct relative alignment.
        // This works even when fragments are assembled outside the board.
        if (IsKeyPressed(KEY_R)) {
            dialogueStage = 0;
        }
        int aligned = board->AlignedPieceCount();
        int nextStage = aligned >= 15 ? 3 : (aligned >= 10 ? 2 : (aligned >= 4 ? 1 : 0));
        if (nextStage > dialogueStage && !board->IsSolved()) {
            dialogueStage = nextStage;
        }
        if (board->IsSolved()) {
            hintsUsed = hint.HintsUsed();
            menu->CompleteLevel(currentLevel);
            poetryTime = 0.0f;
            state = STATE_POETRY;
        }
        break;
    }
    case STATE_POETRY: {
        const LevelClue& clue = CLUES[currentLevel - 1];
        float fullTime = ((float)(string(clue.line1).size() + string(clue.line2).size() + 17) / 28.0f);
        bool revealed = poetryTime >= fullTime + 2.0f;
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
            if (!revealed) poetryTime = fullTime + 2.1f;
            else if (currentLevel < TOTAL_LEVELS) LoadLevel(currentLevel + 1);
            else { storyTime = 0.0f; state = STATE_END; }
            break;
        }
        if (!revealed) { poetryTime += GetFrameTime(); break; }
        if (Clicked(InspectButton(currentLevel))) { PlayButtonClick(); inspectThought = 0; state = STATE_INSPECT; break; }
        if (Clicked(MenuButton(currentLevel))) { PlayButtonClick(); state = STATE_START; break; }
        if (Clicked(NextButton(currentLevel))) {
            PlayButtonClick();
            if (currentLevel < TOTAL_LEVELS) LoadLevel(currentLevel + 1);
            else { storyTime = 0.0f; state = STATE_END; }
            break;
        }
        poetryTime += GetFrameTime();
        break;
    }
    case STATE_INSPECT:
        if (Clicked(InspectBackButton()) || IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE)) {
            if (Clicked(InspectBackButton())) PlayButtonClick();
            state = STATE_POETRY;
            break;
        }
        if (Clicked(InspectDialogueArea()) || IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_RIGHT)) {
            inspectThought = (inspectThought + 1) % 3;
        }
        if (IsKeyPressed(KEY_LEFT)) {
            inspectThought = (inspectThought + 2) % 3;
        }
        break;
    case STATE_END: {
        float duration = StoryDuration(END_LINES, 2);
        bool ready = storyTime >= duration;
        if (IsKeyPressed(KEY_ESCAPE)) { state = STATE_START; break; }
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) ||
            (ready && Clicked(EndMenuButton()))) {
            if (!ready) storyTime = duration + 0.1f;
            else state = STATE_START;
            break;
        }
        if (!ready) storyTime += GetFrameTime();
        break;
    }
    }
}

void Game::DrawDesk() {
    ClearBackground({43, 29, 22, 255});
    if (deskLoaded) {
        DrawTexturePro(deskTexture,
            {0, 0, (float)deskTexture.width, (float)deskTexture.height},
            {0, 0, (float)SCREEN_WIDTH, (float)SCREEN_HEIGHT},
            {0, 0}, 0, WHITE);
        DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.20f));
    }
}

void Game::DrawGameScreen() {
    DrawDesk();
    if (!board || !board->IsLoaded()) {
        DrawCentered(dialogueFont, "Could not load evidence image", 200, 24, RED);
        return;
    }

    board->Draw();
    hint.Draw(*board);

    Font regular = fontLoaded ? dialogueFont : GetFontDefault();
    Font heading = headingLoaded ? headingFont : regular;
    if (menuButtonTexture.id)
        DrawSprite(menuButtonTexture, PlayBackButton());
    else
    DrawLabelButton(PlayBackButton(), "MENU", regular);
    if (hintLoaded) DrawSprite(hintTexture, HintButton());
    else DrawLabelButton(HintButton(), "?", regular);
    DrawCentered(heading, TextFormat("CASE %02d / 06", currentLevel), 7, 57, Color{224,184,90,255});
    DrawCentered(regular, CLUES[currentLevel-1].title, 73, 16, Color{216,193,154,255});
    int seconds = (int)elapsedTime;
    DrawTextEx(heading, TextFormat("TIME  %02d:%02d", seconds/60, seconds%60), {20,91}, 28, 1, Color{216,193,154,255});
    const char* first = nullptr;
    const char* second = nullptr;
    if (dialogueStage > 0) {
        const DetectiveThought& thought = PLAY_THOUGHTS[currentLevel-1][dialogueStage-1];
        first = thought.line1; second = thought.line2;
    }
    DrawDetectiveBox({16,145,310,155}, first, second, regular);
}

void Game::DrawPoetryScreen() {
    DrawDesk();
    Font regular = fontLoaded ? dialogueFont : GetFontDefault();
    Font heading = headingLoaded ? headingFont : GetFontDefault();
    Font poetry = poetryLoaded ? poetryFont : GetFontDefault();
    const LevelClue& clue = CLUES[currentLevel - 1];

    float characters = poetryTime * 28.0f;
    int count1 = (int)string(clue.line1).size();
    int count2 = (int)string(clue.line2).size();
    int first = (int)characters;
    if (first < 0) first = 0;
    if (first > count1) first = count1;
    int second = (int)characters - count1 - 17; // a short pause between the lines
    if (second < 0) second = 0;
    if (second > count2) second = count2;

    string a(clue.line1, first);
    string b(clue.line2, second);
    float fullTime = (count1 + count2 + 17) / 28.0f;
    bool revealed = poetryTime >= fullTime  + 2.0f;
    if (!revealed) {
        DrawCentered(poetry, a.c_str(), 250, 53, Color{234,218,186,255});
        DrawCentered(poetry, b.c_str(), 323, 53, Color{234,218,186,255});
        return;
    }
    DrawCentered(heading, TextFormat("CASE %02d COMPLETED", currentLevel), 80, 46, Color{224,184,90,255});
    DrawCentered(regular, clue.title, 143, 24, Color{216,193,154,255});
    DrawLineEx({320,188},{832,188},2,Fade(GOLD,0.65f));
    DrawCentered(poetry, clue.line1, 220, 53, Color{234,218,186,255});
    DrawCentered(poetry, clue.line2, 293, 53, Color{234,218,186,255});
    int secs = (int)elapsedTime;
    DrawCentered(heading, TextFormat("TIME  %02d:%02d", secs/60, secs%60), 402, 28, Color{216,193,154,255});
    DrawCentered(heading, TextFormat("HINTS USED  %d", hintsUsed), 440, 28, Color{216,193,154,255});
    if (inspectButtonLoaded) DrawSprite(inspectButtonTexture, InspectButton(currentLevel));
    else DrawLabelButton(InspectButton(currentLevel), "INSPECT", regular);
    if (currentLevel == TOTAL_LEVELS) {
        if (finishButtonTexture.id) DrawSprite(finishButtonTexture, NextButton(currentLevel));
        else DrawLabelButton(NextButton(currentLevel), "FINISH", regular);
    } else {
        if (nextButtonLoaded) DrawSprite(nextButtonTexture, NextButton(currentLevel));
        else DrawLabelButton(NextButton(currentLevel), "NEXT", regular);
    }
    if (menuButtonTexture.id) DrawSprite(menuButtonTexture, MenuButton(currentLevel));
    else DrawLabelButton(MenuButton(currentLevel), "MENU", regular);
}

void Game::DrawInspectScreen() {
    ClearBackground({22, 16, 13, 255});
    Rectangle view = InspectViewArea();
    DrawRectangleRec({view.x - 3, view.y - 3, view.width + 6, view.height + 6},
                     Color{75, 51, 37, 255});
    DrawRectangleRec(view, Color{12, 9, 8, 255});

    Font regular = fontLoaded ? dialogueFont : GetFontDefault();
    Font heading = headingLoaded ? headingFont : GetFontDefault();
    DrawCentered(heading, TextFormat("CASE %02d - EVIDENCE", currentLevel), 14,
                 27, Color{224, 184, 90, 255});

    if (inspectLoaded) {
        float scale = view.width / inspectTexture.width;
        if (inspectTexture.height * scale > view.height)
            scale = view.height / inspectTexture.height;
        float w = inspectTexture.width * scale;
        float h = inspectTexture.height * scale;
        Rectangle fitted = {view.x + (view.width - w) / 2,
                            view.y + (view.height - h) / 2, w, h};

        Vector2 mouse = GetMousePosition();
        bool magnifying = IsMouseButtonDown(MOUSE_BUTTON_LEFT) &&
                          CheckCollisionPointRec(mouse, fitted);
        float screenScale = GetScreenWidth() / (float)SCREEN_WIDTH;
        float sh = GetScreenHeight() / (float)SCREEN_HEIGHT;
        if (sh < screenScale) screenScale = sh;
        float ox = (GetScreenWidth() - SCREEN_WIDTH * screenScale) / 2.0f;
        float oy = (GetScreenHeight() - SCREEN_HEIGHT * screenScale) / 2.0f;
        BeginScissorMode((int)(view.x * screenScale + ox), (int)(view.y * screenScale + oy),
                         (int)(view.width * screenScale), (int)(view.height * screenScale));
        if (magnifying) {
            // Keep the source pixel beneath the cursor while enlarging the evidence.
            const float zoom = 2.7f;
            float u = (mouse.x - fitted.x) / fitted.width;
            float v = (mouse.y - fitted.y) / fitted.height;
            Rectangle enlarged = {
                mouse.x - u * w * zoom,
                mouse.y - v * h * zoom,
                w * zoom, h * zoom
            };
            DrawTexturePro(inspectTexture,
                           {0, 0, (float)inspectTexture.width, (float)inspectTexture.height},
                           enlarged, {0, 0}, 0, WHITE);
        } else {
            DrawTexturePro(inspectTexture,
                           {0, 0, (float)inspectTexture.width, (float)inspectTexture.height},
                           fitted, {0, 0}, 0, WHITE);
        }
        EndScissorMode();
    } else {
        DrawCentered(regular, "EVIDENCE IMAGE NOT FOUND", 250, 24, RAYWHITE);
    }

    Rectangle box = InspectDialogueArea();
    const DetectiveThought& thought = INSPECT_THOUGHTS[currentLevel - 1][inspectThought];
    DrawDetectiveBox(box, thought.line1, thought.line2, regular);
    DrawTextEx(regular, TextFormat("%d / 3", inspectThought + 1),
               {box.x + box.width - 82, box.y + 8}, 17, 1,
               Color{201, 154, 58, 255});
    DrawTextEx(regular, "Click dialogue or press SPACE",
               {box.x + 12, box.y + 99}, 11, 1, Fade(RAYWHITE, 0.6f));

    if (backLoaded) DrawSprite(backTexture, InspectBackButton());
    else DrawLabelButton(InspectBackButton(), "BACK", regular);
    DrawCentered(regular, "Hold left click on evidence to magnify", 56, 13, Color{216,193,154,255});
}

void Game::DrawIntroScreen() {
    DrawDesk();
    Font heading = headingLoaded ? headingFont : GetFontDefault();
    Font poetry = poetryLoaded ? poetryFont : GetFontDefault();
    Font regular = fontLoaded ? dialogueFont : GetFontDefault();

    DrawCentered(heading, "LONDON, 1880", 91, 45, Color{224, 184, 90, 255});
    DrawLineEx({310, 167}, {842, 167}, 2, Fade(GOLD, 0.65f));
    DrawTypedStory(INTRO_LINES, 4, storyTime, 210, 62, 40, poetry);

    if (storyTime >= StoryDuration(INTRO_LINES, 4)) {
        if (beginButtonTexture.id) DrawSprite(beginButtonTexture, IntroContinueButton());
        else DrawLabelButton(IntroContinueButton(), "BEGIN CASE", regular);
    } else
        DrawCentered(regular, "PRESS ENTER TO REVEAL", 558, 20, Fade(RAYWHITE, 0.7f));
}

void Game::DrawEndScreen() {
    DrawDesk();
    Font heading = headingLoaded ? headingFont : GetFontDefault();
    Font poetry = poetryLoaded ? poetryFont : GetFontDefault();
    Font regular = fontLoaded ? dialogueFont : GetFontDefault();

    DrawCentered(heading, "THE END", 136, 50, Color{224, 184, 90, 255});
    DrawLineEx({350, 218}, {802, 218}, 2, Fade(GOLD, 0.65f));
    DrawTypedStory(END_LINES, 2, storyTime, 268, 74, 51, poetry);
    if (storyTime >= StoryDuration(END_LINES, 2)) {
        if (menuButtonTexture.id) DrawSprite(menuButtonTexture, EndMenuButton());
        else DrawLabelButton(EndMenuButton(), "MENU", regular);
    } else
        DrawCentered(regular, "PRESS ENTER TO REVEAL", 522, 20, Fade(RAYWHITE, 0.7f));
}

void Game::PlayButtonClick() {
    if (audioReady && clickLoaded) PlaySound(clickSound);
}

void Game::UpdateWindowScale() {
    float scale = GetScreenWidth() / (float)SCREEN_WIDTH;
    float sh = GetScreenHeight() / (float)SCREEN_HEIGHT;
    if (sh < scale) scale = sh;
    if (scale <= 0) scale = 1;
    float ox = (GetScreenWidth() - SCREEN_WIDTH * scale) * 0.5f;
    float oy = (GetScreenHeight() - SCREEN_HEIGHT * scale) * 0.5f;
    SetMouseOffset((int)-ox, (int)-oy);
    SetMouseScale(1.0f / scale, 1.0f / scale);
}

bool Game::IsOverButton() const {
    Vector2 m = GetMousePosition();
    if (CheckCollisionPointRec(m, MusicButton()) || CheckCollisionPointRec(m, FullscreenButton())) return true;
    switch (state) {
    case STATE_START:
        return menu->IsOverButton(false);
    case STATE_LEVELS: return menu->IsOverButton(true);
    case STATE_INTRO: return CheckCollisionPointRec(m, IntroContinueButton());
    case STATE_PLAY: return CheckCollisionPointRec(m, PlayBackButton()) || CheckCollisionPointRec(m, HintButton());
    case STATE_POETRY: {
        const LevelClue& clue = CLUES[currentLevel-1];
        float duration = (string(clue.line1).size()+string(clue.line2).size()+17)/28.0f;
        return poetryTime >= duration  + 2.0f && (CheckCollisionPointRec(m, InspectButton(currentLevel)) || CheckCollisionPointRec(m, NextButton(currentLevel)) || CheckCollisionPointRec(m, MenuButton(currentLevel)));
    }
    case STATE_INSPECT: return CheckCollisionPointRec(m, InspectBackButton()) || CheckCollisionPointRec(m, InspectDialogueArea());
    case STATE_END: return CheckCollisionPointRec(m, EndMenuButton());
    }
    return false;
}

void Game::DrawControls() {
    Texture2D musicIcon = musicEnabled ? musicTexture : muteTexture;
    if (musicIcon.id) DrawSprite(musicIcon, MusicButton());
    else DrawLabelButton(MusicButton(), musicEnabled ? "ON" : "OFF", dialogueFont);
    Texture2D fullIcon = fullscreen ? smallscreenTexture : fullscreenTexture;
    if (fullIcon.id) DrawSprite(fullIcon, FullscreenButton());
    else DrawLabelButton(FullscreenButton(), "F11", dialogueFont);
}

void Game::DrawCursor() {
    Vector2 mouse = GetMousePosition();

    if (state == STATE_PLAY && board &&
        board->IsHoldingPiece() && grabTexture.id) {

        DrawTextureEx(grabTexture,
            {mouse.x - grabTexture.width / 2.0f,
             mouse.y - grabTexture.height / 2.0f},
            0, 1, WHITE);

        return;
    }

    bool hover = IsOverButton();

    Texture2D tex = hover && fingerLoaded
        ? fingerTexture : glassTexture;

    if (!tex.id) tex = fingerTexture;
    if (!tex.id) return;

    if (hover)
        DrawTextureEx(tex, {mouse.x-6, mouse.y-5}, 0, 1, WHITE);
    else
        DrawTextureEx(tex, {mouse.x-12, mouse.y-12}, 0, 1, WHITE);
}

void Game::Draw() {
    BeginDrawing();
    ClearBackground(BLACK);
    float scale = GetScreenWidth() / (float)SCREEN_WIDTH;
    float sh = GetScreenHeight() / (float)SCREEN_HEIGHT;
    if (sh < scale) scale = sh;
    float dx = (GetScreenWidth() - SCREEN_WIDTH * scale) * 0.5f;
    float dy = (GetScreenHeight() - SCREEN_HEIGHT * scale) * 0.5f;
    Camera2D camera = {};
    camera.offset = {dx, dy};
    camera.target = {0, 0};
    camera.rotation = 0;
    camera.zoom = scale;
    BeginMode2D(camera);
    switch (state) {
    case STATE_START: menu->DrawStart(); break;
    case STATE_INTRO: DrawIntroScreen(); break;
    case STATE_LEVELS: menu->DrawLevels(); break;
    case STATE_PLAY: DrawGameScreen(); break;
    case STATE_POETRY: DrawPoetryScreen(); break;
    case STATE_INSPECT: DrawInspectScreen(); break;
    case STATE_END: DrawEndScreen(); break;
    }
    DrawControls();
    DrawCursor();
    EndMode2D();
    EndDrawing();
}