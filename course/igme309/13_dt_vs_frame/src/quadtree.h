#pragma once
// igme/quadtree.h -- broad phase three ways: brute force, uniform grid (hash), quadtree. Used by example 23 and the tests.
#include "ofMain.h"
#include <algorithm>
#include <memory>
#include <unordered_map>
#include <utility>
#include <vector>

namespace igme {

struct Circle { glm::vec2 p; float r; };
using Pair = std::pair<int, int>;                       // (i, j) with i < j
inline bool overlaps(const Circle& a, const Circle& b) { return glm::distance(a.p, b.p) < a.r + b.r; }
inline ofRectangle aabbOf(const Circle& o) { return ofRectangle(o.p.x - o.r, o.p.y - o.r, 2 * o.r, 2 * o.r); }
inline void finish(std::vector<Pair>& out) { std::sort(out.begin(), out.end()); out.erase(std::unique(out.begin(), out.end()), out.end()); }

inline void bruteForcePairs(const std::vector<Circle>& o, std::vector<Pair>& out, long* tests = nullptr) {
    out.clear(); long n = 0;
    for (size_t i = 0; i < o.size(); i++) for (size_t j = i + 1; j < o.size(); j++) { n++; if (overlaps(o[i], o[j])) out.push_back({ (int)i, (int)j }); }
    if (tests) *tests = n;
}

// Uniform grid: hash (cx, cy) to a cell; test this cell and its 8 neighbors; j > i so every pair counts once.
// Correct only while cell >= 2 * (largest radius): a bigger object can touch something two cells away.
inline void gridPairs(const std::vector<Circle>& o, float cell, std::vector<Pair>& out, long* tests = nullptr) {
    out.clear(); long n = 0;
    std::unordered_map<long long, std::vector<int>> cells;
    auto key = [](int cx, int cy) { return ((long long)(unsigned)cx << 32) | (unsigned)cy; };   // unsigned: cells left of 0 must not shift a negative
    for (size_t i = 0; i < o.size(); i++) cells[key((int)floor(o[i].p.x / cell), (int)floor(o[i].p.y / cell))].push_back((int)i);
    for (size_t i = 0; i < o.size(); i++) {
        int cx = (int)floor(o[i].p.x / cell), cy = (int)floor(o[i].p.y / cell);
        for (int dx = -1; dx <= 1; dx++) for (int dy = -1; dy <= 1; dy++) {
            auto it = cells.find(key(cx + dx, cy + dy)); if (it == cells.end()) continue;
            for (int j : it->second) if (j > (int)i) { n++; if (overlaps(o[i], o[j])) out.push_back({ (int)i, j }); }
        }
    }
    finish(out); if (tests) *tests = n;
}

// Quadtree: a node holds a few ids, or four children. insert splits a full node; query visits only nodes touching the range.
// An object that is not fully inside the world goes in the root's `outside` list, and every query returns that list too.
struct QuadTree {
    ofRectangle bounds; int capacity, depth; std::vector<int> ids, outside; std::unique_ptr<QuadTree> kids[4];
    QuadTree(ofRectangle b, int cap, int d = 0) : bounds(b), capacity(cap), depth(d) {}
    bool holds(const ofRectangle& r) const {
        return r.x >= bounds.x && r.y >= bounds.y && r.x + r.width <= bounds.x + bounds.width && r.y + r.height <= bounds.y + bounds.height;
    }
    void insert(int id, const std::vector<Circle>& o) {
        ofRectangle box = aabbOf(o[id]);
        if (depth == 0 && !holds(box)) { outside.push_back(id); return; }     // only the root sees these; the children cover the world, not beyond it
        if (!bounds.intersects(box)) return;
        if (!kids[0] && ((int)ids.size() < capacity || depth >= 8)) { ids.push_back(id); return; }
        if (!kids[0]) {
            float hw = bounds.width / 2, hh = bounds.height / 2;
            kids[0] = std::make_unique<QuadTree>(ofRectangle(bounds.x, bounds.y, hw, hh), capacity, depth + 1);
            kids[1] = std::make_unique<QuadTree>(ofRectangle(bounds.x + hw, bounds.y, hw, hh), capacity, depth + 1);
            kids[2] = std::make_unique<QuadTree>(ofRectangle(bounds.x, bounds.y + hh, hw, hh), capacity, depth + 1);
            kids[3] = std::make_unique<QuadTree>(ofRectangle(bounds.x + hw, bounds.y + hh, hw, hh), capacity, depth + 1);
            for (int old : ids) for (auto& k : kids) k->insert(old, o);
            ids.clear();
        }
        for (auto& k : kids) k->insert(id, o);                                 // an object may land in several children
    }
    void query(const ofRectangle& range, std::vector<int>& out) const {
        for (int id : outside) out.push_back(id);                              // empty except at the root
        if (!bounds.intersects(range)) return;
        for (int id : ids) out.push_back(id);
        if (kids[0]) for (auto& k : kids) k->query(range, out);
    }
    int nodeCount() const { int n = 1; if (kids[0]) for (auto& k : kids) n += k->nodeCount(); return n; }
    template <class F> void visit(F f) const { f(bounds); if (kids[0]) for (auto& k : kids) k->visit(f); }
};
inline void quadtreePairs(const std::vector<Circle>& o, ofRectangle world, int capacity, std::vector<Pair>& out, long* tests = nullptr, std::unique_ptr<QuadTree>* keep = nullptr) {
    out.clear(); long n = 0;
    auto tree = std::make_unique<QuadTree>(world, capacity);
    for (size_t i = 0; i < o.size(); i++) tree->insert((int)i, o);
    std::vector<int> cand;
    for (size_t i = 0; i < o.size(); i++) {
        cand.clear(); tree->query(aabbOf(o[i]), cand);
        std::sort(cand.begin(), cand.end()); cand.erase(std::unique(cand.begin(), cand.end()), cand.end());
        for (int j : cand) if (j > (int)i) { n++; if (overlaps(o[i], o[j])) out.push_back({ (int)i, j }); }
    }
    finish(out); if (tests) *tests = n;
    if (keep) *keep = std::move(tree);
}

} // namespace igme
