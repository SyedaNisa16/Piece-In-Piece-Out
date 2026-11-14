#ifndef DSA_H
#define DSA_H

// One node in a vertex's adjacency list: "I am connected to piece 'to'".
struct EdgeNode {
    int to;
    EdgeNode* next;
};

// Undirected graph of physical attachments between puzzle pieces.
// Vertex = piece ID (0..15). Edge = two pieces glued together.
// It records what is attached, NOT whether the attachment is correct.
class PuzzleGraph {
public:
    static const int MAX_VERTICES = 16;   // must match PuzzleGenerator::COUNT

    PuzzleGraph();
    ~PuzzleGraph();

    // The graph owns heap memory (the nodes), so copying is forbidden.
    PuzzleGraph(const PuzzleGraph&) = delete;
    PuzzleGraph& operator=(const PuzzleGraph&) = delete;

    bool AddEdge(int a, int b);          // false if invalid, a == b, or already attached
    bool RemoveEdge(int a, int b);       // false if the edge did not exist
    bool HasEdge(int a, int b) const;
    void Clear();                        // removes every edge
    int EdgeCount() const;
    int Degree(int v) const;             // number of neighbours of v

    // Read-only access to v's adjacency list (used for drawing).
    const EdgeNode* Neighbors(int v) const;

    // Fill outIds with every piece connected to 'start' (including start).
    // Return how many were found. outIds must have room for MAX_VERTICES.
    int CollectGroupBFS(int start, int outIds[]) const;   // queue-based, O(V+E)
    int CollectGroupDFS(int start, int outIds[]) const;   // recursive, O(V+E)

    // Number of connected groups (an unattached piece counts as a group of 1).
    int CountComponents() const;

private:
    bool IsValid(int v) const;
    bool RemoveFromList(int from, int to);
    void Dfs(int v, bool visited[], int outIds[], int& count) const;

    EdgeNode* head[MAX_VERTICES];   // head[v] = first neighbour of v (or nullptr)
    int edgeCount;
};

#endif