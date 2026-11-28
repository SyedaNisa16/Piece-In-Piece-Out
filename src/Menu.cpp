#include "Menu.h"
#include <cmath>

static constexpr float LEVEL_RADIUS = 56.0f;

// ---------- layout helpers ----------

static Rectangle PlayButton() {
    const float w = 280, h = 64;
    return { GetScreenWidth() / 2.0f - w / 2, 320, w, h };
}

static Rectangle LevelsButton() {
    const float w = 280, h = 64;
    return { GetScreenWidth() / 2.0f - w / 2, 410, w, h };
}

static Rectangle BackButton() {
    return { 30, GetScreenHeight() - 80.0f, 140, 48 };
}

static bool Hovered(Rectangle r) { return CheckCollisionPointRec(GetMousePosition(), r); }
static bool Clicked(Rectangle r) { return Hovered(r) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON); }

static void DrawCentredText(const char* text, Rectangle r, int size, Color color) {
    int tw = MeasureText(text, size);
    DrawText(text, (int)(r.x + (r.width - tw) / 2), (int)(r.y + (r.height - size) / 2), size, color);
}

static void DrawButton(Rectangle r, const char* label) {
    Color fill = Hovered(r) ? Color{ 230, 190, 80, 255 } : Color{ 200, 160, 60, 255 };
    DrawRectangleRounded(r, 0.25f, 8, fill);
    DrawRectangleRoundedLinesEx(r, 0.25f, 8, 3, Color{ 90, 60, 20, 255 });
    DrawCentredText(label, r, 28, Color{ 40, 25, 10, 255 });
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
    : background{}, loaded(false), head(nullptr), chosenLevel(1) {
    background = LoadTexture(backgroundPath);
    loaded = background.id != 0;
    BuildLevelList();
}

Menu::~Menu() {
    if (loaded) UnloadTexture(background);
    while (head) {                      // free the linked list
        LevelNode* next = head->next;
        delete head;
        head = next;
    }
}

// Builds level 1 -> 2 -> ... -> 6, appending each node at the tail.
void Menu::BuildLevelList() {
    const float w = (float)GetScreenWidth();
    const float h = (float)GetScreenHeight();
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
}

int Menu::HighestUnlocked() const {
    int best = 1;
    for (LevelNode* n = head; n && n->unlocked; n = n->next) best = n->number;
    return best;
}

int Menu::GetChosenLevel() const { return chosenLevel; }

void Menu::DrawBackground() const {
    if (loaded) {
        DrawTexturePro(background,
                       { 0, 0, (float)background.width, (float)background.height },
                       { 0, 0, (float)GetScreenWidth(), (float)GetScreenHeight() },
                       { 0, 0 }, 0.0f, WHITE);
        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.45f));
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
    DrawBackground();

    const char* title = "Piece-In-Piece-Out";
    int tw = MeasureText(title, 64);
    DrawText(title, (GetScreenWidth() - tw) / 2, 160, 64, RAYWHITE);

    const char* sub = "Rebuild the evidence";
    int sw = MeasureText(sub, 24);
    DrawText(sub, (GetScreenWidth() - sw) / 2, 240, 24, Fade(RAYWHITE, 0.8f));

    DrawButton(PlayButton(), "PLAY");
    DrawButton(LevelsButton(), "LEVELS");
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

    const char* title = "Select Level";
    int tw = MeasureText(title, 48);
    DrawText(title, (GetScreenWidth() - tw) / 2, 90, 48, RAYWHITE);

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
        DrawCentredText(num, { n->pos.x - r, n->pos.y - r, r * 2, r * 2 }, 44, text);

        // push pin at the top of the circle
        Color pin = n->unlocked ? Color{ 200, 30, 30, 255 } : Color{ 90, 90, 90, 255 };
        DrawCircleV({ n->pos.x, n->pos.y - r + 6 }, 8, pin);
        DrawCircleV({ n->pos.x - 2, n->pos.y - r + 4 }, 3, Fade(WHITE, 0.7f));

        // caption underneath
        const char* caption = !n->unlocked ? "LOCKED" : (n->completed ? "SOLVED" : "OPEN");
        DrawCentredText(caption, { n->pos.x - 80, n->pos.y + r + 8, 160, 24 }, 20,
                        n->unlocked ? RAYWHITE : Fade(GRAY, 0.8f));
    }

    DrawButton(BackButton(), "BACK");
}