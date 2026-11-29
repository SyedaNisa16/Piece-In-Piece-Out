THE SUMMARY:
Piece In Piece Out is a 2D story-driven detective jigsaw puzzle game developed in C++ using raylib, set in Victorian London in 1880. It combines pixel-art environments with realistic vintage evidence. The player discovers a box of torn documents and reconstructs six pieces of evidence to uncover the truth behind five murders on Baker Street.

The six levels are: 1. Newspaper reporting five murdered men in 1880, 2. Photograph of Eleanor Hartwell, 3. Map showing the planned murder locations, 4. Gun receipt purchased before the murders, 5. Police report from 1874 revealing Eleanor's murder and five implicated men who escaped punishment, and 6. Confession letter revealing that Edward Hartwell killed the five men to avenge his mother. The ending asks, "Was it justice or revenge?"

The final game flow is START → INTRO → GAME → POETRY → NEXT LEVEL, with LEVELS accessible from START, INSPECT accessible from POETRY, and END after Level 6. PLAY continues the latest unlocked level, or starts the INTRO if no level has been played. The INTRO and POETRY screens display text using a typewriter animation. After solving a puzzle, POETRY shows the level's couplet, completion time, hints used, and INSPECT, NEXT and MENU buttons. INSPECT shows the completed document against a dark background, allows hold-click magnification, and displays detective observations in a dialogue box. BACK returns to POETRY. Progress is saved so unlocked levels can be replayed. There are no scores or stars.

The reusable puzzle system divides each evidence image into 16 torn pieces, shuffles them, and allows dragging, snapping and joining them on a board. A 2D array tracks puzzle positions and the game completes when all pieces are correctly arranged. The project uses manually implemented DSA structures including a linked list for level selection, a graph for connected puzzle pieces with BFS/DFS, and a stack for hints. The existing puzzle logic should be preserved.

The game targets a 1152x648 virtual canvas (16:9). Pixel-art backgrounds are designed at 384x216 and scaled 3x. Evidence images keep their original aspect ratios and remain high-resolution for reading. The gameplay screen has a large centered board, loose fragments on both sides, controls across the top, a centered case heading, a timer on the left and a wooden dialogue box beneath it. The visual theme uses dark walnut, brass gold, burgundy and parchment. Gameplay has a wooden desk background, while START and LEVELS use an investigation-board background.

The UI uses pixel-art PNG buttons for PLAY, LEVELS, BACK, NEXT, INSPECT, HINT, FULLSCREEN and MUSIC/MUTE, generally scaled 3x. Custom cursors are glass.png (32x32) and finger.png (48x45). Fonts are Pixelta for case headings, PixelatedElegance for dialogue, BirchLeaf for poetry and HeinzHeinrich for the title, with Cairopixel available as an extra. Audio includes menu music and click effects.

The project uses assets/ for backgrounds, evidence, UI, fonts, cursors and audio; include/ for headers; src/ for C++ files; saves/ for progress; and build/ for compiled files. Main modules are Game, Menu, Puzzle, DSA, Hint, Audio and UI. The same puzzle system serves all six levels, with evidence and dialogue changing per level.
FILE SYSTEM:
Piece-In-Piece-Out/
│
├── .vscode/
│   ├── launch.json
│   ├── c_cpp_properties.json
│   └── tasks.json
├── assets/
│   ├── backgrounds/
            ├── tile.png (1672x818)
│   │
│   ├── evidence/
│   │   ├── level_1.png (2200x1600)
│   │   ├── level_2.png (923x1084)
│   │   ├── level_3.png (1024x800)
│   │   ├── level_4.png (1920x1194)
│   │   ├── level_5.png (2582x2948)
│   │   └── level_6.png (2582x2958)
│   │
│   ├── ui/
│   │   ├── back.png (42x18)
│   │   ├── begin.png (47x18)
│   │   ├── finish.png (51x18)
│   │   ├── fullscreen.png (16x16)
│   │   ├── hint.png (16x16)
│   │   ├── inspect.png (51x18)
│   │   ├── level.png (54x18)
│   │   ├── menu.png (42x18)
│   │   ├── music.png (16x16)
│   │   ├── mute.png (16x16)
│   │   ├── next.png (42x18)
│   │   ├── play.png (54x20)
│   │   └── smallscreen.png (16x16)
│   ├── fonts/
│   │   ├── Pixelta.ttf  #headings and numbers
│   │   ├── PixelatedElegance.ttf  #for dialogues
│   │   ├── BirchLeaf.ttf  #for poetry
│   │   ├── HeinzHeinrich-Regular.otf #For Game title
│   │   └── Cairopixel.ttf
│   ├── cursor/
│   │   ├── glass.png (60x56)
        ├── grab.png (50x50)
│   │   └── finger.png (48x45)
│   │
│   └── audio/
│       ├── start_page_Sherlock_Holmes_zimmer.mp3
│       └── click.mp3
├── include/
│   ├── DSA.h
│   ├── Game.h
│   ├── Hint.h
│   ├── Menu.h
│   ├── Puzzle.h
│   └── UI.h
├── src/
│   ├── DSA.cpp
│   ├── Game.cpp
│   ├── Hint.cpp
│   ├── main.cpp
│   ├── Menu.cpp
│   ├── Puzzle.cpp
│   └── UI.cpp
├── saves/
│   └── progress.txt
├── build/
├── .gitignore
├── buildhelp.txt
├── readme.md
├── dump.txt
└── codedump.bat

Game virtual canvas: 1152x648 (default)
Pixel-Art background: 384x216

