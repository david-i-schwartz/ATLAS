#pragma once
// atlas/physics/trees.h -- find a few things among many, without looking at them all.
//
// Tree     a bounding volume hierarchy (BVH): boxes inside bigger boxes. It holds shapes of any size, and answers "what
//          does this ray hit first?", "what is in this area?", and "which pairs are close?".
// KdTree   it holds points, and answers "which is the closest?" and "which are within reach?".
//
// V is glm::vec2 or glm::vec3. Both answer with places in the list that you gave them.
#include "atlas/physics/pairs.h"
#include "atlas/physics/rays.h"
#include <algorithm>
#include <limits>
#include <numeric>

namespace atlas { namespace physics {

namespace detail {
template <class V> int widest(V size) {
    int axis = 0;
    for (int k = 1; k < V::length(); ++k) if (size[k] > size[axis]) axis = k;
    return axis;
}
// Where a ray goes into a box, in lengths of dir, or -1 if it misses. The box is grown by a hair, so that rounding
// can never lose a shape that fits its bounds exactly.
template <class V> float enters(const Ray<V>& ray, const Range<V>& box) {
    float in = 0.0f, out = ray.most;
    for (int k = 0; k < V::length(); ++k) {
        float hair = 1e-6f * (std::abs(box.lo[k]) + std::abs(box.hi[k]) + std::abs(ray.from[k]));
        float lo = box.lo[k] - hair - ray.from[k], hi = box.hi[k] + hair - ray.from[k], d = ray.dir[k];
        if (d == 0.0f) {
            if (lo > 0.0f || hi < 0.0f) return -1.0f;
            continue;
        }
        in = std::max(in, (d > 0.0f ? lo : hi) / d);
        out = std::min(out, (d > 0.0f ? hi : lo) / d * 1.000001f);
    }
    return in <= out ? in : -1.0f;
}
} // namespace detail

template <class V> class Tree {
public:
    Tree() = default;
    explicit Tree(const std::vector<Range<V>>& bounds) : all(bounds), ids(bounds.size()) {
        std::iota(ids.begin(), ids.end(), 0);
        if (!ids.empty()) build(0, int(ids.size()));
    }

    // Call this when things have moved a little. It is much quicker than a new tree, but the answers come slower if
    // things have moved a lot. Then make a new one. The list must be as long as before, in the same order.
    void refit(const std::vector<Range<V>>& bounds) {
        all = bounds;
        for (int n = int(nodes.size()) - 1; n >= 0; --n) nodes[n].box = nodes[n].right ? both(nodes[n + 1].box, nodes[nodes[n].right].box) : around(nodes[n]);
    }

    // Everything whose bounds overlap or touch this area, in order.
    std::vector<int> touching(const Range<V>& area) const {
        std::vector<int> found;
        if (!nodes.empty()) look(0, area, found);
        std::sort(found.begin(), found.end());
        return found;
    }

    // The same list as everyPair.
    std::vector<Pair> pairs() const {
        std::vector<Pair> found;
        for (int i = 0; i < int(all.size()); ++i) for (int j : touching(all[i])) if (j > i) found.push_back({ i, j });
        return found;
    }

    struct Found { int i; RayHit<V> hit; };
    // What does the ray hit first? test(i, ray) must do the exact test of thing number i, for example
    //     tree.cast(ray, [&](int i, const Ray<glm::vec3>& r) { return cast(r, triangles[i]); })
    // It is only called for things that the ray comes close to.
    template <class Test> std::optional<Found> cast(Ray<V> ray, Test test) const {
        std::optional<Found> best;
        if (!nodes.empty() && detail::enters(ray, nodes[0].box) >= 0.0f) shoot(0, ray, test, best);
        return best;
    }

private:
    // The left child of node n is n + 1, and `right` is the other one. A leaf has none, so its `right` is 0.
    struct Node { Range<V> box; int first, count, right; };
    std::vector<Range<V>> all;
    std::vector<int> ids;               // each node holds ids[first] to ids[first + count - 1]
    std::vector<Node> nodes;

    Range<V> around(const Node& n) const {
        Range<V> box = all[ids[n.first]];
        for (int k = 1; k < n.count; ++k) box = both(box, all[ids[n.first + k]]);
        return box;
    }
    void build(int first, int count) {
        int me = int(nodes.size());
        nodes.push_back({ {}, first, count, 0 });
        nodes[me].box = around(nodes[me]);
        if (count <= 4) return;
        // Cut across the way that the centers are most spread out, with half of them on each side.
        auto center = [&](int i) { return all[i].lo + all[i].hi; };         // twice the center, which sorts the same
        Range<V> c{ center(ids[first]), center(ids[first]) };
        for (int k = 1; k < count; ++k) { V p = center(ids[first + k]); c = both(c, Range<V>{ p, p }); }
        int axis = detail::widest(c.hi - c.lo), half = count / 2;
        auto from = ids.begin() + first;
        std::nth_element(from, from + half, from + count, [&](int i, int j) { return center(i)[axis] < center(j)[axis]; });
        build(first, half);
        nodes[me].right = int(nodes.size());
        build(first + half, count - half);
    }
    void look(int n, const Range<V>& area, std::vector<int>& found) const {
        const Node& node = nodes[n];
        if (!overlaps(node.box, area)) return;
        if (node.right) { look(n + 1, area, found); look(node.right, area, found); return; }
        for (int k = 0; k < node.count; ++k) if (int i = ids[node.first + k]; overlaps(all[i], area)) found.push_back(i);
    }
    template <class Test> void shoot(int n, Ray<V>& ray, Test& test, std::optional<Found>& best) const {
        const Node& node = nodes[n];
        if (!node.right) {
            for (int k = 0; k < node.count; ++k) {
                int i = ids[node.first + k];
                if (detail::enters(ray, all[i]) < 0.0f) continue;
                std::optional<RayHit<V>> hit = test(i, static_cast<const Ray<V>&>(ray));
                if (!hit || (best && hit->t >= best->hit.t)) continue;
                best = Found{ i, *hit };
                ray.most = hit->t;              // nothing past this matters any more
            }
            return;
        }
        // The nearer one first. Its hit makes the ray shorter, so the other can often be skipped.
        int a = n + 1, b = node.right;
        if (detail::enters(ray, nodes[b].box) < detail::enters(ray, nodes[a].box)) std::swap(a, b);
        for (int side : { a, b }) if (detail::enters(ray, nodes[side].box) >= 0.0f) shoot(side, ray, test, best);
    }
};

template <class V> class KdTree {
public:
    KdTree() = default;
    explicit KdTree(const std::vector<V>& points) : pts(points), ids(points.size()), axes(points.size()) {
        std::iota(ids.begin(), ids.end(), 0);
        build(0, int(ids.size()));
    }

    // The `count` points that are closest to p, with the closest first. There are fewer if the tree is small, or if you
    // give it a reach, which leaves out points farther than that.
    std::vector<int> closest(V p, int count, float reach = std::numeric_limits<float>::infinity()) const {
        std::vector<Near> found;                // a heap, with the farthest one on top
        if (count > 0) look(0, int(ids.size()), p, count, reach, found);
        std::sort(found.begin(), found.end());
        std::vector<int> answer;
        for (const Near& n : found) answer.push_back(n.second);
        return answer;
    }
    int closest(V p) const {                    // or -1 if the tree is empty
        std::vector<int> one = closest(p, 1);
        return one.empty() ? -1 : one[0];
    }
    // Every point within reach of p, with the closest first.
    std::vector<int> within(V p, float reach) const { return closest(p, int(ids.size()), reach); }

private:
    using Near = std::pair<float, int>;         // how far, and which
    std::vector<V> pts;
    // The point in the middle of a stretch of ids cuts the rest in two along its axis: lower ones to its left, and
    // higher ones to its right. So the tree needs no nodes.
    std::vector<int> ids, axes;

    void build(int lo, int hi) {
        if (hi - lo < 1) return;
        Range<V> box{ pts[ids[lo]], pts[ids[lo]] };
        for (int k = lo + 1; k < hi; ++k) box = both(box, Range<V>{ pts[ids[k]], pts[ids[k]] });
        int mid = (lo + hi) / 2, axis = axes[mid] = detail::widest(box.hi - box.lo);
        std::nth_element(ids.begin() + lo, ids.begin() + mid, ids.begin() + hi, [&](int i, int j) { return pts[i][axis] < pts[j][axis]; });
        build(lo, mid);
        build(mid + 1, hi);
    }
    void look(int lo, int hi, V p, int count, float reach, std::vector<Near>& found) const {
        if (lo >= hi) return;
        int mid = (lo + hi) / 2, i = ids[mid];
        float d = glm::length(pts[i] - p), side = p[axes[mid]] - pts[i][axes[mid]];
        if (d <= reach && (int(found.size()) < count || Near(d, i) < found.front())) {
            if (int(found.size()) == count) { std::pop_heap(found.begin(), found.end()); found.pop_back(); }
            found.push_back({ d, i });
            std::push_heap(found.begin(), found.end());
        }
        auto left = [&] { look(lo, mid, p, count, reach, found); };
        auto right = [&] { look(mid + 1, hi, p, count, reach, found); };
        if (side < 0.0f) left(); else right();
        // The other side can only matter if the cut is closer than the farthest one that we would keep.
        if (std::abs(side) > (int(found.size()) == count ? std::min(reach, found.front().first) : reach)) return;
        if (side < 0.0f) right(); else left();
    }
};

}} // namespace atlas::physics
