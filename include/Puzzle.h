#ifndef PUZZLE_H
#define PUZZLE_H

#include "raylib.h"
#include "DSA.h"
#include <vector>

// One fragment of the evidence image.
// Geometry is stored in LOCAL coordinates: the piece's own corner is (0,0).
class PuzzlePiece {
public:
    int id;                       // 0..15, also its index in the master array
    int row, col;                 // where the piece belongs in the 4x4 grid
    Vector2 pos;                  // current screen position of the local origin
    Vector2 home;                 // where the origin belongs in the solved picture

    std::vector<Vector2> verts;   // outline points (local coordinates)
    std::vector<Vector2> uvs;     // matching image coordinates, each 0..1
    std::vector<int> tris;        // triangles: every 3 numbers index into verts/uvs

    PuzzlePiece();
    void Draw(const Texture2D& tex) const;
    void DrawOutline(Color color, float thickness) const;

    // Point-in-polygon test (ray casting). 'point' is in SCREEN coordinates.
    bool Contains(Vector2 point) const;

    // Centre of the piece in SCREEN coordinates (average of its outline points).
    Vector2 Center() const;

    // Smallest distance between this piece's outline and another piece's outline.
    // Cost: O(n * m) for polygons with n and m vertices.
    float BoundaryDistance(const PuzzlePiece& other) const;
};

// The ONLY class that knows what shape the pieces are.
// Today: 16 rectangles. Later: torn polygons. Nothing else changes.
class PuzzleGenerator {
public:
    static const int ROWS = 4;
    static const int COLS = 4;
    static const int COUNT = 16;

    // Fills pieces[0..15] for a puzzle of size puzzleW x puzzleH.
    static void Generate(float puzzleW, float puzzleH, PuzzlePiece pieces[]);
};

// The workspace controller: owns the texture, the master array of pieces,
// the attachment graph, and the correctness check.
class PuzzleBoard {
public:
    PuzzleBoard(const char* imagePath);
    ~PuzzleBoard();

    // The board owns a texture, so copying it would free the texture twice.
    PuzzleBoard(const PuzzleBoard&) = delete;
    PuzzleBoard& operator=(const PuzzleBoard&) = delete;

    bool IsLoaded() const;
    bool IsSolved() const;
    void Update();
    void Draw();

private:
    // How good is an attachment? This is decided by the BOARD, never by the graph.
    enum EdgeKind {
        EDGE_CORRECT,      // true neighbours AND offsets match
        EDGE_MISALIGNED,   // true neighbours, but offsets differ
        EDGE_WRONG         // not neighbours in the original image
    };

    void ScatterPieces();
    void StartNextRound();
    void DrawGuide() const;         // the faint 4x4 assembly guide (visual only)
    void DrawGraph() const;         // debug view: coloured lines between attached pieces
    void DrawMiniBoard() const;     // debug view: the 4x4 board array
    void DrawSolvedBanner() const;  // "evidence restored" message

    // Correctness
    EdgeKind ClassifyEdge(int a, int b) const;
    void CountEdgeKinds(int& good, int& off, int& wrong) const;

    // Tries every piece as an anchor, finds the biggest set of pieces that share
    // the anchor's offset (pos - home), fills aligned[] and the 4x4 'board',
    // and returns the size of that set. 16 means the puzzle is solved.
    int EvaluateAlignment(bool aligned[]);
    void CheckSolved();

    // Picking and ordering
    int PickPiece(Vector2 point) const;   // topmost piece under 'point', or -1
    void BringToFront(int id);

    // Dragging
    void BeginDrag(int id, Vector2 mouse, bool wholeGroup);
    void UpdateDrag(Vector2 mouse);
    void TearOffPiece(int id);                     // remove ALL attachments of one piece
    void DropGroup();                              // snap, then attach
    void SnapDragGroup(const bool inGroup[]);      // align with a true neighbour if very close
    void AttachDragGroup(const bool inGroup[]);    // add graph edges to touching pieces

    // Tuning values (pixels)
    static constexpr float ATTACH_DISTANCE = 12.0f;   // boundaries this close => attach
    static constexpr float SNAP_DISTANCE = 20.0f;     // true neighbours this close => snap
    static constexpr float OFFSET_TOLERANCE = 4.0f;   // offsets this close => "equal"
    static constexpr float DRAG_THRESHOLD = 6.0f;     // mouse must move this far before a drag starts

    // false: plain drag pulls ONE piece out, Shift+drag moves the whole group.
    // true : plain drag moves the whole group, Shift+drag pulls ONE piece out.
    static constexpr bool DRAG_MOVES_GROUP_BY_DEFAULT = false;

    Texture2D texture;
    bool loaded;
    float puzzleW, puzzleH;                       // size of the solved picture on screen
    Rectangle guideRect;                          // where the assembly guide is drawn
    PuzzlePiece pieces[PuzzleGenerator::COUNT];   // static array: the master list
    int drawOrder[PuzzleGenerator::COUNT];        // piece IDs, back to front

    PuzzleGraph graph;                            // physical attachments (right or wrong)

    // Logical boards (2D arrays)
    int solution[PuzzleGenerator::ROWS][PuzzleGenerator::COLS];  // the answer key: never changes
    int board[PuzzleGenerator::ROWS][PuzzleGenerator::COLS];     // current arrangement, projected from the best anchor (-1 = empty)

    bool solved;          // true once the whole picture has been rebuilt
    int roundNumber;      // which case the player is on

    // Dragging state
    int selected;                                 // the clicked piece, or -1
    int dragCount;                                // how many pieces are being dragged
    int dragIds[PuzzleGenerator::COUNT];          // IDs of the dragged pieces
    Vector2 dragStartPos[PuzzleGenerator::COUNT]; // their positions when the drag began
    Vector2 dragMouseStart;                       // mouse position when the drag began
    bool dragMoved;                               // has the mouse passed DRAG_THRESHOLD?
    bool dragWholeGroup;                          // true: group drag, false: single piece

    bool showGraph;                               // toggled with G
};

#endif