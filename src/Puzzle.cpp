#include "Puzzle.h"
#include "rlgl.h"
#include <algorithm>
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

// Shortest distance from a SCREEN point to the outline of a piece.
static float DistanceToOutline(Vector2 p, const PuzzlePiece& piece) {
    float best = 1.0e9f;
    size_t m = piece.verts.size();
    for (size_t j = 0; j < m; j++) {
        const Vector2& a0 = piece.verts[j];
        const Vector2& b0 = piece.verts[(j + 1) % m];
        Vector2 a = {piece.pos.x + a0.x, piece.pos.y + a0.y};
        Vector2 b = {piece.pos.x + b0.x, piece.pos.y + b0.y};
        float d = PointSegmentDistance(p, a, b);
        if (d < best) best = d;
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

void PuzzlePiece::Draw(const Texture2D& tex, bool outline) const {
    rlBegin(RL_TRIANGLES);
        rlSetTexture(tex.id);
        rlColor4ub(255, 255, 255, 255);
        for (size_t i = 0; i < tris.size(); i++) {
            int idx = tris[i];
            rlTexCoord2f(uvs[idx].x, uvs[idx].y);
            rlVertex2f(pos.x + verts[idx].x, pos.y + verts[idx].y);
        }
    rlEnd();
    rlSetTexture(0);

    if (outline) DrawOutline(Fade(BLACK, 0.7f), 1.0f);
}

void PuzzlePiece::DrawShadow() const {
    Color shadow = {12, 6, 3, 180};

    for (int i = 0; i + 2 < (int)tris.size(); i += 3) {
        Vector2 a = verts[tris[i]];
        Vector2 b = verts[tris[i+1]];
        Vector2 c = verts[tris[i+2]];

        a = {a.x + pos.x - 5, a.y + pos.y + 8};
        b = {b.x + pos.x - 5, b.y + pos.y + 8};
        c = {c.x + pos.x - 5, c.y + pos.y + 8};

        DrawTriangle(a, b, c, shadow);
    }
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

float PuzzlePiece::ContactLength(const PuzzlePiece& other, float maxGap) const {
    const float step = 6.0f;   // distance between samples along the outline
    float total = 0.0f;
    size_t n = verts.size();

    for (size_t i = 0; i < n; i++) {
        Vector2 a = {pos.x + verts[i].x, pos.y + verts[i].y};
        Vector2 b = {pos.x + verts[(i + 1) % n].x, pos.y + verts[(i + 1) % n].y};

        float dx = b.x - a.x, dy = b.y - a.y;
        float len = std::sqrt(dx * dx + dy * dy);
        int samples = std::max(1, (int)(len / step));

        // Walk along this edge. Each sample "owns" an equal share of the edge's length.
        for (int s = 0; s < samples; s++) {
            float t = (s + 0.5f) / samples;
            Vector2 p = {a.x + dx * t, a.y + dy * t};
            if (DistanceToOutline(p, other) <= maxGap) total += len / samples;
        }
    }
    return total;
}

// ---------------- PuzzleGenerator ----------------

// Tuning for the torn look
static constexpr float TEAR_AMPLITUDE = 0.07f;   // sideways wobble, as a fraction of a piece side
static constexpr float TEAR_STEP = 9.0f;         // pixels between points along a tear

static float RandSigned() { return GetRandomValue(-1000, 1000) / 1000.0f; }   // -1..1

// One torn edge from a to b (both endpoints included, in screen-size units).
// The wobble fades to zero at both ends so the edge meets its corners cleanly.
static std::vector<Vector2> MakeTornEdge(Vector2 a, Vector2 b, float amp) {
    std::vector<Vector2> pts;
    float dx = b.x - a.x, dy = b.y - a.y;
    float len = std::sqrt(dx * dx + dy * dy);
    int steps = std::max(4, (int)(len / TEAR_STEP));
    Vector2 normal = {-dy / len, dx / len};

    pts.push_back(a);
    for (int i = 1; i < steps; i++) {
        float t = (float)i / steps;
        float taper = std::sin(3.14159265f * t);
        float along = RandSigned() * 0.25f * (len / steps);   // small slide along the edge
        float side = RandSigned() * amp * taper;              // sideways tear
        pts.push_back({a.x + dx * t + dx / len * along + normal.x * side,
                       a.y + dy * t + dy / len * along + normal.y * side});
    }
    pts.push_back(b);
    return pts;
}

static float Cross(Vector2 a, Vector2 b, Vector2 c) {
    return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
}

static bool PointInTriangle(Vector2 p, Vector2 a, Vector2 b, Vector2 c) {
    float d1 = Cross(a, b, p), d2 = Cross(b, c, p), d3 = Cross(c, a, p);
    bool hasNeg = (d1 < 0) || (d2 < 0) || (d3 < 0);
    bool hasPos = (d1 > 0) || (d2 > 0) || (d3 > 0);
    return !(hasNeg && hasPos);
}

// Ear clipping: repeatedly cut off a corner triangle that contains no other vertex.
static void Triangulate(const std::vector<Vector2>& v, std::vector<int>& tris) {
    tris.clear();
    int n = (int)v.size();
    std::vector<int> idx(n);
    float area = 0.0f;
    for (int i = 0; i < n; i++) {
        idx[i] = i;
        int j = (i + 1) % n;
        area += v[i].x * v[j].y - v[j].x * v[i].y;
    }
    bool ccw = area > 0.0f;

    while (idx.size() > 3) {
        int m = (int)idx.size();
        bool clipped = false;
        for (int i = 0; i < m && !clipped; i++) {
            int ip = idx[(i + m - 1) % m], ic = idx[i], in = idx[(i + 1) % m];
            float cr = Cross(v[ip], v[ic], v[in]);
            if (ccw ? (cr <= 0.0f) : (cr >= 0.0f)) continue;   // reflex corner: not an ear

            bool ear = true;
            for (int k = 0; k < m; k++) {
                int q = idx[k];
                if (q == ip || q == ic || q == in) continue;
                if (PointInTriangle(v[q], v[ip], v[ic], v[in])) { ear = false; break; }
            }
            if (!ear) continue;

            tris.push_back(ip); tris.push_back(ic); tris.push_back(in);
            idx.erase(idx.begin() + i);
            clipped = true;
        }
        if (!clipped) break;   // safety net: fan the rest below
    }
    for (size_t k = 1; k + 1 < idx.size(); k++) {   // last triangle (or fallback fan)
        tris.push_back(idx[0]); tris.push_back(idx[k]); tris.push_back(idx[k + 1]);
    }
}

void PuzzleGenerator::Generate(float puzzleW, float puzzleH, PuzzlePiece pieces[]) {
    float pw = puzzleW / COLS;   // width of one piece
    float ph = puzzleH / ROWS;   // height of one piece
    float amp = std::min(pw, ph) * TEAR_AMPLITUDE;

    // 1) Grid corners in picture coordinates. Interior ones are nudged; the border stays put.
    Vector2 corner[ROWS + 1][COLS + 1];
    for (int r = 0; r <= ROWS; r++) {
        for (int c = 0; c <= COLS; c++) {
            Vector2 p = {c * pw, r * ph};
            if (r > 0 && r < ROWS && c > 0 && c < COLS) {
                p.x += RandSigned() * amp * 0.6f;
                p.y += RandSigned() * amp * 0.6f;
            }
            corner[r][c] = p;
        }
    }

    // 2) Every internal cut is generated ONCE and shared by the two pieces it separates.
    std::vector<Vector2> hEdge[ROWS][COLS];   // hEdge[r][c]: bottom of piece (r,c), left to right
    std::vector<Vector2> vEdge[ROWS][COLS];   // vEdge[r][c]: right of piece (r,c), top to bottom
    for (int r = 0; r < ROWS - 1; r++)
        for (int c = 0; c < COLS; c++)
            hEdge[r][c] = MakeTornEdge(corner[r + 1][c], corner[r + 1][c + 1], amp);
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS - 1; c++)
            vEdge[r][c] = MakeTornEdge(corner[r][c + 1], corner[r + 1][c + 1], amp);

    // 3) Build each piece's outline, clockwise: top, right, bottom, left.
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            int id = r * COLS + c;
            PuzzlePiece& p = pieces[id];
            p.id = id;
            p.row = r;
            p.col = c;
            p.home = {c * pw, r * ph};

            std::vector<Vector2> outline;   // picture coordinates

            // Top: left -> right (the bottom cut of the piece above, or the straight border)
            if (r == 0) outline.push_back(corner[r][c]);
            else for (size_t i = 0; i + 1 < hEdge[r - 1][c].size(); i++) outline.push_back(hEdge[r - 1][c][i]);

            // Right: top -> bottom
            if (c == COLS - 1) outline.push_back(corner[r][c + 1]);
            else for (size_t i = 0; i + 1 < vEdge[r][c].size(); i++) outline.push_back(vEdge[r][c][i]);

            // Bottom: right -> left (the same cut the piece below uses, walked backwards)
            if (r == ROWS - 1) outline.push_back(corner[r + 1][c + 1]);
            else for (size_t i = hEdge[r][c].size() - 1; i > 0; i--) outline.push_back(hEdge[r][c][i]);

            // Left: bottom -> top
            if (c == 0) outline.push_back(corner[r + 1][c]);
            else for (size_t i = vEdge[r][c - 1].size() - 1; i > 0; i--) outline.push_back(vEdge[r][c - 1][i]);

            // Local coordinates + matching image coordinates
            p.verts.clear();
            p.uvs.clear();
            for (size_t i = 0; i < outline.size(); i++) {
                p.verts.push_back({outline[i].x - p.home.x, outline[i].y - p.home.y});
                float u = std::min(1.0f, std::max(0.0f, outline[i].x / puzzleW));
                float v = std::min(1.0f, std::max(0.0f, outline[i].y / puzzleH));
                p.uvs.push_back({u, v});
            }

            Triangulate(p.verts, p.tris);
        }
    }
}
// ---------------- PuzzleBoard ----------------

