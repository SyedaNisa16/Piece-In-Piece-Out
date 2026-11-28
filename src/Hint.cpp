#include "Hint.h"
#include <cmath>

// ---------------- HintStack ----------------

HintStack::HintStack() : top(-1) {
    for (int i = 0; i < CAPACITY; i++) items[i] = -1;
}

bool HintStack::Push(int id) {
    if (IsFull()) return false;
    items[++top] = id;
    return true;
}

int HintStack::Pop() {
    if (IsEmpty()) return -1;
    return items[top--];
}

int HintStack::Peek() const { return IsEmpty() ? -1 : items[top]; }
bool HintStack::IsEmpty() const { return top == -1; }
bool HintStack::IsFull() const { return top == CAPACITY - 1; }
int HintStack::Size() const { return top + 1; }
void HintStack::Clear() { top = -1; }

// ---------------- Hint ----------------

Hint::Hint() : activePiece(-1), timeLeft(0.0f), hintsLeft(MAX_HINTS) {
        for (int i = 0; i < PuzzleGenerator::COUNT; i++) pieces[i] = i;
}

void Hint::Reset() {
    stack.Clear();
    activePiece = -1;
    timeLeft = 0.0f;
    hintsLeft = MAX_HINTS;
    // 1) Array of all piece IDs.
    for (int i = 0; i < PuzzleGenerator::COUNT; i++) pieces[i] = i;

    // 2) Shuffle it (Fisher-Yates) so hints come in a random order.
    for (int i = PuzzleGenerator::COUNT - 1; i > 0; i--) {
        int j = GetRandomValue(0, i);
        int tmp = pieces[i];
        pieces[i] = pieces[j];
        pieces[j] = tmp;
    }

    // 3) Push every ID onto the stack.
    for (int i = 0; i < PuzzleGenerator::COUNT; i++) stack.Push(pieces[i]);
}

bool Hint::Request(const PuzzleBoard& board) {
    if (board.IsSolved()) return false;
    if (hintsLeft <= 0) return false;
    // Pop until we find a piece that still needs help.
    while (!stack.IsEmpty()) {
        int id = stack.Pop();
        if (board.IsPieceInSlot(id)) continue;   // already placed: discard, try the next
        activePiece = id;
        timeLeft = HINT_SECONDS;
                hintsLeft--;                 // only count hints that were really shown

        return true;
    }
    return false;                                // stack empty: no hints left
}

void Hint::Update(const PuzzleBoard& board) {
    if (activePiece == -1) return;
    timeLeft -= GetFrameTime();
    if (timeLeft <= 0.0f || board.IsPieceInSlot(activePiece)) {   // expired, or player placed it
        activePiece = -1;
        timeLeft = 0.0f;
    }
}

Rectangle Hint::Button() {
    return { GetScreenWidth() - 300.0f, 40.0f, 130.0f, 40.0f };
}

bool Hint::ButtonClicked() const {
    return IsMouseButtonPressed(MOUSE_LEFT_BUTTON) &&
           CheckCollisionPointRec(GetMousePosition(), Button());
}

void Hint::Draw(const PuzzleBoard& board) const {
    // ---- the highlight ----
    if (activePiece != -1 && !board.IsSolved()) {
        float fade = (timeLeft < 0.5f) ? timeLeft / 0.5f : 1.0f;
        float pulse = 0.5f + 0.5f * sinf((float)GetTime() * 6.0f);

        Rectangle piece = board.PieceRect(activePiece);
        Rectangle slot = board.SlotRect(activePiece);

        // Slot on the evidence board
        DrawRectangleRec(slot, Fade(GOLD, (0.12f + 0.18f * pulse) * fade));
        DrawRectangleLinesEx(slot, 4.0f, Fade(GOLD, fade));

        // The piece to move
        DrawRectangleLinesEx({ piece.x - 3, piece.y - 3, piece.width + 6, piece.height + 6 },
                             4.0f, Fade(SKYBLUE, (0.5f + 0.5f * pulse) * fade));
        DrawText("HINT", (int)piece.x, (int)piece.y - 24, 20, Fade(SKYBLUE, fade));

        // A line from the piece to where it belongs
        Vector2 from = { piece.x + piece.width / 2, piece.y + piece.height / 2 };
        Vector2 to = { slot.x + slot.width / 2, slot.y + slot.height / 2 };
        DrawLineEx(from, to, 2.0f, Fade(GOLD, 0.6f * fade));
    }

    // ---- the button ----
    Rectangle b = Button();
    bool enabled = hintsLeft > 0 && !stack.IsEmpty() && !board.IsSolved();    bool hover = enabled && CheckCollisionPointRec(GetMousePosition(), b);

    Color fill = !enabled ? Color{ 110, 100, 90, 255 }
               : hover    ? Color{ 230, 190, 80, 255 }
                          : Color{ 200, 160, 60, 255 };
    DrawRectangleRounded(b, 0.25f, 8, fill);
    DrawRectangleRoundedLinesEx(b, 0.25f, 8, 2, Color{ 90, 60, 20, 255 });

    const char* label = TextFormat("HINT (%d)", hintsLeft);    int tw = MeasureText(label, 20);
    DrawText(label, (int)(b.x + (b.width - tw) / 2), (int)(b.y + (b.height - 20) / 2), 20,
             enabled ? Color{ 40, 25, 10, 255 } : Color{ 60, 55, 50, 255 });
}