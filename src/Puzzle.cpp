#include "Puzzle.h"
#include "rlgl.h"
#include <cmath>
#include <cstdlib>
#include <ctime>

// ---------------- helpers (only used in this file) ----------------

// Shortest distance from point p to the line SEGMENT a-b.
static float PointSegmentDistance(Vector2 p, Vector2 a, Vector2 b) {
    float abx = b.x - a.x, aby = b.y - a.y;
    float lenSq = abx * abx + aby * aby;

    // t says where the closest point lies along the segment: 0 = at a, 1 = at b.
    float t = 0.0f;
    if (lenSq > 0.0f) {
        t = ((p.x - a.x) * abx + (p.y - a.y) * aby) / lenSq;
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;
    }
    float cx = a.x + t * abx;
    float cy = a.y + t * aby;
    float dx = p.x - cx, dy = p.y - cy;
    return std::sqrt(dx * dx + dy * dy);
}

// Smallest distance from any vertex of 'v' to any edge of 'e'.
static float MinVertexToEdgeDistance(const PuzzlePiece& v, const PuzzlePiece& e) {
    float best = 1.0e9f;
    size_t n = v.verts.size();
    size_t m = e.verts.size();

    for (size_t i = 0; i < n; i++) {
        Vector2 p = {v.pos.x + v.verts[i].x, v.pos.y + v.verts[i].y};
        for (size_t j = 0; j < m; j++) {
            const Vector2& a0 = e.verts[j];
            const Vector2& b0 = e.verts[(j + 1) % m];
            Vector2 a = {e.pos.x + a0.x, e.pos.y + a0.y};
            Vector2 b = {e.pos.x + b0.x, e.pos.y + b0.y};
            float d = PointSegmentDistance(p, a, b);
            if (d < best) best = d;
        }
    }
    return best;
}

// How far apart are the OFFSETS (pos - home) of two pieces?
// 0 means the two pieces are placed exactly as they are in the original image.
static float OffsetDistance(const PuzzlePiece& a, const PuzzlePiece& b) {
    float dx = (a.pos.x - a.home.x) - (b.pos.x - b.home.x);
    float dy = (a.pos.y - a.home.y) - (b.pos.y - b.home.y);
    return std::sqrt(dx * dx + dy * dy);
}

// ---------------- PuzzlePiece ----------------

PuzzlePiece::PuzzlePiece() : id(0), row(0), col(0) {
    pos = {0.0f, 0.0f};
    home = {0.0f, 0.0f};
}

void PuzzlePiece::Draw(const Texture2D& tex) const {
    // 1. Draw the image fragment as textured triangles.
    rlSetTexture(tex.id);
    rlBegin(RL_TRIANGLES);
    rlColor4ub(255, 255, 255, 255);
    for (size_t i = 0; i < tris.size(); i++) {
        int idx = tris[i];
        rlTexCoord2f(uvs[idx].x, uvs[idx].y);
        rlVertex2f(pos.x + verts[idx].x, pos.y + verts[idx].y);
    }
    rlEnd();
    rlSetTexture(0);

    // 2. Thin outline so the pieces are easy to see.
    DrawOutline(Fade(BLACK, 0.7f), 1.0f);
}

void PuzzlePiece::DrawOutline(Color color, float thickness) const {
    size_t n = verts.size();
    for (size_t i = 0; i < n; i++) {
        const Vector2& a = verts[i];
        const Vector2& b = verts[(i + 1) % n];   // wraps from the last vertex back to the first
        DrawLineEx({pos.x + a.x, pos.y + a.y},
                   {pos.x + b.x, pos.y + b.y},
                   thickness, color);
    }
}

bool PuzzlePiece::Contains(Vector2 point) const {
    // Convert the point from screen coordinates to this piece's local coordinates.
    float px = point.x - pos.x;
    float py = point.y - pos.y;

    bool inside = false;
    size_t n = verts.size();

    // For every edge (verts[j] -> verts[i]), where j is the PREVIOUS vertex.
    for (size_t i = 0, j = n - 1; i < n; j = i++) {
        float xi = verts[i].x, yi = verts[i].y;
        float xj = verts[j].x, yj = verts[j].y;

        // Does this edge cross the horizontal line at height py,
        // and is the crossing point to the right of our point?
        bool crossesHeight = (yi > py) != (yj > py);
        if (crossesHeight) {
            float crossX = (xj - xi) * (py - yi) / (yj - yi) + xi;
            if (px < crossX) inside = !inside;   // each crossing flips inside/outside
        }
    }
    return inside;
}

