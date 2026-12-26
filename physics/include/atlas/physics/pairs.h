#pragma once
// atlas/physics/pairs.h -- which pairs are close enough to be worth testing?
//
// Testing every pair of n shapes takes n (n - 1) / 2 tests. The other ways skip most of the pairs that are far
// apart. Put bounds(shape) around each shape, and call one of the functions. They all return the same list: each
// pair (i, j) whose bounds overlap or touch, once, with i < j, in order. Then test those pairs exactly.
// All but the grid also work in 3-D. trees.h has one more way, and answers other questions too.
#include "atlas/physics/bounds.h"
#include <algorithm>
#include <map>
#include <utility>
#include <vector>

namespace atlas { namespace physics {

using Pair = std::pair<int, int>;

namespace detail {
template <class V> std::vector<Pair> everyPair(const std::vector<Range<V>>& all) {
    std::vector<Pair> pairs;
    int n = int(all.size());
    for (int i = 0; i < n; ++i)
        for (int j = i + 1; j < n; ++j)
            if (overlaps(all[i], all[j])) pairs.push_back({ i, j });
    return pairs;
}

// Tests the shapes that share a cell. Two shapes can share many cells, so repeats are taken out at the end.
template <class V> void testCell(const std::vector<int>& ids, const std::vector<Range<V>>& all, std::vector<Pair>& pairs) {
    for (std::size_t a = 0; a < ids.size(); ++a)
        for (std::size_t b = a + 1; b < ids.size(); ++b)
            if (overlaps(all[ids[a]], all[ids[b]])) pairs.push_back({ ids[a], ids[b] });
}
inline std::vector<Pair> tidy(std::vector<Pair> pairs) {
    std::sort(pairs.begin(), pairs.end());
    pairs.erase(std::unique(pairs.begin(), pairs.end()), pairs.end());
    return pairs;
}

// Cuts a crowded square in four, or a crowded cube in eight, and repeats. It stops at cells that are no wider than most of
// the shapes in them, because smaller cells would only list the same shapes again and again.
template <class V> void split(const Range<V>& cell, const std::vector<int>& ids, int level, const std::vector<Range<V>>& all, std::vector<Pair>& pairs) {
    V size(0.0f);
    for (int i : ids) size += (all[i].hi - all[i].lo) / float(ids.size());
    if (ids.size() <= 4 || level == 16 || glm::any(glm::lessThanEqual(cell.hi - cell.lo, size))) { testCell(ids, all, pairs); return; }
    V mid = (cell.lo + cell.hi) * 0.5f;
    for (int part = 0; part < 1 << V::length(); ++part) {
        Range<V> piece = cell;
        for (int k = 0; k < V::length(); ++k) (part >> k & 1 ? piece.lo : piece.hi)[k] = mid[k];
        std::vector<int> in;
        for (int i : ids) if (overlaps(all[i], piece)) in.push_back(i);
        split(piece, in, level + 1, all, pairs);
    }
}
// It starts from a square or a cube around everything, so nothing can be outside.
template <class V> std::vector<Pair> splitPairs(const std::vector<Range<V>>& all) {
    if (all.empty()) return {};
    Range<V> world = all[0];
    std::vector<int> ids;
    for (int i = 0; i < int(all.size()); ++i) {
        world = both(world, all[i]);
        ids.push_back(i);
    }
    V size = world.hi - world.lo;
    float side = 0.0f;
    for (int k = 0; k < V::length(); ++k) side = std::max(side, size[k]);
    world.hi = glm::max(world.hi, world.lo + side);         // max, so that rounding can't leave the last one out
    std::vector<Pair> pairs;
    split(world, ids, 0, all, pairs);
    return tidy(pairs);
}

// Sorts by where each one starts along one axis, and then looks only at those that start before this one ends.
template <class V> std::vector<Pair> sweepPairs(const std::vector<Range<V>>& all) {
    V mean(0.0f), spread(0.0f);
    for (const Range<V>& b : all) mean += (b.lo + b.hi) * (0.5f / float(all.size()));
    std::vector<int> order;
    for (int i = 0; i < int(all.size()); ++i) {
        V d = (all[i].lo + all[i].hi) * 0.5f - mean;
        spread += d * d;
        order.push_back(i);
    }
    int axis = 0;                                       // the one along which they are most spread out
    for (int k = 1; k < V::length(); ++k) if (spread[k] > spread[axis]) axis = k;
    std::sort(order.begin(), order.end(), [&](int i, int j) { return all[i].lo[axis] < all[j].lo[axis]; });
    std::vector<Pair> pairs;
    for (std::size_t a = 0; a < order.size(); ++a)
        for (std::size_t b = a + 1; b < order.size() && all[order[b]].lo[axis] <= all[order[a]].hi[axis]; ++b)
            if (overlaps(all[order[a]], all[order[b]])) pairs.push_back(std::minmax(order[a], order[b]));
    return tidy(pairs);
}

} // namespace detail

// Every pair: simple, and the fastest for a few shapes.
inline std::vector<Pair> everyPair(const std::vector<Bounds>& all) { return detail::everyPair(all); }
inline std::vector<Pair> everyPair(const std::vector<Bounds3>& all) { return detail::everyPair(all); }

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

// Quadtree, and in 3-D, octree: small cells where it is crowded, and large ones where it is not.
inline std::vector<Pair> quadtreePairs(const std::vector<Bounds>& all) { return detail::splitPairs(all); }
inline std::vector<Pair> octreePairs(const std::vector<Bounds3>& all) { return detail::splitPairs(all); }

// Sort and sweep: no cells to choose, and little to store. It does best when things are spread out along one axis,
// such as cars on a road.
inline std::vector<Pair> sweepPairs(const std::vector<Bounds>& all) { return detail::sweepPairs(all); }
inline std::vector<Pair> sweepPairs(const std::vector<Bounds3>& all) { return detail::sweepPairs(all); }

}} // namespace atlas::physics
