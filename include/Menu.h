#ifndef MENU_H
#define MENU_H

#include "raylib.h"

enum class MenuAction {
    NONE,
    PLAY,
    OPEN_LEVELS,
    SELECT_LEVEL,
    BACK,
    QUIT
};

// One level on the detective board. The chain of 'next' pointers IS the thread.
struct LevelNode {
    int number;          // 1..6
    bool unlocked;
    bool completed;
    Vector2 pos;         // centre of the circle on screen
    LevelNode* next;     // the following level (nullptr for the last)
};

class Menu {
public:
    Menu(const char* backgroundPath);
    ~Menu();

    Menu(const Menu&) = delete;
    Menu& operator=(const Menu&) = delete;

    MenuAction UpdateStart();
    void DrawStart() const;

    MenuAction UpdateLevels();
    void DrawLevels() const;

    bool IsOverButton(bool levels) const;
    int GetChosenLevel() const;        // valid after UpdateLevels returns SELECT_LEVEL
    void CompleteLevel(int level);     // marks it solved and unlocks the next node
    int HighestUnlocked() const;
    bool IntroSeen() const;
    void MarkIntroSeen();       // walks the list to the last unlocked node

    static constexpr int LEVEL_COUNT = 6;

private:
    void DrawBackground() const;
    void BuildLevelList();
    LevelNode* FindLevel(int number) const;

    Texture2D background;
    bool loaded;
    LevelNode* head;                   // linked list of levels
    int chosenLevel;
    bool introSeen;
    Texture2D playSprite;
    Texture2D levelsSprite;
    Texture2D backSprite;
    Texture2D tileTexture;
    Font titleFont;
    Font menuFont;
    bool titleLoaded;
    void SaveProgress() const;
    void LoadProgress();
};

#endif