Vector2 PuzzlePiece::Center() const {
    float sx = 0.0f, sy = 0.0f;
    for (size_t i = 0; i < verts.size(); i++) {
        sx += verts[i].x;
        sy += verts[i].y;
    }
    float n = (float)verts.size();
    return {pos.x + sx / n, pos.y + sy / n};
}

float PuzzlePiece::BoundaryDistance(const PuzzlePiece& other) const {
    // Check vertices of each piece against the edges of the other.
    float d1 = MinVertexToEdgeDistance(*this, other);
    float d2 = MinVertexToEdgeDistance(other, *this);
    return (d1 < d2) ? d1 : d2;
}

// ---------------- PuzzleGenerator ----------------

void PuzzleGenerator::Generate(float puzzleW, float puzzleH, PuzzlePiece pieces[]) {
    float pw = puzzleW / COLS;   // width of one piece
    float ph = puzzleH / ROWS;   // height of one piece

    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            int id = r * COLS + c;
            PuzzlePiece& p = pieces[id];

            p.id = id;
            p.row = r;
            p.col = c;
            p.home = {c * pw, r * ph};

            // Four corners: 0 = top-left, 1 = top-right, 2 = bottom-right, 3 = bottom-left
            p.verts.clear();
            p.verts.push_back({0.0f, 0.0f});
            p.verts.push_back({pw, 0.0f});
            p.verts.push_back({pw, ph});
            p.verts.push_back({0.0f, ph});

            // The matching part of the image, as fractions 0..1
            float u0 = (float)c / COLS, u1 = (float)(c + 1) / COLS;
            float v0 = (float)r / ROWS, v1 = (float)(r + 1) / ROWS;
            p.uvs.clear();
            p.uvs.push_back({u0, v0});
            p.uvs.push_back({u1, v0});
            p.uvs.push_back({u1, v1});
            p.uvs.push_back({u0, v1});

            // Two triangles: (TL, BL, BR) and (TL, BR, TR)
            p.tris.clear();
            int t[6] = {0, 3, 2, 0, 2, 1};
            for (int k = 0; k < 6; k++) p.tris.push_back(t[k]);
        }
    }
}

// ---------------- PuzzleBoard ----------------

PuzzleBoard::PuzzleBoard(const char* imagePath)
    : texture(), loaded(false), puzzleW(0), puzzleH(0),
      selected(-1), dragCount(0), dragMoved(false), dragWholeGroup(false), showGraph(true) {

    dragMouseStart = {0.0f, 0.0f};
    guideRect = {0.0f, 0.0f, 0.0f, 0.0f};
    solved = false;
    roundNumber = 1;

    // The answer key: piece r*4+c belongs in row r, column c. It never changes.
    // The board starts empty (-1 means "no piece here").
    for (int r = 0; r < PuzzleGenerator::ROWS; r++) {
        for (int c = 0; c < PuzzleGenerator::COLS; c++) {
            solution[r][c] = r * PuzzleGenerator::COLS + c;
            board[r][c] = -1;
        }
    }

    texture = LoadTexture(imagePath);
    loaded = (texture.id != 0);       // id 0 means loading failed
    if (!loaded) return;

    // Fit the image inside a 480x480 box, keeping its proportions.
    float scale = 480.0f / texture.width;
    float scaleY = 480.0f / texture.height;
    if (scaleY < scale) scale = scaleY;
    puzzleW = texture.width * scale;
    puzzleH = texture.height * scale;

    // The assembly guide sits on the left side of the window, vertically centred.
    guideRect = {80.0f, (GetScreenHeight() - puzzleH) / 2.0f - 20.0f, puzzleW, puzzleH};

    SetRandomSeed((unsigned int)time(NULL));
    PuzzleGenerator::Generate(puzzleW, puzzleH, pieces);

    for (int i = 0; i < PuzzleGenerator::COUNT; i++) drawOrder[i] = i;
    ScatterPieces();
}

