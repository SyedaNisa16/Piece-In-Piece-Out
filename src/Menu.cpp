#include <fstream>
#include "Menu.h"
#include <cmath>

static constexpr float LEVEL_RADIUS = 56.0f;

// ---------- layout helpers ----------

static Rectangle PlayButton() {
    const float w = 270, h = 100;
    return {576 - w / 2, 345, w, h};
}

static Rectangle LevelsButton() {
    const float w = 216, h = 72;
    return {576 - w / 2, 465, w, h};
}

static Rectangle BackButton() {
    return { 30, 648 - 80.0f, 140, 48 };
}

static bool Hovered(Rectangle r) { return CheckCollisionPointRec(GetMousePosition(), r); }
static bool Clicked(Rectangle r) { return Hovered(r) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON); }

static void DrawCentredText(Font font, const char* text, Rectangle r, int size, Color color) {
    Vector2 sz = MeasureTextEx(font,text,(float)size,1);
    if (sz.x > r.width) { size = (int)(size*r.width/sz.x); sz = MeasureTextEx(font,text,(float)size,1); }
    Vector2 pos = {r.x+(r.width-sz.x)/2,r.y+(r.height-sz.y)/2};
    DrawTextEx(font,text,{pos.x+2,pos.y+2},(float)size,1,Fade(BLACK,0.65f));
    DrawTextEx(font,text,pos,(float)size,1,color);
}
static void DrawButton(Rectangle r, const char* label, Font font) {
    DrawRectangleRounded(r,0.2f,5,Color{201,154,58,255});
    DrawCentredText(font,label,r,26,Color{40,25,10,255});
}

// A thread pinned between two points. It sags a little in the middle like real string.
static void DrawThread(Vector2 a, Vector2 b, Color color, float thickness) {
    const int segments = 24;
    const float sag = 28.0f;
    Vector2 prev = a;
    for (int i = 1; i <= segments; i++) {
        float t = (float)i / segments;
        Vector2 p = { a.x + (b.x - a.x) * t,
                      a.y + (b.y - a.y) * t + sinf(3.14159265f * t) * sag };
        DrawLineEx(prev, p, thickness, color);
        prev = p;
    }
}

// ---------- Menu ----------

Menu::Menu(const char* backgroundPath)
    : background{}, loaded(false), head(nullptr), chosenLevel(1), introSeen(false),
      playSprite{}, levelsSprite{}, backSprite{}, titleFont{}, titleLoaded(false) {
    background = LoadTexture(backgroundPath);
    loaded = background.id != 0;
    BuildLevelList();
    LoadProgress();
    playSprite = LoadTexture("assets/ui/play.png");
    tileTexture = LoadTexture("assets/backgrounds/tile.png");
    SetTextureFilter(tileTexture, TEXTURE_FILTER_BILINEAR);
    levelsSprite = LoadTexture("assets/ui/level.png");
    backSprite = LoadTexture("assets/ui/back.png");
    if (playSprite.id) SetTextureFilter(playSprite, TEXTURE_FILTER_POINT);
    if (levelsSprite.id) SetTextureFilter(levelsSprite, TEXTURE_FILTER_POINT);
    if (backSprite.id) SetTextureFilter(backSprite, TEXTURE_FILTER_POINT);
    titleFont = LoadFontEx("assets/fonts/HeinzHeinrich-Regular.otf", 70, nullptr, 0);
    titleLoaded = titleFont.texture.id != 0;
    if (titleLoaded) SetTextureFilter(titleFont.texture, TEXTURE_FILTER_POINT);
    menuFont = LoadFontEx("assets/fonts/Pixelta.ttf", 60, nullptr, 0);
    SetTextureFilter(menuFont.texture, TEXTURE_FILTER_POINT);
}

Menu::~Menu() {
    if (loaded) UnloadTexture(background);
    if (playSprite.id) UnloadTexture(playSprite);
    if (levelsSprite.id) UnloadTexture(levelsSprite);
    if (backSprite.id) UnloadTexture(backSprite);
    if (titleLoaded) UnloadFont(titleFont);
    if (tileTexture.id) UnloadTexture(tileTexture);
    UnloadFont(menuFont);
    while (head) {                      // free the linked list
        LevelNode* next = head->next;
        delete head;
        head = next;
    }
}

// Builds level 1 -> 2 -> ... -> 6, appending each node at the tail.
void Menu::BuildLevelList() {
    const float w = 1152.0f;
    const float h = 648.0f;
    const float startX = w * 0.14f, endX = w * 0.86f;
    const float step = (endX - startX) / (LEVEL_COUNT - 1);

    LevelNode* tail = nullptr;
    for (int i = 0; i < LEVEL_COUNT; i++) {
        LevelNode* n = new LevelNode();
        n->number = i + 1;
        n->unlocked = (i == 0);                          // only level 1 starts open
        n->completed = false;
        n->pos = { startX + i * step, h * ((i % 2 == 0) ? 0.42f : 0.66f) };   // zigzag
        n->next = nullptr;
        if (!head) head = n; else tail->next = n;
        tail = n;
    }
}

