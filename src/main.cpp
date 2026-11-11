#include "raylib.h"
#include <iostream>
#include <vector>
#include <ctime>
#include <algorithm>
using namespace std;

const int COLS = 4;
const int ROWS = 4;

// One puzzle piece = one node of our data structure.
struct PuzzlePiece {
    int id;              // 0..15, numbered row by row (never changes)

    Rectangle source;    // which part of the image this piece shows
    Vector2 position;    // where it is drawn on screen

    // ANSWER KEY: which piece SHOULD be on each side (-1 = nothing there).
    int correctUp;
    int correctDown;
    int correctLeft;
    int correctRight;

    // ATTACHED LINKS: which piece is actually attached on each side.
    int up;
    int down;
    int left;
    int right;
};

// Fisher-Yates shuffle: puts the pieces into the tray in random order.
// Note: pieces[i].id == i, so pieces[order[slot]] is the piece with that id.
void ShufflePieces(vector<PuzzlePiece>& pieces, int trayX, int trayY, int cell){
    int n = (int)pieces.size();

    // Step 1: array of ids [0, 1, 2, ... n-1].
    vector<int> order(n);
    for(int i = 0; i < n; i++){
        order[i] = i;
    }

    // Step 2: Fisher-Yates. Go from the end, swap with a random earlier spot.
    for(int i = n - 1; i > 0; i--){
        int j = GetRandomValue(0, i);   // random index from 0 to i (inclusive)
        swap(order[i], order[j]);
    }

    // Step 3: slot s of the tray gets the piece whose id is order[s].
    for(int slot = 0; slot < n; slot++){
        PuzzlePiece& p = pieces[order[slot]];

        p.position.x = (float)(trayX + (slot % COLS) * cell);
        p.position.y = (float)(trayY + (slot / COLS) * cell);

        // A fresh shuffle means nothing is attached anymore.
        p.up = -1;
        p.down = -1;
        p.left = -1;
        p.right = -1;
    }
}

int main(){

    const int SCREEN_W = 1080;
    const int SCREEN_H = 720;

    InitWindow(SCREEN_W, SCREEN_H, "Happy Birthday Rubas");

    // Different shuffle on every run.
    SetRandomSeed((unsigned int)time(NULL));

    const char* imagePath = "assets/pleasework.png";
    Texture2D picture = LoadTexture(imagePath);

    if(picture.id == 0){
        cout << "Image failed to load!" << endl;
    }
    else{
        cout << "Image loaded successfully! Size: "
             << picture.width << " x " << picture.height << endl;
    }

    // Layout: board on the left, tray on the right.
    const int BOARD_X = 40;
    const int BOARD_Y = 100;
    const int TRAY_X  = 560;
    const int TRAY_Y  = 100;
    const int CELL    = 120;   // tray slot size (pieces are at most 112 px)

    vector<PuzzlePiece> pieces;

    if(picture.id != 0){
        for(int row = 0; row < ROWS; row++){
            for(int col = 0; col < COLS; col++){

                int left   = col * picture.width / COLS;
                int right  = (col + 1) * picture.width / COLS;
                int top    = row * picture.height / ROWS;
                int bottom = (row + 1) * picture.height / ROWS;

                PuzzlePiece p;

                p.id = row * COLS + col;

                p.source = {
                    (float)left,
                    (float)top,
                    (float)(right - left),
                    (float)(bottom - top)
                };

                p.position = { 0, 0 };   // set by ShufflePieces below

                p.correctLeft  = (col > 0)        ? p.id - 1    : -1;
                p.correctRight = (col < COLS - 1) ? p.id + 1    : -1;
                p.correctUp    = (row > 0)        ? p.id - COLS : -1;
                p.correctDown  = (row < ROWS - 1) ? p.id + COLS : -1;

                p.up = -1;
                p.down = -1;
                p.left = -1;
                p.right = -1;

                pieces.push_back(p);
            }
        }

        ShufflePieces(pieces, TRAY_X, TRAY_Y, CELL);
    }

    while(!WindowShouldClose()){

        // SPACE = shuffle again.
        if(IsKeyPressed(KEY_SPACE)){
            ShufflePieces(pieces, TRAY_X, TRAY_Y, CELL);
        }

        BeginDrawing();
        ClearBackground(WHITE);

        DrawText("Happy Birthday Rubas   (SPACE = reshuffle)", 20, 20, 30, PURPLE);

        if(picture.id != 0){

            // Empty board outline, where the puzzle will be assembled.
            DrawRectangleLines(BOARD_X, BOARD_Y, picture.width, picture.height, LIGHTGRAY);

            for(size_t i = 0; i < pieces.size(); i++){
                PuzzlePiece& p = pieces[i];

                DrawTextureRec(picture, p.source, p.position, WHITE);

                DrawRectangleLines((int)p.position.x, (int)p.position.y,
                                   (int)p.source.width, (int)p.source.height, BLACK);

                DrawText(TextFormat("%d", p.id),
                         (int)p.position.x + 5, (int)p.position.y + 5, 20, RED);
            }
        }
        else{
            DrawText("Image failed to load!", 100, 150, 25, RED);
        }

        EndDrawing();
    }

    if(picture.id != 0){
        UnloadTexture(picture);
    }

    CloseWindow();
    return 0;
}