PuzzleBoard::~PuzzleBoard() {
    if (loaded) UnloadTexture(texture);
}

bool PuzzleBoard::IsLoaded() const {
    return loaded;
}

bool PuzzleBoard::IsSolved() const {
    return solved;
}

void PuzzleBoard::ScatterPieces() {
    float pw = puzzleW / PuzzleGenerator::COLS;
    float ph = puzzleH / PuzzleGenerator::ROWS;

    // The loose pieces start on the RIGHT half of the window.
    int minX = 640;
    int maxX = GetScreenWidth() - (int)pw - 20;
    int minY = 110;
    int maxY = GetScreenHeight() - (int)ph - 70;   // keep clear of the hint text

    for (int i = 0; i < PuzzleGenerator::COUNT; i++) {
        pieces[i].pos = {(float)GetRandomValue(minX, maxX),
                         (float)GetRandomValue(minY, maxY)};
    }

    // New layout means the old attachments no longer make sense.
    graph.Clear();
    selected = -1;
    dragCount = 0;
    solved = false;
}

void PuzzleBoard::StartNextRound() {
    // For now there is only one image, so "next case" re-scatters the same one.
    // In the full game this is where the next level's image will be loaded.
    roundNumber++;
    ScatterPieces();
}

int PuzzleBoard::PickPiece(Vector2 point) const {
    // Walk from the FRONT of drawOrder (last element) to the back,
    // so the topmost piece under the mouse is found first.
    for (int i = PuzzleGenerator::COUNT - 1; i >= 0; i--) {
        int id = drawOrder[i];
        if (pieces[id].Contains(point)) return id;
    }
    return -1;
}

void PuzzleBoard::BringToFront(int id) {
    // Find where 'id' currently sits in drawOrder.
    int k = 0;
    while (drawOrder[k] != id) k++;

    // Shift everything after it one step to the left...
    for (int i = k; i < PuzzleGenerator::COUNT - 1; i++) {
        drawOrder[i] = drawOrder[i + 1];
    }
    // ...and put 'id' at the end (drawn last = on top).
    drawOrder[PuzzleGenerator::COUNT - 1] = id;
}

// ---------------- correctness ----------------

// Decides how good the attachment between pieces a and b is.
// The graph does NOT know about this: it only knows "a and b are attached".
PuzzleBoard::EdgeKind PuzzleBoard::ClassifyEdge(int a, int b) const {
    const PuzzlePiece& pa = pieces[a];
    const PuzzlePiece& pb = pieces[b];

    // Step 1: are they neighbours in the ORIGINAL image?
    int dr = std::abs(pa.row - pb.row);
    int dc = std::abs(pa.col - pb.col);
    if (dr + dc != 1) return EDGE_WRONG;

    // Step 2: are they placed correctly relative to each other?
    // Equal offsets (pos - home) mean the pair fits like the original.
    return (OffsetDistance(pa, pb) <= OFFSET_TOLERANCE) ? EDGE_CORRECT : EDGE_MISALIGNED;
}

void PuzzleBoard::CountEdgeKinds(int& good, int& off, int& wrong) const {
    good = 0;
    off = 0;
    wrong = 0;

    // Each edge is stored in two lists, so count it only when a < b.
    for (int a = 0; a < PuzzleGenerator::COUNT; a++) {
        for (const EdgeNode* n = graph.Neighbors(a); n != nullptr; n = n->next) {
            if (a < n->to) {
                EdgeKind k = ClassifyEdge(a, n->to);
                if (k == EDGE_CORRECT) good++;
                else if (k == EDGE_MISALIGNED) off++;
                else wrong++;
            }
        }
    }
}

