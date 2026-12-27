#pragma once
// atlas/physics/bsp.h -- a BSP tree (binary space partition): it cuts space in two along a wall, then each half along
// another wall, and so on, until every part is either all solid or all empty. (H. Fuchs, Z. Kedem, and B. Naylor, "On
// visible surface generation by a priori tree structures", 1980.)
//
// It answers "is this point inside?" and "what does this ray hit first?" for a level or a shape with dents and holes, and
// it gives an order for drawing the walls from back to front. The walls can't move: a new shape needs a new tree.
//
// V is glm::vec2, with walls that are Segments, or glm::vec3, with walls that are Triangles. The walls must close, and
// solid shapes must not overlap. Seen from outside, a triangle's corners go counterclockwise. In 2D, solid is on the left
// as you go from a to b. To make a room in solid ground, turn its walls the other way.
#include "atlas/physics/bounds.h"
#include "atlas/physics/rays.h"
#include <algorithm>
#include <cmath>
#include <optional>
#include <vector>

namespace atlas { namespace physics {

// A wall, or the part of one that a cut left over. In 2D it has two points. In 3D it is flat and convex.
template <class V> struct Piece {
    std::vector<V> pts;
    int wall = 0;               // its place in the list that you gave
};

template <class V> class Bsp {
public:
    Bsp() = default;
    explicit Bsp(const std::vector<Segment<glm::vec2>>& walls) {
        std::vector<Work> all;
        for (int i = 0; i < int(walls.size()); ++i) {
            glm::vec2 e = walls[i].b - walls[i].a;
            add(all, { { walls[i].a, walls[i].b }, i }, glm::vec2(e.y, -e.x));
        }
        start(all);
    }
    explicit Bsp(const std::vector<Triangle<glm::vec3>>& walls) {
        std::vector<Work> all;
        for (int i = 0; i < int(walls.size()); ++i) {
            const Triangle<glm::vec3>& t = walls[i];
            add(all, { { t.a, t.b, t.c }, i }, glm::cross(t.b - t.a, t.c - t.a));
        }
        start(all);
    }

    // Is p inside something solid? For a point right on a wall, the answer can be either one.
    bool inside(V p) const {
        int n = top;
        while (n >= 0) n = height(nodes[n], p) > 0.0f ? nodes[n].front : nodes[n].back;
        return n == Solid;
    }

    // The first wall that the ray hits on its way into something solid, and where. It can't slip through between two walls.
    // A ray that starts inside a solid hits it at once, and then i is -1.
    struct Found { int i; RayHit<V> hit; };
    std::optional<Found> cast(const Ray<V>& ray) const { return shoot(top, ray, 0.0f, ray.most, -1); }

    // Is there nothing solid between a and b?
    bool sees(V a, V b) const { return a == b ? !inside(a) : !cast(Ray<V>{ a, b - a, 1.0f }); }

    // Calls draw(piece) for every piece of a wall, so that each one comes after all that it can hide from the eye.
    template <class Draw> void backToFront(V eye, Draw draw) const { paint(top, eye, draw); }

    // How many pieces there are. Cuts make more pieces than walls.
    int size() const { return int(pieces.size()); }

private:
    enum { Empty = -1, Solid = -2 };            // these stand in for a child that needs no more cuts
    struct Node { Plane<V> cut; int front, back, first, count; };   // it holds the pieces that lie in its cut
    struct Work { Piece<V> piece; Plane<V> plane; };
    std::vector<Node> nodes;
    std::vector<Piece<V>> pieces;
    int top = Empty;
    float hair = 0.0f;                          // closer to a cut than this counts as in it

    static float height(const Node& n, V p) { return glm::dot(n.cut.n, p) - n.cut.d; }

    static void add(std::vector<Work>& all, Piece<V> piece, V out) {
        float size = glm::length(out);
        if (!(size > 0.0f)) return;             // a wall with no size
        V n = out / size;
        all.push_back({ piece, { n, glm::dot(n, piece.pts[0]) } });
    }
    void start(std::vector<Work>& all) {
        float most = 0.0f;
        for (const Work& w : all) for (V p : w.piece.pts) for (int k = 0; k < V::length(); ++k) most = std::max(most, std::abs(p[k]));
        hair = 4e-6f * most;
        if (!all.empty()) top = build(all);
    }

    // On which sides of the plane does it have points? 1: in front, 2: behind, 3: both, 0: neither, so it lies in the plane.
    int sides(const Piece<V>& piece, const Plane<V>& plane) const {
        int s = 0;
        for (V p : piece.pts) { float h = glm::dot(plane.n, p) - plane.d; s |= h > hair ? 1 : h < -hair ? 2 : 0; }
        return s;
    }

    // The wall whose plane cuts few others, and leaves about as many in front as behind. It tries up to 16 of them.
    const Plane<V>& choose(const std::vector<Work>& all) const {
        std::size_t best = 0, tries = std::min<std::size_t>(16, all.size());
        long least = -1;
        for (std::size_t t = 0; t < tries; ++t) {
            std::size_t i = t * all.size() / tries;
            long count[4] = {};
            for (const Work& w : all) ++count[sides(w.piece, all[i].plane)];
            long cost = 8 * count[3] + std::abs(count[1] - count[2]);
            if (least < 0 || cost < least) { least = cost; best = i; }
        }
        return all[best].plane;
    }

    int build(const std::vector<Work>& all) {
        Plane<V> cut = choose(all);
        std::vector<Work> front, back;
        int me = int(nodes.size()), first = int(pieces.size());
        for (const Work& w : all) {
            int s = sides(w.piece, cut);
            if (s == 0) pieces.push_back(w.piece);
            else if (s == 1) front.push_back(w);
            else if (s == 2) back.push_back(w);
            else split(w, cut, front, back);
        }
        nodes.push_back({ cut, Empty, Solid, first, int(pieces.size()) - first });
        // A part with no walls in it is all solid or all empty, and the wall in this cut tells which: solid is behind it.
        if (!front.empty()) { int n = build(front); nodes[me].front = n; }
        if (!back.empty()) { int n = build(back); nodes[me].back = n; }
        return me;
    }

    void split(const Work& w, const Plane<V>& cut, std::vector<Work>& front, std::vector<Work>& back) const {
        Work f{ { {}, w.piece.wall }, w.plane }, b = f;
        const std::vector<V>& pts = w.piece.pts;
        std::size_t edges = V::length() == 2 ? 1 : pts.size();
        for (std::size_t i = 0; i < pts.size(); ++i) {
            V p = pts[i];
            float h = glm::dot(cut.n, p) - cut.d;
            if (h >= -hair) f.piece.pts.push_back(p);
            if (h <= hair) b.piece.pts.push_back(p);
            if (i >= edges) continue;
            V q = pts[(i + 1) % pts.size()];
            float k = glm::dot(cut.n, q) - cut.d;
            if (!((h > hair && k < -hair) || (h < -hair && k > hair))) continue;
            // Always from the front to the back, so that two walls that share this edge get the very same point.
            V c = h > 0.0f ? p + (q - p) * (h / (h - k)) : q + (p - q) * (k / (k - h));
            f.piece.pts.push_back(c);
            b.piece.pts.push_back(c);
        }
        front.push_back(f);
        back.push_back(b);
    }

    // The part of the ray from t = in to t = out is inside node n. It came in through the cut of node `through`.
    std::optional<Found> shoot(int n, const Ray<V>& ray, float in, float out, int through) const {
        while (n >= 0) {
            const Node& node = nodes[n];
            float h = height(node, ray.from), toward = glm::dot(node.cut.n, ray.dir);
            if (toward == 0.0f) { n = h >= 0.0f ? node.front : node.back; continue; }
            float t = -h / toward;
            int before = toward < 0.0f ? node.front : node.back, after = toward < 0.0f ? node.back : node.front;
            if (t >= out) { n = before; continue; }
            if (t > in) {
                if (std::optional<Found> found = shoot(before, ray, in, t, through)) return found;
                in = t;
                through = n;
            }
            n = after;
        }
        if (n != Solid) return std::nullopt;
        if (through < 0) return Found{ -1, *detail::rayInside(ray) };
        const Node& node = nodes[through];
        V p = ray.from + ray.dir * in, facing = glm::dot(node.cut.n, ray.dir) < 0.0f ? node.cut.n : -node.cut.n;
        return Found{ wallAt(node, p), { in, p, facing } };
    }

    // The wall in this node's cut that p is on. Rounding can put p a hair outside, so it takes the best one.
    int wallAt(const Node& node, V p) const {
        int best = -1;
        float least = 0.0f;
        for (int k = node.first; k < node.first + node.count; ++k) {
            float off = outside(pieces[k], p, node.cut.n);
            if (best < 0 || off < least) { best = pieces[k].wall; least = off; }
        }
        return best;
    }
    static float outside(const Piece<glm::vec2>& s, glm::vec2 p, glm::vec2) {
        glm::vec2 u = glm::normalize(s.pts[1] - s.pts[0]);
        return std::max(glm::dot(u, s.pts[0] - p), glm::dot(u, p - s.pts[1]));
    }
    static float outside(const Piece<glm::vec3>& s, glm::vec3 p, glm::vec3 n) {
        glm::vec3 middle(0.0f);
        for (glm::vec3 q : s.pts) middle += q / float(s.pts.size());
        float most = -std::numeric_limits<float>::infinity();
        for (std::size_t i = 0; i < s.pts.size(); ++i) {
            glm::vec3 a = s.pts[i], side = glm::cross(s.pts[(i + 1) % s.pts.size()] - a, n);
            float size = glm::length(side);
            if (size == 0.0f) continue;
            if (glm::dot(side, middle - a) > 0.0f) side = -side;                // out of the piece
            most = std::max(most, glm::dot(side, p - a) / size);
        }
        return most;
    }

    template <class Draw> void paint(int n, V eye, Draw& draw) const {
        if (n < 0) return;
        const Node& node = nodes[n];
        bool inFront = height(node, eye) > 0.0f;
        paint(inFront ? node.back : node.front, eye, draw);
        for (int k = node.first; k < node.first + node.count; ++k) draw(pieces[k]);
        paint(inFront ? node.front : node.back, eye, draw);
    }
};

// The walls of a shape, ready for a Bsp. A Polygon may have dents here, and its corners may go either way around.
inline std::vector<Segment<glm::vec2>> walls(const Polygon& s) {
    float area = 0.0f;
    std::size_t count = s.pts.size();
    for (std::size_t i = 0; i < count; ++i) {
        glm::vec2 p = s.pts[i] - s.pts[0], q = s.pts[(i + 1) % count] - s.pts[0];
        area += p.x * q.y - p.y * q.x;
    }
    std::vector<Segment<glm::vec2>> all;
    for (std::size_t i = 0; i < count; ++i) {
        glm::vec2 a = s.pts[i], b = s.pts[(i + 1) % count];
        if (area > 0.0f) all.push_back({ a, b }); else all.push_back({ b, a });
    }
    return all;
}
inline std::vector<Triangle<glm::vec3>> walls(const Hull& s) {
    std::vector<Triangle<glm::vec3>> all;
    for (const std::array<int, 3>& f : s.faces) all.push_back({ s.pts[f[0]], s.pts[f[1]], s.pts[f[2]] });
    return all;
}

}} // namespace atlas::physics
