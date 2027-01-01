#pragma once
// igme/astar.h -- A* on a grid with parents as indices into one vector. Used by a1_grid_starter and the tests.
#include <cmath>
#include <cstdlib>
#include <vector>

namespace igme {

struct GridNode { bool wall = false, closed = false, open = false; float g = 1e9f, f = 1e9f; int parent = -1; };

struct GridSearch {
    int cols = 0, rows = 0, start = 0, goal = 0, current = -1, expansions = 0;
    bool useHeuristic = true, done = false, found = false;
    std::vector<GridNode> nodes; std::vector<int> openList; std::vector<int> path;

    void init(int c, int r) { cols = c; rows = r; nodes.assign(c * r, GridNode()); start = idx(1, 1); goal = idx(c - 2, r - 2); reset(); }
    int idx(int x, int y) const { return y * cols + x; }
    void reset() {
        for (auto& n : nodes) { n.closed = n.open = false; n.g = n.f = 1e9f; n.parent = -1; }
        openList.clear(); path.clear(); done = found = false; expansions = 0; current = -1;
        nodes[start].g = 0; nodes[start].f = heuristic(start); nodes[start].open = true; openList.push_back(start);
    }
    float heuristic(int i) const { return useHeuristic ? (float)(std::abs(i % cols - goal % cols) + std::abs(i / cols - goal / cols)) : 0.f; }   // Manhattan; 0 = Dijkstra
    bool step() {                                                  // one expansion; true when finished
        if (done) return true;
        if (openList.empty()) { done = true; return true; }
        size_t best = 0;
        for (size_t i = 1; i < openList.size(); i++) if (nodes[openList[i]].f < nodes[openList[best]].f) best = i;
        current = openList[best]; openList.erase(openList.begin() + best);
        nodes[current].open = false; nodes[current].closed = true; expansions++;
        if (current == goal) { for (int i = goal; i != -1; i = nodes[i].parent) path.push_back(i); done = found = true; return true; }
        int cx = current % cols, cy = current / cols;
        const int dx[4] = { 1, -1, 0, 0 }, dy[4] = { 0, 0, 1, -1 };
        for (int k = 0; k < 4; k++) {
            int nx = cx + dx[k], ny = cy + dy[k];
            if (nx < 0 || ny < 0 || nx >= cols || ny >= rows) continue;
            int n = idx(nx, ny);
            if (nodes[n].wall || nodes[n].closed) continue;
            float g = nodes[current].g + 1;
            if (g < nodes[n].g) { nodes[n].g = g; nodes[n].f = g + heuristic(n); nodes[n].parent = current; if (!nodes[n].open) { nodes[n].open = true; openList.push_back(n); } }
        }
        return false;
    }
    void run() { while (!step()) {} }
};

} // namespace igme