int PuzzleBoard::EvaluateAlignment(bool aligned[]) {
    // 1. Try every piece as the anchor. Count how many pieces share its offset.
    //    16 anchors x 16 pieces = 256 comparisons.
    int best = 0;
    int bestAnchor = 0;
    for (int a = 0; a < PuzzleGenerator::COUNT; a++) {
        int count = 0;
        for (int b = 0; b < PuzzleGenerator::COUNT; b++) {
            if (OffsetDistance(pieces[a], pieces[b]) <= OFFSET_TOLERANCE) count++;
        }
        if (count > best) {
            best = count;
            bestAnchor = a;
        }
    }

    // 2. Mark the pieces that belong to the winning set.
    for (int b = 0; b < PuzzleGenerator::COUNT; b++) {
        aligned[b] = (OffsetDistance(pieces[bestAnchor], pieces[b]) <= OFFSET_TOLERANCE);
    }

    // 3. Rebuild the 4x4 board. Pretend the anchor sits in its own correct cell,
    //    then work out which cell every other piece is sitting in relative to it.
    for (int r = 0; r < PuzzleGenerator::ROWS; r++) {
        for (int c = 0; c < PuzzleGenerator::COLS; c++) board[r][c] = -1;
    }
    float cellW = puzzleW / PuzzleGenerator::COLS;
    float cellH = puzzleH / PuzzleGenerator::ROWS;
    const PuzzlePiece& anchor = pieces[bestAnchor];

    for (int b = 0; b < PuzzleGenerator::COUNT; b++) {
        int r = anchor.row + (int)std::lround((pieces[b].pos.y - anchor.pos.y) / cellH);
        int c = anchor.col + (int)std::lround((pieces[b].pos.x - anchor.pos.x) / cellW);

        bool inRange = (r >= 0 && r < PuzzleGenerator::ROWS && c >= 0 && c < PuzzleGenerator::COLS);
        if (inRange && board[r][c] == -1) board[r][c] = b;
    }

    return best;
}

void PuzzleBoard::CheckSolved() {
    bool aligned[PuzzleGenerator::COUNT];
    if (EvaluateAlignment(aligned) == PuzzleGenerator::COUNT) {
        solved = true;
    }
}

// ---------------- dragging ----------------

void PuzzleBoard::BeginDrag(int id, Vector2 mouse, bool wholeGroup) {
    selected = id;
    dragMouseStart = mouse;
    dragMoved = false;
    dragWholeGroup = wholeGroup;

    if (wholeGroup) {
        // BFS finds every piece glued (directly or indirectly) to the clicked one.
        dragCount = graph.CollectGroupBFS(id, dragIds);
    } else {
        // Single piece: the group is just this piece. Its attachments are only
        // removed once the mouse really moves (see UpdateDrag), so a plain click
        // never breaks anything.
        dragCount = 1;
        dragIds[0] = id;
    }

    // Remember where each dragged piece started, so they all move by the same amount.
    for (int i = 0; i < dragCount; i++) {
        dragStartPos[i] = pieces[dragIds[i]].pos;
    }

    // Bring the dragged pieces to the front, with the clicked piece on top.
    for (int i = 0; i < dragCount; i++) {
        if (dragIds[i] != id) BringToFront(dragIds[i]);
    }
    BringToFront(id);
}

// Remove EVERY attachment of piece 'id'.
void PuzzleBoard::TearOffPiece(int id) {
    // Step 1: copy the neighbour IDs into a plain array.
    // We must NOT remove edges while walking the linked list: RemoveEdge deletes
    // list nodes, so we would be standing on memory that was just freed.
    int neighbours[PuzzleGraph::MAX_VERTICES];
    int count = 0;
    for (const EdgeNode* n = graph.Neighbors(id); n != nullptr; n = n->next) {
        neighbours[count++] = n->to;
    }

    // Step 2: now it is safe to remove them.
    for (int i = 0; i < count; i++) {
        graph.RemoveEdge(id, neighbours[i]);
    }
}

