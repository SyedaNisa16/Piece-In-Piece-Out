#ifndef HINT_H
#define HINT_H

#include "raylib.h"
#include "Puzzle.h"

// Array-based stack of piece IDs. Last pushed = first popped.
class HintStack {
public:
    static constexpr int CAPACITY = PuzzleGenerator::COUNT;

    HintStack();
    bool Push(int id);        // false if full
    int Pop();                // -1 if empty
    int Peek() const;         // -1 if empty
    bool IsEmpty() const;
    bool IsFull() const;
    int Size() const;
    void Clear();

private:
    int items[CAPACITY];
    int top;                  // index of the top item, -1 when empty
};

class Hint {
public:
    Hint();

    void Reset();                           // call when a level loads
    bool Request(const PuzzleBoard& board); // pops a piece and starts showing it
    void Update(const PuzzleBoard& board);  // runs the display timer
    void Draw(const PuzzleBoard& board) const;  // overlay + HINT button
    bool ButtonClicked() const;
    int HintsUsed() const;

private:
    static Rectangle Button();

    static constexpr float HINT_SECONDS = 4.0f;
    static constexpr int MAX_HINTS = 3;     // hints allowed per level
    int pieces[PuzzleGenerator::COUNT];     // the array: every piece ID
    HintStack stack;                        // the stack built from that array
    int activePiece;                        // piece currently highlighted, -1 = none
    float timeLeft;
        int hintsLeft;                          // hints the player can still use
};

#endif