LevelNode* Menu::FindLevel(int number) const {
    for (LevelNode* n = head; n; n = n->next)
        if (n->number == number) return n;
    return nullptr;
}

void Menu::CompleteLevel(int level) {
    LevelNode* n = FindLevel(level);
    if (!n) return;
    n->completed = true;
    if (n->next) n->next->unlocked = true;               // follow the thread to the next level
    SaveProgress();
}

int Menu::HighestUnlocked() const {
    int best = 1;
    for (LevelNode* n = head; n && n->unlocked; n = n->next) best = n->number;
    return best;
}

int Menu::GetChosenLevel() const { return chosenLevel; }

bool Menu::IntroSeen() const { return introSeen; }

void Menu::MarkIntroSeen() {
    if (!introSeen) { introSeen = true; SaveProgress(); }
}

void Menu::SaveProgress() const {
    std::ofstream out("saves/progress.txt");
    if (!out) return;
    out << (introSeen ? 1 : 0) << "\n";
    for (LevelNode* n = head; n; n = n->next)
        out << (n->completed ? 1 : 0) << " ";
    out << "\n";
}

void Menu::LoadProgress() {
    std::ifstream in("saves/progress.txt");
    if (!in) return;
    int intro = 0;
    if (!(in >> intro)) return;
    int flags[LEVEL_COUNT] = {};
    for (int i = 0; i < LEVEL_COUNT; i++)
        if (!(in >> flags[i])) return;
    introSeen = intro != 0;
    LevelNode* n = head;
    for (int i = 0; i < LEVEL_COUNT && n; i++, n = n->next)
        n->completed = (flags[i] != 0);
    for (n = head; n && n->next; n = n->next)
        if (n->completed) n->next->unlocked = true;
}

static void DrawMenuSprite(Texture2D tex, Rectangle r) {
    float scale = r.width / tex.width;
    if (tex.height * scale > r.height) scale = r.height / tex.height;
    float w = tex.width * scale, h = tex.height * scale;
    Rectangle dst = {r.x+(r.width-w)/2,r.y+(r.height-h)/2,w,h};
    DrawTexturePro(tex, {0,0,(float)tex.width,(float)tex.height},dst,{0,0},0,WHITE);
}

static void DrawAnimatedButton(Texture2D tex, Rectangle r, float& anim) {
    bool hover = Hovered(r);
    float target = hover ? 1.0f : 0.0f;
    // Smooth animation
    anim += (target - anim) * fminf(GetFrameTime() * 12.0f, 1.0f);
    float scale = 1.0f + anim * 0.05f;
    float lift = anim * 5.0f;
    Rectangle src = {
        0, 0, (float)tex.width, (float)tex.height
    };
    Rectangle dst = {
        r.x - (r.width * scale - r.width) / 2,
        r.y - (r.height * scale - r.height) / 2 - lift,
        r.width * scale,
        r.height * scale
    };
    Rectangle shadow = {
        dst.x - 5 - anim * 2,
        dst.y + 7 + anim * 6,
        dst.width,
        dst.height
    };
    // Dark shadow
    DrawTexturePro(tex, src, shadow, {0, 0}, 0,
                   Color{25, 10, 5, 230});
    // Main button
    DrawTexturePro(tex, src, dst, {0, 0}, 0, WHITE);
}

void Menu::DrawBackground() const {
    if (loaded) {
        DrawTexturePro(background,
                       { 0, 0, (float)background.width, (float)background.height },
                       { 0, 0, 1152.0f, 648.0f },
                       { 0, 0 }, 0.0f, WHITE);
        DrawRectangle(0, 0, 1152, 648, Fade(BLACK, 0.45f));
    } else {
        ClearBackground(DARKBROWN);
    }
}

// ----- start page -----

MenuAction Menu::UpdateStart() {
    if (Clicked(PlayButton()))   return MenuAction::PLAY;
    if (Clicked(LevelsButton())) return MenuAction::OPEN_LEVELS;
    if (IsKeyPressed(KEY_ESCAPE)) return MenuAction::QUIT;
    return MenuAction::NONE;
}