void PuzzleBoard::UpdateDrag(Vector2 mouse) {
    float dx = mouse.x - dragMouseStart.x;
    float dy = mouse.y - dragMouseStart.y;

    if (!dragMoved) {
        // Not a real drag yet: the mouse has not travelled far enough.
        // Do nothing, so a click (or a tiny wobble) never breaks a connection.
        if (dx * dx + dy * dy < DRAG_THRESHOLD * DRAG_THRESHOLD) return;

        // First moment the drag becomes real.
        dragMoved = true;
        if (!dragWholeGroup) TearOffPiece(dragIds[0]);   // pull it out of its group
    }

    for (int i = 0; i < dragCount; i++) {
        pieces[dragIds[i]].pos = {dragStartPos[i].x + dx, dragStartPos[i].y + dy};
    }
}

void PuzzleBoard::DropGroup() {
    // inGroup[id] is true when piece 'id' belongs to the dragged set.
    bool inGroup[PuzzleGenerator::COUNT];
    for (int i = 0; i < PuzzleGenerator::COUNT; i++) inGroup[i] = false;
    for (int i = 0; i < dragCount; i++) inGroup[dragIds[i]] = true;

    SnapDragGroup(inGroup);     // 1) align if a true neighbour is almost in place
    AttachDragGroup(inGroup);   // 2) glue everything that touches
}

void PuzzleBoard::SnapDragGroup(const bool inGroup[]) {
    // Two pieces are correctly placed relative to each other when their
    // offsets (pos - home) are equal.
    bool found = false;
    float bestDist = SNAP_DISTANCE;
    Vector2 bestDiff = {0.0f, 0.0f};

    for (int i = 0; i < dragCount; i++) {
        const PuzzlePiece& a = pieces[dragIds[i]];

        for (int b = 0; b < PuzzleGenerator::COUNT; b++) {
            if (inGroup[b]) continue;
            const PuzzlePiece& other = pieces[b];

            // Only TRUE grid neighbours (left/right/up/down) can snap.
            int dr = std::abs(a.row - other.row);
            int dc = std::abs(a.col - other.col);
            if (dr + dc != 1) continue;

            Vector2 diff = {(a.pos.x - a.home.x) - (other.pos.x - other.home.x),
                            (a.pos.y - a.home.y) - (other.pos.y - other.home.y)};
            float dist = std::sqrt(diff.x * diff.x + diff.y * diff.y);

            if (dist < bestDist) {
                bestDist = dist;
                bestDiff = diff;
                found = true;
            }
        }
    }

    if (found) {
        // Shift the dragged pieces so the two offsets become equal.
        for (int i = 0; i < dragCount; i++) {
            pieces[dragIds[i]].pos.x -= bestDiff.x;
            pieces[dragIds[i]].pos.y -= bestDiff.y;
        }
    }
}

void PuzzleBoard::AttachDragGroup(const bool inGroup[]) {
    for (int i = 0; i < dragCount; i++) {
        int a = dragIds[i];
        for (int b = 0; b < PuzzleGenerator::COUNT; b++) {
            if (inGroup[b]) continue;             // part of the dragged set already
            if (graph.HasEdge(a, b)) continue;

            // Attachment is PURELY physical: it never looks at row/col.
            // Wrong pieces attach exactly like right ones.
            if (pieces[a].BoundaryDistance(pieces[b]) <= ATTACH_DISTANCE) {
                graph.AddEdge(a, b);
            }
        }
    }
}

// ---------------- update & draw ----------------

void PuzzleBoard::Update() {
    if (!loaded) return;

    if (IsKeyPressed(KEY_R)) ScatterPieces();          // test helper: re-scatter
    if (IsKeyPressed(KEY_G)) showGraph = !showGraph;   // toggle the graph overlay

    // Once solved, the pieces are locked and we only wait for ENTER.
    if (solved) {
        if (IsKeyPressed(KEY_ENTER)) StartNextRound();
        return;
    }

    Vector2 mouse = GetMousePosition();

    // 1. Mouse pressed: pick up a piece (alone, or with its whole group).
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        int hit = PickPiece(mouse);
        if (hit != -1) {
            bool shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
            bool wholeGroup = DRAG_MOVES_GROUP_BY_DEFAULT ? !shift : shift;
            BeginDrag(hit, mouse, wholeGroup);
        }
    }

    // 2. Mouse held: the dragged piece(s) follow the cursor.
    if (selected != -1 && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        UpdateDrag(mouse);
    }

    // 3. Mouse released: snap, attach, then check whether the puzzle is complete.
    if (selected != -1 && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
        if (dragMoved) {
            DropGroup();
            CheckSolved();
        }
        selected = -1;
        dragCount = 0;
    }
}