PuzzleBoard::PuzzleBoard(const char* imagePath)
    : texture(), loaded(false), puzzleW(0), puzzleH(0),
      selected(-1), dragCount(0), dragMoved(false), dragWholeGroup(false),
      showJoints(false), showDebug(false) {

    dragMouseStart = {0.0f, 0.0f};
    guideRect = {0.0f, 0.0f, 0.0f, 0.0f};
    solved = false;
    roundNumber = 1;

    for (int r = 0; r < PuzzleGenerator::ROWS; r++) {
        for (int c = 0; c < PuzzleGenerator::COLS; c++) {
            solution[r][c] = r * PuzzleGenerator::COLS + c;
            board[r][c] = -1;
        }
    }

    texture = LoadTexture(imagePath);

    if (texture.id == 0) {
        TraceLog(LOG_ERROR, "Failed to load puzzle image!");
    }

    loaded = (texture.id != 0);
    if (!loaded) return;

    float scale = 470.0f / texture.width;
    float scaleY = 470.0f / texture.height;

    if (scaleY < scale) scale = scaleY;

    puzzleW = texture.width * scale;
    puzzleH = texture.height * scale;

    guideRect = {
        (1152 - puzzleW) / 2.0f,
        105.0f + (470.0f - puzzleH) / 2.0f,
        puzzleW, puzzleH
    };

    SetRandomSeed((unsigned int)time(NULL));
    PuzzleGenerator::Generate(puzzleW, puzzleH, pieces);

    for (int i = 0; i < PuzzleGenerator::COUNT; i++) {
        drawOrder[i] = i;
    }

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

int PuzzleBoard::AlignedPieceCount() const {
    if (!loaded) return 0;
    int best = 0;
    for (int a = 0; a < PuzzleGenerator::COUNT; a++) {
        int count = 0;
        for (int b = 0; b < PuzzleGenerator::COUNT; b++) {
            if (OffsetDistance(pieces[a], pieces[b]) <= OFFSET_TOLERANCE) count++;
        }
        if (count > best) best = count;
    }
    return best;
}

void PuzzleBoard::ScatterPieces() {
    float pw = puzzleW / PuzzleGenerator::COLS;
    float ph = puzzleH / PuzzleGenerator::ROWS;

    // Eight fragments on either side. Keep the dialogue area clear.
    int leftMaxX = (int)guideRect.x - (int)pw - 12;
    int rightMinX = (int)(guideRect.x + guideRect.width) + 12;
    int rightMaxX = 1152 - (int)pw - 14;
    int leftMaxY = 648 - (int)ph - 15;
    int rightMaxY = 648 - (int)ph - 15;
    if (leftMaxX < 14) leftMaxX = 14;
    if (rightMaxX < rightMinX) rightMaxX = rightMinX;
    if (leftMaxY < 315) leftMaxY = 315;
    if (rightMaxY < 115) rightMaxY = 115;

    for (int i = 0; i < PuzzleGenerator::COUNT; i++) {
        if (i % 2 == 0)
            pieces[i].pos = {(float)GetRandomValue(14, leftMaxX),
                             (float)GetRandomValue(315, leftMaxY)};
        else
            pieces[i].pos = {(float)GetRandomValue(rightMinX, rightMaxX),
                             (float)GetRandomValue(115, rightMaxY)};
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

// ---------------- evidence-board slots ----------------

// The slot of piece 'id' is the evidence board's corner plus the piece's home.
// No extra data is stored: 'home' already says where the piece belongs.
Vector2 PuzzleBoard::SlotPosition(int id) const {
    return {guideRect.x + pieces[id].home.x, guideRect.y + pieces[id].home.y};
}
Rectangle PuzzleBoard::SlotRect(int id) const {
    Vector2 s = SlotPosition(id);
    return {s.x, s.y, puzzleW / PuzzleGenerator::COLS, puzzleH / PuzzleGenerator::ROWS};
}

Rectangle PuzzleBoard::PieceRect(int id) const {
    return {pieces[id].pos.x, pieces[id].pos.y,
            puzzleW / PuzzleGenerator::COLS, puzzleH / PuzzleGenerator::ROWS};
}

bool PuzzleBoard::IsPieceInSlot(int id) const {
    Vector2 s = SlotPosition(id);
    float dx = s.x - pieces[id].pos.x;
    float dy = s.y - pieces[id].pos.y;
    return std::sqrt(dx * dx + dy * dy) <= OFFSET_TOLERANCE;
}
bool PuzzleBoard::FindSlotSnap(Vector2& shift, int& pieceId) const {
    bool found = false;
    float best = SLOT_SNAP_DISTANCE;

    // Check every piece being dragged: is it close to ITS OWN slot?
    // A wrong piece near some other piece's slot does not count.
    for (int i = 0; i < dragCount; i++) {
        int id = dragIds[i];
        Vector2 slot = SlotPosition(id);
        float dx = slot.x - pieces[id].pos.x;
        float dy = slot.y - pieces[id].pos.y;
        float dist = std::sqrt(dx * dx + dy * dy);

        if (dist < best) {
            best = dist;
            shift = {dx, dy};
            pieceId = id;
            found = true;
        }
    }
    return found;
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

    // 1) If a dragged piece is near ITS OWN slot on the evidence board,
    //    the whole dragged set jumps so that piece sits exactly in the slot.
    //    Otherwise, fall back to aligning with a true neighbour.
    Vector2 shift = {0.0f, 0.0f};
    int slotPiece = -1;
    if (FindSlotSnap(shift, slotPiece)) {
        for (int i = 0; i < dragCount; i++) {
            pieces[dragIds[i]].pos.x += shift.x;
            pieces[dragIds[i]].pos.y += shift.y;
        }
    } else {
        SnapDragGroup(inGroup);
    }

    // 2) Glue everything that shares a side.
    AttachDragGroup(inGroup);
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

bool PuzzleBoard::SharesSide(int a, int b) const {
    // The shared stretch must be at least a fraction of the SHORTER piece side.
    float pw = puzzleW / PuzzleGenerator::COLS;
    float ph = puzzleH / PuzzleGenerator::ROWS;
    float minContact = MIN_CONTACT_RATIO * std::min(pw, ph);

    // Measure from both pieces' point of view; either one is enough.
    return pieces[a].ContactLength(pieces[b], ATTACH_DISTANCE) >= minContact ||
           pieces[b].ContactLength(pieces[a], ATTACH_DISTANCE) >= minContact;
}

void PuzzleBoard::AttachDragGroup(const bool inGroup[]) {
    for (int i = 0; i < dragCount; i++) {
        int a = dragIds[i];
        for (int b = 0; b < PuzzleGenerator::COUNT; b++) {
            if (inGroup[b]) continue;             // part of the dragged set already
            if (graph.HasEdge(a, b)) continue;

            // Attachment is PURELY physical: it never looks at row/col.
            // Wrong pieces attach exactly like right ones, but only side to side.
            if (SharesSide(a, b)) graph.AddEdge(a, b);
        }
    }
}

// ---------------- update ----------------

void PuzzleBoard::Update() {
    if (!loaded) return;

    if (IsKeyPressed(KEY_R)) ScatterPieces();                // re-scatter
    if (IsKeyPressed(KEY_G)) showJoints = !showJoints;       // seam markers on/off
    if (IsKeyPressed(KEY_D)) showDebug = !showDebug;         // debug panel on/off

    // The game controller handles the completed-level transition.
    if (solved) return;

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

// ---------------- drawing ----------------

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
    // The centered case heading is drawn by Game.
}

void PuzzleBoard::DrawSlotPreview() const {
    // While a piece is being dragged near ITS OWN slot, frame that slot in green.
    // Releasing the mouse then snaps the piece exactly into it.
    if (selected == -1 || !dragMoved || solved) return;

    Vector2 shift = {0.0f, 0.0f};
    int pieceId = -1;
    if (FindSlotSnap(shift, pieceId)) {
        Vector2 s = SlotPosition(pieceId);
        float pw = puzzleW / PuzzleGenerator::COLS;
        float ph = puzzleH / PuzzleGenerator::ROWS;
        DrawRectangleLinesEx({s.x, s.y, pw, ph}, 4.0f, GREEN);
    }
}

void PuzzleBoard::DrawJoints() const {
    // One small marker per attachment, placed on the seam between the two pieces
    // (halfway between their centres). The graph says the edge EXISTS;
    // ClassifyEdge says how good it is.
    for (int a = 0; a < PuzzleGenerator::COUNT; a++) {
        Vector2 ca = pieces[a].Center();
        for (const EdgeNode* n = graph.Neighbors(a); n != nullptr; n = n->next) {
            if (a < n->to) {     // every edge is stored twice: draw it once
                Vector2 cb = pieces[n->to].Center();
                Vector2 mid = {(ca.x + cb.x) / 2.0f, (ca.y + cb.y) / 2.0f};

                Color c = RED;                                   // wrong connection
                EdgeKind kind = ClassifyEdge(a, n->to);
                if (kind == EDGE_CORRECT) c = GREEN;             // correct connection
                else if (kind == EDGE_MISALIGNED) c = ORANGE;    // true neighbours, off position

                DrawCircleV(mid, 8.0f, c);
                DrawCircleLines((int)mid.x, (int)mid.y, 8.0f, BLACK);
            }
        }
    }
}

void PuzzleBoard::DrawHud(int aligned) const {
    DrawRectangle(14, 8, 250, 64, Fade(BLACK, 0.45f));
    DrawText(TextFormat("CASE %d", roundNumber), 26, 14, 22, GOLD);
    DrawText(TextFormat("Aligned  %d / %d", aligned, PuzzleGenerator::COUNT),
             26, 42, 20, (aligned == PuzzleGenerator::COUNT) ? LIME : SKYBLUE);
}

void PuzzleBoard::DrawDebugPanel() const {
    // Mini copy of the board[4][4] array.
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

    // Joint counters, next to the mini board.
    int good = 0, off = 0, wrong = 0;
    CountEdgeKinds(good, off, wrong);
    int tx = startX + 4 * cell + 14;
    DrawText(TextFormat("Joints: %d    Groups: %d", graph.EdgeCount(), graph.CountComponents()),
             tx, startY, 16, RAYWHITE);
    DrawText(TextFormat("Correct: %d", good), tx, startY + 22, 16, GREEN);
    DrawText(TextFormat("Misaligned: %d", off), tx, startY + 44, 16, ORANGE);
    DrawText(TextFormat("Wrong: %d", wrong), tx, startY + 66, 16, RED);

    // Hover readout: a piece's identity and its offset (pos - home).
    // Pieces that fit each other correctly show the SAME offset.
    int hov = PickPiece(GetMousePosition());
    if (hov != -1) {
        const PuzzlePiece& p = pieces[hov];
        DrawText(TextFormat("Piece %d (row %d, col %d)    pos - home = (%.0f, %.0f)",
                            p.id, p.row, p.col,
                            p.pos.x - p.home.x, p.pos.y - p.home.y),
                 20, 648 - 62, 20, YELLOW);
    }
}

void PuzzleBoard::DrawSolvedBanner() const {
    const float w = 780.0f;
    const float h = 120.0f;
    Rectangle r = {(1152 - w) / 2.0f, (float)648 - h - 80.0f, w, h};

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

    DrawGuide();

    bool held[PuzzleGenerator::COUNT] = {};

    if (selected != -1 && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        for (int i = 0; i < dragCount; i++) {
            held[dragIds[i]] = true;
        }
    }

    // Draw normal pieces
    for (int i = 0; i < PuzzleGenerator::COUNT; i++) {
        int id = drawOrder[i];

        if (!held[id])
            pieces[id].Draw(texture, !solved);
    }

    // Draw shadows
    for (int i = 0; i < PuzzleGenerator::COUNT; i++) {
        if (held[i])
            pieces[i].DrawShadow();
    }

    // Draw held pieces above shadows
    for (int i = 0; i < PuzzleGenerator::COUNT; i++) {
        int id = drawOrder[i];

        if (held[id])
            pieces[id].Draw(texture, !solved);
    }

    bool aligned[PuzzleGenerator::COUNT];
    EvaluateAlignment(aligned);

    DrawSlotPreview();

    if (showJoints && !solved)
        DrawJoints();

    if (IsKeyDown(KEY_H)) {
        DrawTextureEx(texture,
            {guideRect.x, guideRect.y},
            0.0f, puzzleW / texture.width,
            Fade(WHITE, 0.95f));
    }

    if (showDebug)
        DrawDebugPanel();
}