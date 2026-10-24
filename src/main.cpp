#include "raylib.h"
#include <iostream>
#include <string>
using namespace std;

int main(){
    InitWindow(1080,720,"game");

    while(!WindowShouldClose()){
        BeginDrawing();
        ClearBackground(WHITE);
        DrawText("Happiest Birthday Rubas Mustafa", 0, 0, 50, PURPLE);
        

        EndDrawing();

    }


    return 0;
}
 