void PuzzleBoard::DrawGuide() const {
    float cellW = guideRect.width / PuzzleGenerator::COLS;
    float cellH = guideRect.height / PuzzleGenerator::ROWS;

    // Dark inset "evidence board" background.
    DrawRectangleRec(guideRect, Fade(BLACK, 0.30f));

    // Inner grid lines (3 vertical, 3 horizontal for a 4x4 board).
    for (int i = 1; i < PuzzleGenerator::COLS; i++) {
        float x = guideRect.x + i * cellW;
        DrawLineEx({x, guideRect.y}, {x, guideRect.y + guideRect.height}, 1.0f, Fade(RAYWHITE, 0.25f));
    }
    for (int i = 1; i < PuzzleGenerator::ROWS; i++) {
        float y = guideRect.y + i * cellH;
        DrawLineEx({guideRect.x, y}, {guideRect.x + guideRect.width, y}, 1.0f, Fade(RAYWHITE, 0.25f));
    }

    // Border and label.
    DrawRectangleLinesEx(guideRect, 2.0f, Fade(RAYWHITE, 0.6f));
    DrawText("EVIDENCE BOARD", (int)guideRect.x, (int)guideRect.y - 28, 20, Fade(RAYWHITE, 0.8f));
}

void PuzzleBoard::DrawGraph() const {
    // Draw each edge once: only when a < b, because every edge is stored in both lists.
    // The graph tells us the edge EXISTS; ClassifyEdge tells us how good it is.
    for (int a = 0; a < PuzzleGenerator::COUNT; a++) {
        Vector2 ca = pieces[a].Center();
        for (const EdgeNode* n = graph.Neighbors(a); n != nullptr; n = n->next) {
            if (a < n->to) {
                Vector2 cb = pieces[n->to].Center();

                Color c = RED;                              // wrong connection
                EdgeKind kind = ClassifyEdge(a, n->to);
                if (kind == EDGE_CORRECT) c = GREEN;        // correct connection
                else if (kind == EDGE_MISALIGNED) c = ORANGE;

                DrawLineEx(ca, cb, 4.0f, c);
            }
        }
    }
    // A blue dot on every piece that has at least one attachment (degree >= 1).
    for (int a = 0; a < PuzzleGenerator::COUNT; a++) {
        if (graph.Degree(a) > 0) {
            Vector2 c = pieces[a].Center();
            DrawCircleV(c, 6.0f, SKYBLUE);
            DrawCircleLines((int)c.x, (int)c.y, 6.0f, BLACK);
        }
    }
}

void PuzzleBoard::DrawMiniBoard() const {
    const int cell = 22;
    const int startX = 620;
    const int startY = 8;

    for (int r = 0; r < PuzzleGenerator::ROWS; r++) {
        for (int c = 0; c < PuzzleGenerator::COLS; c++) {
            int x = startX + c * cell;
            int y = startY + r * cell;
            int id = board[r][c];

            // Grey = empty, green = the right piece for this slot, red = a wrong piece.
            Color fill = Fade(GRAY, 0.5f);
            if (id != -1) fill = (id == solution[r][c]) ? DARKGREEN : MAROON;

            DrawRectangle(x, y, cell - 1, cell - 1, fill);
            if (id != -1) DrawText(TextFormat("%d", id), x + 3, y + 5, 12, RAYWHITE);
        }
    }
    DrawText("Board array", startX + 4 * cell + 8, startY, 14, Fade(RAYWHITE, 0.8f));
    DrawText("(from best anchor)", startX + 4 * cell + 8, startY + 18, 14, Fade(RAYWHITE, 0.6f));
}

