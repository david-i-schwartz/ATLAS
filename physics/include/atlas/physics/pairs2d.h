#pragma once
// atlas/physics/pairs2d.h -- which pairs are close enough to be worth testing?
//
// Testing every pair of n shapes takes n (n - 1) / 2 tests. A grid or a quadtree skips the pairs that are far
// apart. Put an upright Bounds around each shape, and call one of the three functions. They all return the
// same list: each pair (i, j) whose bounds overlap or touch, once, with i < j, in order. Then test those pairs exactly.
#include "atlas/physics/shapes2d.h"
#include <algorithm>
#include <map>
#include <utility>

namespace atlas { namespace physics {

struct Bounds { glm::vec2 lo{0.0f}, hi{0.0f}; };       // an upright box, from its lowest corner to its highest
using Pair = std::pair<int, int>;

inline Bounds bounds(const Circle& s) { return { s.c - s.r, s.c + s.r }; }
inline Bounds bounds(const Box& s) {
    glm::vec2 reach = glm::abs(s.right()) * s.half.x + glm::abs(s.up()) * s.half.y;
    return { s.c - reach, s.c + reach };
}
inline Bounds bounds(const Polygon& s) {
    Bounds b{ s.pts[0], s.pts[0] };
    for (glm::vec2 p : s.pts) b = { glm::min(b.lo, p), glm::max(b.hi, p) };
    return b;
}

inline bool overlaps(const Bounds& a, const Bounds& b) {
    return a.lo.x <= b.hi.x && b.lo.x <= a.hi.x && a.lo.y <= b.hi.y && b.lo.y <= a.hi.y;
}

// Every pair: simple, and the fastest for a few shapes.
inline std::vector<Pair> everyPair(const std::vector<Bounds>& all) {
    std::vector<Pair> pairs;
    int n = int(all.size());
    for (int i = 0; i < n; ++i)
        for (int j = i + 1; j < n; ++j)
            if (overlaps(all[i], all[j])) pairs.push_back({ i, j });
    return pairs;
}

namespace detail {

// Tests the shapes that share a cell. Two shapes can share many cells, so repeats are taken out at the end.
inline void testCell(const std::vector<int>& ids, const std::vector<Bounds>& all, std::vector<Pair>& pairs) {
    for (std::size_t a = 0; a < ids.size(); ++a)
        for (std::size_t b = a + 1; b < ids.size(); ++b)
            if (overlaps(all[ids[a]], all[ids[b]])) pairs.push_back({ ids[a], ids[b] });
}
inline std::vector<Pair> tidy(std::vector<Pair> pairs) {
    std::sort(pairs.begin(), pairs.end());
    pairs.erase(std::unique(pairs.begin(), pairs.end()), pairs.end());
    return pairs;
}

// Cuts a crowded square in four, and repeats.
inline void quarter(const Bounds& square, const std::vector<int>& ids, int level, const std::vector<Bounds>& all, std::vector<Pair>& pairs) {
    if (ids.size() <= 4 || level == 8) { testCell(ids, all, pairs); return; }
    glm::vec2 mid = (square.lo + square.hi) * 0.5f;
    for (int k = 0; k < 4; ++k) {
        Bounds part;
        part.lo = { k % 2 ? mid.x : square.lo.x, k / 2 ? mid.y : square.lo.y };
        part.hi = { k % 2 ? square.hi.x : mid.x, k / 2 ? square.hi.y : mid.y };
        std::vector<int> in;
        for (int i : ids) if (overlaps(all[i], part)) in.push_back(i);
        quarter(part, in, level + 1, all, pairs);
    }
}

} // namespace detail

// Grid: each shape goes in every cell that it reaches, so a shape of any size works. The best cell is a little
// wider than most of the shapes. A shape much larger than a cell, such as a floor, fills many cells and is slow.
inline std::vector<Pair> gridPairs(const std::vector<Bounds>& all, float cell) {
    std::map<Pair, std::vector<int>> cells;
    auto at = [&](float x) { return int(std::floor(x / cell)); };
    for (int i = 0; i < int(all.size()); ++i)
        for (int x = at(all[i].lo.x); x <= at(all[i].hi.x); ++x)
            for (int y = at(all[i].lo.y); y <= at(all[i].hi.y); ++y) cells[{ x, y }].push_back(i);
    std::vector<Pair> pairs;
    for (const auto& c : cells) detail::testCell(c.second, all, pairs);
    return detail::tidy(pairs);
}

// Quadtree: small cells where it is crowded, and large ones where it is not. It starts from a box around
// everything, so nothing can be outside.
inline std::vector<Pair> quadtreePairs(const std::vector<Bounds>& all) {
    if (all.empty()) return {};
    Bounds world = all[0];
    std::vector<int> ids;
    for (int i = 0; i < int(all.size()); ++i) {
        world = { glm::min(world.lo, all[i].lo), glm::max(world.hi, all[i].hi) };
        ids.push_back(i);
    }
    std::vector<Pair> pairs;
    detail::quarter(world, ids, 0, all, pairs);
    return detail::tidy(pairs);
}

}} // namespace atlas::physics