void Menu::DrawStart() const {
    //DrawBackground();
    static float offset = 0.0f;

    if (tileTexture.id) {
        float speed = 12.0f;
        float width = 1152.0f;
        float height = width * tileTexture.height / tileTexture.width;

        offset += speed * GetFrameTime();

        if (offset >= height)
            offset -= height;

        ClearBackground(BLACK);

        for (float y = -offset; y < 648; y += height) {
            DrawTexturePro(
                tileTexture,
                {0, 0, (float)tileTexture.width, (float)tileTexture.height},
                {0, y, width, height},
                {0, 0}, 0, WHITE
            );
        }

        DrawRectangle(0, 0, 1152, 648, Fade(BLACK, 0.15f));
    }
    else {
        DrawBackground();
    }
    Font title = titleLoaded ? titleFont : menuFont;

    Color shadow = {48, 22, 12, 210};
    Color gold = {224, 184, 90, 255};

    // Shadows
    DrawCentredText(title, "Piece In", {114,72,790,118}, 176, shadow);
    DrawCentredText(title, "Piece Out", {234,188,790,118}, 176, shadow);

    // Original title
    DrawCentredText(title, "Piece In", {120,64,790,118}, 176, gold);
    DrawCentredText(title, "Piece Out", {240,180,790,118}, 176, gold);
    
    static float playAnim = 0.0f;
    static float levelAnim = 0.0f;

    if (playSprite.id)
        DrawAnimatedButton(playSprite, PlayButton(), playAnim);
    else
        DrawButton(PlayButton(), "PLAY", menuFont);

    if (levelsSprite.id)
        DrawAnimatedButton(levelsSprite, LevelsButton(), levelAnim);
    else
        DrawButton(LevelsButton(), "LEVELS", menuFont);
}
bool Menu::IsOverButton(bool levels) const {
    if (!levels) return Hovered(PlayButton()) || Hovered(LevelsButton());
    if (Hovered(BackButton())) return true;
    for (LevelNode* n = head; n; n = n->next)
        if (n->unlocked && CheckCollisionPointCircle(GetMousePosition(), n->pos, LEVEL_RADIUS)) return true;
    return false;
}

// ----- level page -----

MenuAction Menu::UpdateLevels() {
    Vector2 mouse = GetMousePosition();
    for (LevelNode* n = head; n; n = n->next) {
        if (n->unlocked && CheckCollisionPointCircle(mouse, n->pos, LEVEL_RADIUS) &&
            IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            chosenLevel = n->number;
            return MenuAction::SELECT_LEVEL;
        }
    }
    if (Clicked(BackButton()) || IsKeyPressed(KEY_ESCAPE)) return MenuAction::BACK;
    return MenuAction::NONE;
}

void Menu::DrawLevels() const {
    DrawBackground();

    DrawCentredText(menuFont, "SELECT LEVEL", {0,62,1152,95}, 58, Color{224,184,90,255});

    // 1) Threads first, so the circles sit on top of them.
    //    A thread glows red once its starting level is solved; otherwise it is faint.
    for (LevelNode* n = head; n && n->next; n = n->next) {
        Vector2 shadowA = { n->pos.x + 3, n->pos.y + 5 };
        Vector2 shadowB = { n->next->pos.x + 3, n->next->pos.y + 5 };
        DrawThread(shadowA, shadowB, Fade(BLACK, 0.4f), 3.0f);

        Color c = n->completed ? Color{ 190, 35, 35, 255 } : Color{ 120, 50, 50, 150 };
        DrawThread(n->pos, n->next->pos, c, 3.0f);
    }

    // 2) Circles (pinned photos on the board).
    Vector2 mouse = GetMousePosition();
    for (LevelNode* n = head; n; n = n->next) {
        bool hover = n->unlocked && CheckCollisionPointCircle(mouse, n->pos, LEVEL_RADIUS);
        float r = hover ? LEVEL_RADIUS + 4 : LEVEL_RADIUS;

        DrawCircleV({ n->pos.x + 4, n->pos.y + 6 }, r, Fade(BLACK, 0.45f));   // drop shadow

        Color fill, ring, text;
        if (!n->unlocked) {
            fill = Color{ 40, 30, 25, 235 };
            ring = Fade(GRAY, 0.6f);
            text = Fade(GRAY, 0.8f);
        } else if (n->completed) {
            fill = Color{ 120, 170, 90, 255 };
            ring = Color{ 40, 80, 30, 255 };
            text = Color{ 20, 45, 15, 255 };
        } else {
            fill = hover ? Color{ 230, 190, 80, 255 } : Color{ 200, 160, 60, 255 };
            ring = Color{ 90, 60, 20, 255 };
            text = Color{ 40, 25, 10, 255 };
        }

        DrawCircleV(n->pos, r, fill);
        DrawRing(n->pos, r - 5, r, 0, 360, 48, ring);

        const char* num = n->unlocked ? TextFormat("%d", n->number) : "?";
        DrawCentredText(menuFont, num, { n->pos.x - r, n->pos.y - r, r * 2, r * 2 }, 44, text);

        // push pin at the top of the circle
        Color pin = n->unlocked ? Color{ 200, 30, 30, 255 } : Color{ 90, 90, 90, 255 };
        DrawCircleV({ n->pos.x, n->pos.y - r + 6 }, 8, pin);
        DrawCircleV({ n->pos.x - 2, n->pos.y - r + 4 }, 3, Fade(WHITE, 0.7f));

        // caption underneath
        const char* caption = !n->unlocked ? "LOCKED" : (n->completed ? "SOLVED" : "OPEN");
        DrawCentredText(menuFont, caption, { n->pos.x - 80, n->pos.y + r + 8, 160, 24 }, 20,
                        n->unlocked ? RAYWHITE : Fade(GRAY, 0.8f));
    }

    if (backSprite.id) {
        Rectangle r = BackButton();
        DrawMenuSprite(backSprite, {r.x, r.y-3, 126, 54});
    } else DrawButton(BackButton(), "BACK", menuFont);
}