void PuzzleBoard::DrawSolvedBanner() const {
    const float w = 780.0f;
    const float h = 120.0f;
    Rectangle r = {(GetScreenWidth() - w) / 2.0f, (float)GetScreenHeight() - h - 80.0f, w, h};

    DrawRectangleRec(r, Fade(BLACK, 0.88f));
    DrawRectangleLinesEx(r, 3.0f, GOLD);

    const char* title = "EVIDENCE RESTORED";
    int titleW = MeasureText(title, 36);
    DrawText(title, (int)(r.x + (w - titleW) / 2.0f), (int)r.y + 18, 36, GOLD);

    const char* sub = "Press ENTER to continue to the next case";
    int subW = MeasureText(sub, 22);
    DrawText(sub, (int)(r.x + (w - subW) / 2.0f), (int)r.y + 72, 22, RAYWHITE);
}

void PuzzleBoard::Draw() {
    if (!loaded) return;

    // The guide is drawn first, so pieces always appear on top of it.
    DrawGuide();

    // Back to front, so the last piece in drawOrder ends up on top.
    for (int i = 0; i < PuzzleGenerator::COUNT; i++) {
        pieces[drawOrder[i]].Draw(texture);
    }

    // Correctness check, run every frame (256 comparisons: trivial).
    bool aligned[PuzzleGenerator::COUNT];
    int best = EvaluateAlignment(aligned);

    // Lime outline on every piece that is correctly placed relative to the
    // biggest correctly-built cluster. (A lone piece is trivially aligned with
    // itself, so we only outline when at least two pieces agree.)
    if (best >= 2) {
        for (int i = 0; i < PuzzleGenerator::COUNT; i++) {
            if (aligned[i]) pieces[i].DrawOutline(LIME, 3.0f);
        }
    }

    // Graph overlay (G toggles it).
    if (showGraph) DrawGraph();

    // Highlight every piece currently being dragged.
    for (int i = 0; i < dragCount; i++) {
        pieces[dragIds[i]].DrawOutline(YELLOW, 3.0f);
    }

    // Hold H to peek at the original image, shown over the guide.
    if (IsKeyDown(KEY_H)) {
        DrawTextureEx(texture, {guideRect.x, guideRect.y}, 0.0f,
                      puzzleW / texture.width, Fade(WHITE, 0.95f));
    }

    // Live statistics.
    int good = 0, off = 0, wrong = 0;
    CountEdgeKinds(good, off, wrong);
    DrawText(TextFormat("Attachments: %d     Groups: %d",
                        graph.EdgeCount(), graph.CountComponents()),
             20, 12, 20, RAYWHITE);
    DrawText(TextFormat("Correct: %d", good), 20, 38, 20, GREEN);
    DrawText(TextFormat("Misaligned: %d", off), 170, 38, 20, ORANGE);
    DrawText(TextFormat("Wrong: %d", wrong), 360, 38, 20, RED);
    DrawText(TextFormat("Aligned pieces: %d / %d", best, PuzzleGenerator::COUNT),
             20, 64, 20, (best == PuzzleGenerator::COUNT) ? LIME : SKYBLUE);
    DrawText(TextFormat("Case %d", roundNumber), GetScreenWidth() - 210, 36, 20, RAYWHITE);

    DrawMiniBoard();

    // While dragging, show which mode is active.
    if (selected != -1 && dragCount > 0) {
        if (dragWholeGroup) {
            DrawText(TextFormat("Dragging: whole group (%d pieces)", dragCount),
                     20, 88, 20, YELLOW);
        } else {
            DrawText("Dragging: single piece", 20, 88, 20, YELLOW);
        }
    }

    // Hover readout: shows a piece's identity and its offset (pos - home).
    // Pieces that fit each other correctly show the SAME offset.
    int hov = PickPiece(GetMousePosition());
    if (hov != -1) {
        const PuzzlePiece& p = pieces[hov];
        DrawText(TextFormat("Piece %d (row %d, col %d)    pos - home = (%.0f, %.0f)",
                            p.id, p.row, p.col,
                            p.pos.x - p.home.x, p.pos.y - p.home.y),
                 20, GetScreenHeight() - 62, 20, YELLOW);
    }

    // The completion message goes on top of everything else.
    if (solved) DrawSolvedBanner();
}