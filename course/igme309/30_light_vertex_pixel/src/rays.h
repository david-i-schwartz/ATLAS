#pragma once
// igme/rays.h -- rays, balls, and boxes in a tree (a bounding volume hierarchy, or BVH). Examples 37 and 38.
// The box test is the slab test: Kay and Kajiya, "Ray Tracing Complex Scenes", SIGGRAPH 1986.
#include "ofMain.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace igme {

const float MISS = 1e9f;

struct Ray { glm::vec3 from, dir; };            // dir is 1 long
struct Ball { glm::vec3 at; float r; };
struct Box { glm::vec3 lo{ MISS }, hi{ -MISS }; };  // starts empty: lo is above hi

inline void grow(Box& b, const Ball& s) { b.lo = glm::min(b.lo, s.at - s.r); b.hi = glm::max(b.hi, s.at + s.r); }

// How far along the ray is the ball? MISS if it isn't hit. From inside, the answer is the far side.
inline float hitBall(const Ray& ray, const Ball& s) {
    glm::vec3 q = ray.from - s.at;
    float m = glm::dot(q, ray.dir), w = m * m - glm::dot(q, q) + s.r * s.r;     // below 0: the line passes by
    if (w < 0) return MISS;
    float t = -m - std::sqrt(w);
    if (t < 0) t = -m + std::sqrt(w);
    return t >= 0 ? t : MISS;
}

// Where does the ray enter the box, and where does it leave? For each direction, x, y, and z, the two sides are a
// slab, and the ray is in the box while it is inside all three slabs at once.
inline bool crossBox(const Ray& ray, const Box& b, float& t0, float& t1) {
    t0 = -MISS; t1 = MISS;
    for (int k = 0; k < 3; k++) {
        if (ray.dir[k] == 0) {                                                  // runs along this slab: in it or not?
            if (ray.from[k] < b.lo[k] || ray.from[k] > b.hi[k]) return false;
            continue;
        }
        float a = (b.lo[k] - ray.from[k]) / ray.dir[k], c = (b.hi[k] - ray.from[k]) / ray.dir[k];
        t0 = std::max(t0, std::min(a, c));
        t1 = std::min(t1, std::max(a, c));
    }
    return t0 <= t1 && t1 >= 0;
}
inline float enterBox(const Ray& ray, const Box& b) {                           // 0 if it starts inside
    float t0, t1;
    return crossBox(ray, b, t0, t1) ? std::max(t0, 0.f) : MISS;
}

struct Found { int ball = -1; float t = MISS; int askedBalls = 0, askedBoxes = 0; };

inline Found askEveryBall(const Ray& ray, const std::vector<Ball>& balls) {
    Found f;
    for (size_t i = 0; i < balls.size(); i++) {
        float t = hitBall(ray, balls[i]); f.askedBalls++;
        if (t < f.t) { f.t = t; f.ball = (int)i; }
    }
    return f;
}

struct Tree {
    struct Node { Box box; int first, count, left, right, level; };   // left is -1 in a last box
    std::vector<Node> nodes; std::vector<int> order;                  // order: ball numbers, grouped by last box
    const std::vector<Ball>* balls = nullptr;

    void build(const std::vector<Ball>& b, int most = 2) {            // most: balls in a last box
        balls = &b; nodes.clear(); order.resize(b.size());
        for (size_t i = 0; i < b.size(); i++) order[i] = (int)i;
        if (!b.empty()) split(0, (int)b.size(), 0, std::max(most, 1));
    }

    Found find(const Ray& ray, std::vector<int>* visited = nullptr) const {
        Found f;
        if (nodes.empty()) return f;
        f.askedBoxes = 1;
        look(0, enterBox(ray, nodes[0].box), ray, f, visited);
        return f;
    }

private:
    int split(int first, int count, int level, int most) {
        int me = (int)nodes.size();
        nodes.push_back({ Box(), first, count, -1, -1, level });
        Box all, middles;
        for (int i = first; i < first + count; i++) {
            const Ball& s = (*balls)[order[i]];
            grow(all, s);
            grow(middles, Ball{ s.at, 0 });
        }
        nodes[me].box = all;
        if (count <= most) return me;
        glm::vec3 d = middles.hi - middles.lo;
        int axis = d.x >= d.y && d.x >= d.z ? 0 : d.y >= d.z ? 1 : 2, half = count / 2;     // cut the longest side
        std::nth_element(order.begin() + first, order.begin() + first + half, order.begin() + first + count,
            [&](int a, int b) { return (*balls)[a].at[axis] < (*balls)[b].at[axis]; });
        int l = split(first, half, level + 1, most), r = split(first + half, count - half, level + 1, most);
        nodes[me].left = l; nodes[me].right = r;        // not through a reference: nodes may have moved in memory
        return me;
    }

    void look(int n, float enters, const Ray& ray, Found& f, std::vector<int>* visited) const {
        if (enters >= f.t) return;                      // a miss, or nothing in there can be nearer
        if (visited) visited->push_back(n);
        const Node& node = nodes[n];
        if (node.left < 0) {
            for (int i = node.first; i < node.first + node.count; i++) {
                float t = hitBall(ray, (*balls)[order[i]]); f.askedBalls++;
                if (t < f.t) { f.t = t; f.ball = order[i]; }
            }
            return;
        }
        int a = node.left, b = node.right;
        float ta = enterBox(ray, nodes[a].box), tb = enterBox(ray, nodes[b].box); f.askedBoxes += 2;
        if (tb < ta) { std::swap(a, b); std::swap(ta, tb); }
        look(a, ta, ray, f, visited);                   // the nearer box first, so the other may be skipped
        look(b, tb, ray, f, visited);
    }
};

} // namespace igme
