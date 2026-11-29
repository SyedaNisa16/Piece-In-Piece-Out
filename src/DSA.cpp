#include "DSA.h"

PuzzleGraph::PuzzleGraph() : edgeCount(0) {
    for (int i = 0; i < MAX_VERTICES; i++) head[i] = nullptr;
} 

PuzzleGraph::~PuzzleGraph() {
    Clear();
}

bool PuzzleGraph::IsValid(int v) const {
    return v >= 0 && v < MAX_VERTICES;
}

void PuzzleGraph::Clear() {
    for (int v = 0; v < MAX_VERTICES; v++) {
        EdgeNode* cur = head[v];
        while (cur != nullptr) {
            EdgeNode* next = cur->next;   // save the next node BEFORE deleting this one
            delete cur;
            cur = next;
        }
        head[v] = nullptr;
    }
    edgeCount = 0;
}

bool PuzzleGraph::HasEdge(int a, int b) const {
    if (!IsValid(a) || !IsValid(b)) return false;
    for (const EdgeNode* n = head[a]; n != nullptr; n = n->next) {
        if (n->to == b) return true;
    }
    return false;
}

bool PuzzleGraph::AddEdge(int a, int b) {
    if (!IsValid(a) || !IsValid(b)) return false;
    if (a == b) return false;             // a piece cannot attach to itself
    if (HasEdge(a, b)) return false;      // no duplicate edges

    // Insert at the FRONT of each list: O(1).
    // Undirected: the edge is stored once in a's list and once in b's list.
    head[a] = new EdgeNode{b, head[a]};
    head[b] = new EdgeNode{a, head[b]};
    edgeCount++;
    return true;
}

bool PuzzleGraph::RemoveFromList(int from, int to) {
    EdgeNode* prev = nullptr;
    EdgeNode* cur = head[from];
    while (cur != nullptr) {
        if (cur->to == to) {
            if (prev != nullptr) prev->next = cur->next;   // unlink from the middle/end
            else head[from] = cur->next;                   // unlink the first node
            delete cur;
            return true;
        }
        prev = cur;
        cur = cur->next;
    }
    return false;
}

bool PuzzleGraph::RemoveEdge(int a, int b) {
    if (!HasEdge(a, b)) return false;
    RemoveFromList(a, b);
    RemoveFromList(b, a);
    edgeCount--;
    return true;
}

int PuzzleGraph::EdgeCount() const {
    return edgeCount;
}

int PuzzleGraph::Degree(int v) const {
    if (!IsValid(v)) return 0;
    int d = 0;
    for (const EdgeNode* n = head[v]; n != nullptr; n = n->next) d++;
    return d;
}

const EdgeNode* PuzzleGraph::Neighbors(int v) const {
    if (!IsValid(v)) return nullptr;
    return head[v];
}

// Breadth-first search: visit start, then its neighbours, then THEIR neighbours...
// The queue is a plain array. Each vertex is queued at most once, so MAX_VERTICES slots are enough.
int PuzzleGraph::CollectGroupBFS(int start, int outIds[]) const {
    if (!IsValid(start)) return 0;

    bool visited[MAX_VERTICES];
    for (int i = 0; i < MAX_VERTICES; i++) visited[i] = false;

    int queue[MAX_VERTICES];
    int qHead = 0, qTail = 0;
    int count = 0;

    visited[start] = true;
    queue[qTail++] = start;            // enqueue

    while (qHead < qTail) {
        int v = queue[qHead++];        // dequeue
        outIds[count++] = v;

        for (const EdgeNode* n = head[v]; n != nullptr; n = n->next) {
            if (!visited[n->to]) {
                visited[n->to] = true; // mark when QUEUED, so nothing is queued twice
                queue[qTail++] = n->to;
            }
        }
    }
    return count;
}

// Depth-first search, written recursively.
// Base case: nothing unvisited left to go to. Recursive step: visit each unvisited neighbour.
void PuzzleGraph::Dfs(int v, bool visited[], int outIds[], int& count) const {
    visited[v] = true;
    outIds[count++] = v;
    for (const EdgeNode* n = head[v]; n != nullptr; n = n->next) {
        if (!visited[n->to]) {
            Dfs(n->to, visited, outIds, count);
        }
    }
}

int PuzzleGraph::CollectGroupDFS(int start, int outIds[]) const {
    if (!IsValid(start)) return 0;

    bool visited[MAX_VERTICES];
    for (int i = 0; i < MAX_VERTICES; i++) visited[i] = false;

    int count = 0;
    Dfs(start, visited, outIds, count);
    return count;
}

// Start a fresh DFS from every vertex not yet visited.
// The number of fresh starts equals the number of groups.
int PuzzleGraph::CountComponents() const {
    bool visited[MAX_VERTICES];
    for (int i = 0; i < MAX_VERTICES; i++) visited[i] = false;

    int scratch[MAX_VERTICES];
    int components = 0;

    for (int v = 0; v < MAX_VERTICES; v++) {
        if (!visited[v]) {
            int count = 0;
            Dfs(v, visited, scratch, count);
            components++;
        }
    }
    return components;
}