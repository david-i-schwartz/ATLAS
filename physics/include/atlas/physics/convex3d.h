#pragma once
// atlas/physics/convex3d.h -- how far apart are any two convex shapes, do they overlap, and which way out is shortest?
//
// closestConvex(a, b) gives the closest points of two convex shapes, in 2D or in 3D. overlapConvex(a, b) is the 3D version
// of the one in convex2d.h. The idea is the same as there: only ask a shape which of its points is farthest along d. So to
// add your own shape, write center(shape) and farthest(shape, d) beside it, where d is a unit vector.
//
// GJK is from Gilbert, Johnson, and Keerthi, "A Fast Procedure for Computing the Distance Between Complex Objects in
// Three-Dimensional Space" (1988). EPA is from G. van den Bergen, "Proximity Queries and Penetration Depth Computation on
// 3D Game Objects" (2001).
#include "atlas/physics/convex2d.h"
#include "atlas/physics/hull.h"
#include "atlas/physics/overlap3d.h"
#include <functional>

namespace atlas { namespace physics {

struct Ellipsoid {
    glm::vec3 c{0.0f};                      // center
    glm::vec3 half{0.0f};                   // half of its size along each of its own axes. All must be above 0
    glm::quat q{1.0f, 0.0f, 0.0f, 0.0f};    // how it is turned
};
struct Cylinder {
    glm::vec3 a{0.0f}, b{0.0f};             // the middles of its two flat ends, which must not be in the same place
    float r = 0.0f;
};

inline glm::vec3 center(const Sphere& s) { return s.c; }
inline glm::vec3 center(const Box3& s) { return s.c; }
inline glm::vec3 center(const Ellipsoid& s) { return s.c; }
inline glm::vec3 center(const Capsule3& s) { return (s.a + s.b) * 0.5f; }
inline glm::vec3 center(const Cylinder& s) { return (s.a + s.b) * 0.5f; }
template <class V> V center(const Segment<V>& s) { return (s.a + s.b) * 0.5f; }
template <class V> V center(const Triangle<V>& s) { return (s.a + s.b + s.c) / 3.0f; }
inline glm::vec3 center(const Hull& s) {
    glm::vec3 sum(0.0f);
    for (glm::vec3 p : s.pts) sum += p;
    return sum / float(s.pts.size());
}

inline glm::vec3 farthest(const Sphere& s, glm::vec3 d) { return s.c + d * s.r; }
inline glm::vec3 farthest(const Box3& s, glm::vec3 d) {
    glm::vec3 own = glm::conjugate(s.q) * d;            // d, as the box sees it
    return s.c + s.q * glm::vec3(own.x < 0.0f ? -s.half.x : s.half.x, own.y < 0.0f ? -s.half.y : s.half.y, own.z < 0.0f ? -s.half.z : s.half.z);
}
inline glm::vec3 farthest(const Ellipsoid& s, glm::vec3 d) { return s.c + s.q * (glm::normalize(glm::conjugate(s.q) * d * s.half) * s.half); }
inline glm::vec3 farthest(const Capsule3& s, glm::vec3 d) { return (glm::dot(s.b - s.a, d) > 0.0f ? s.b : s.a) + d * s.r; }
inline glm::vec3 farthest(const Cylinder& s, glm::vec3 d) {
    glm::vec3 u = glm::normalize(s.b - s.a), out = d - u * glm::dot(d, u);      // the part of d across the cylinder
    out -= u * glm::dot(out, u);                        // again: if d is nearly along u, rounding leaves some behind
    float len = glm::length(out);
    return (glm::dot(u, d) > 0.0f ? s.b : s.a) + (len > 1e-6f ? out * (s.r / len) : glm::vec3(0.0f));
}
template <class V> V farthest(const Segment<V>& s, V d) { return glm::dot(s.b - s.a, d) > 0.0f ? s.b : s.a; }
template <class V> V farthest(const Triangle<V>& s, V d) {
    V best = glm::dot(s.b - s.a, d) > 0.0f ? s.b : s.a;
    return glm::dot(s.c - best, d) > 0.0f ? s.c : best;
}
inline glm::vec3 farthest(const Hull& s, glm::vec3 d) {
    glm::vec3 best = s.pts[0];
    for (glm::vec3 p : s.pts) if (glm::dot(p - best, d) > 0.0f) best = p;
    return best;
}

namespace detail {

template <class V> struct Twice;                        // the same vector with twice the digits
template <> struct Twice<glm::vec2> { using type = glm::dvec2; };
template <> struct Twice<glm::vec3> { using type = glm::dvec3; };

// A point of a - b, and the two points that made it.
template <class V> struct Corner {
    V a{0.0f}, b{0.0f};
    typename Twice<V>::type w{0.0};
};
template <class A, class B, class D> auto cornerAlong(const A& a, const B& b, D dir) {
    using V = decltype(center(a));
    V d(glm::normalize(dir));
    d = glm::normalize(d);
    Corner<V> c{ farthest(a, d), farthest(b, -d), {} };
    c.w = D(c.a) - D(c.b);
    return c;
}

// A short list that lives in place, so that making one asks for no memory. GJK never keeps more than four of anything.
template <class T> struct Few {
    std::array<T, 4> v{};
    int n = 0;
    void push_back(const T& x) { v[n++] = x; }
    std::size_t size() const { return std::size_t(n); }
    const T& operator[](std::size_t i) const { return v[i]; }
    const T* begin() const { return v.data(); }
    const T* end() const { return v.data() + n; }
};

// What GJK knows at the end: up to four corners of a - b, and how to mix them to get the point closest to the origin.
template <class V> struct Nearest {
    Few<Corner<V>> at;
    Few<double> mix;                                    // one for each corner. They are above 0 and add up to 1
    typename Twice<V>::type w{0.0};                     // that point
    double least = 0.0;                                 // a - b is at least this far from the origin
};

// The point closest to the origin on a point, a line, a triangle, or a solid with these corners. It tries every choice of
// corners that uses the newest one: without it, nothing could be closer than before. For each choice it solves for the closest point of the whole line or plane through them, which only counts if it
// is between them. The best of those is the answer, and the corners that it doesn't use are dropped.
template <class V> void keepNearest(Nearest<V>& s) {
    using D = typename Twice<V>::type;
    const int n = int(s.at.size());
    Nearest<V> best;
    double bestLength = std::numeric_limits<double>::infinity();
    for (int choice = 1 << (n - 1); choice < 1 << n; ++choice) {
        int used[4] = {}, count = 0;
        for (int k = 0; k < n; ++k) if (choice >> k & 1) used[count++] = k;
        // The closest point is p0 + x1 e1 + x2 e2 + ..., and it is square to every edge e.
        D p0 = s.at[used[0]].w, e[3];
        double m[3][4] = {};
        const int rows = count - 1;
        for (int i = 0; i < rows; ++i) e[i] = s.at[used[i + 1]].w - p0;
        for (int i = 0; i < rows; ++i) {
            for (int j = 0; j < rows; ++j) m[i][j] = glm::dot(e[i], e[j]);
            m[i][3] = -glm::dot(e[i], p0);
        }
        bool ok = true;
        for (int i = 0; i < rows && ok; ++i) {          // solve by elimination
            ok = m[i][i] > 1e-12 * glm::dot(e[i], e[i]);        // if not, the corners are in one line or plane, and fewer will do
            for (int r = 0; r < rows && ok; ++r) {
                if (r == i) continue;
                double times = m[r][i] / m[i][i];
                for (int c = i; c < 4; ++c) m[r][c] -= times * m[i][c];
            }
        }
        if (!ok) continue;
        double mix[4] = { 1.0, 0.0, 0.0, 0.0 };
        D w = p0;
        for (int i = 0; i < rows; ++i) { mix[i + 1] = m[i][3] / m[i][i]; mix[0] -= mix[i + 1]; w += e[i] * mix[i + 1]; }
        for (int i = 0; i < count; ++i) ok = ok && mix[i] >= 0.0;
        double len = count == V::length() + 1 ? 0.0 : glm::length(w);           // all around it: the origin is inside
        if (!ok || len >= bestLength) continue;
        bestLength = len;
        best.at.n = best.mix.n = 0;
        for (int i = 0; i < count; ++i) { best.at.push_back(s.at[used[i]]); best.mix.push_back(mix[i]); }
        best.w = len > 0.0 ? w : D(0.0);
    }
    best.least = s.least;
    s = best;
}

// GJK: from the closest point so far, look toward the origin for a corner that is closer. When nothing reaches more than
// a hair closer, that is the answer. If all you need to know is that they are more than `enough` apart, it can stop sooner.
template <class A, class B> auto nearest(const A& a, const B& b, double enough = std::numeric_limits<double>::infinity()) {
    using V = decltype(center(a));
    using D = typename Twice<V>::type;
    Nearest<V> s;
    D start = D(center(a)) - D(center(b)), ahead(0.0);
    ahead[0] = 1.0;
    s.at.push_back(cornerAlong(a, b, glm::length(start) > TINY ? -start : ahead));
    s.mix.push_back(1.0);
    s.w = s.at[0].w;
    for (int i = 0; i < 100; ++i) {
        double len = glm::length(s.w);
        if (len <= 1e-9) break;                                         // they meet
        Corner<V> c = cornerAlong(a, b, -s.w);
        s.least = std::max(s.least, glm::dot(c.w, s.w) / len);          // all of a - b is on the far side of this
        if (s.least > enough) break;
        if (len - s.least <= 1e-6 * std::max(1.0, len)) break;
        Nearest<V> next = s;
        next.at.push_back(c);
        keepNearest(next);
        if (glm::length(next.w) >= len) break;                          // rounding: this is as close as it gets
        s = next;
    }
    return s;
}

// Corners of a - b that make a solid. It adds to the ones that GJK found. If a - b is flat, there are fewer than four.
template <class A, class B> std::vector<glm::dvec3> solid(const A& a, const B& b, const Nearest<glm::vec3>& s) {
    std::vector<glm::dvec3> p;
    for (const Corner<glm::vec3>& c : s.at) p.push_back(c.w);
    auto tryBoth = [&](glm::dvec3 d) {                                  // is there a corner farther along d or -d than p[0]?
        for (double side : { 1.0, -1.0 }) {
            glm::dvec3 w = cornerAlong(a, b, d * side).w;
            if (std::abs(glm::dot(w - p[0], glm::normalize(d))) > TINY) { p.push_back(w); return true; }
        }
        return false;
    };
    const glm::dvec3 axes[3] = { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } };
    for (int k = 0; k < 3 && p.size() < 2; ++k) tryBoth(axes[k]);
    if (p.size() == 2) {
        for (int k = 0; k < 3 && p.size() < 3; ++k) {
            glm::dvec3 d = glm::cross(p[1] - p[0], axes[k]);
            if (glm::length(d) > 0.1 * glm::length(p[1] - p[0])) tryBoth(d);
        }
    }
    if (p.size() == 3) tryBoth(glm::cross(p[1] - p[0], p[2] - p[0]));
    return p;
}

// EPA: push out the face nearest the origin, until it is on the outside of a - b. The faces wait in a heap, with the
// nearest on top, so finding it does not mean looking at all of them.
template <class A, class B> Hit3 epa3(const A& a, const B& b, const Nearest<glm::vec3>& s) {
    Skin skin;
    skin.faces.reserve(64);
    skin.pts = solid(a, b, s);
    if (skin.pts.size() < 4) {                                          // flat: they can slide apart, with nothing to push out of
        glm::dvec3 n(0.0, 1.0, 0.0);
        if (skin.pts.size() == 3) n = glm::normalize(glm::cross(skin.pts[1] - skin.pts[0], skin.pts[2] - skin.pts[0]));
        else if (skin.pts.size() == 2) {
            glm::dvec3 e = glm::abs(skin.pts[1] - skin.pts[0]);
            n = glm::normalize(glm::cross(skin.pts[1] - skin.pts[0], e.x <= e.y && e.x <= e.z ? glm::dvec3(1, 0, 0) : e.y <= e.z ? glm::dvec3(0, 1, 0) : glm::dvec3(0, 0, 1)));
        }
        return { glm::vec3(n), 0.0f };
    }
    skin.start(0, 1, 2, 3);
    Hit3 best{ glm::vec3(0.0f, 1.0f, 0.0f), std::numeric_limits<float>::infinity() };
    std::vector<std::pair<double, int>> heap;
    heap.reserve(64);
    std::size_t added = 0;
    for (int i = 0; i < 200; ++i) {
        for (; added < skin.faces.size(); ++added) {
            if (skin.faces[added].n == glm::dvec3(0.0)) continue;
            heap.push_back({ skin.faces[added].d, int(added) });
            std::push_heap(heap.begin(), heap.end(), std::greater<>());
        }
        while (!heap.empty() && skin.faces[heap[0].second].gone) { std::pop_heap(heap.begin(), heap.end(), std::greater<>()); heap.pop_back(); }
        if (heap.empty()) break;
        const int side = heap[0].second;
        const double nearBy = heap[0].first;
        glm::dvec3 n = skin.faces[side].n, w = cornerAlong(a, b, n).w;
        // Everything is behind w along n, so moving b this far is a true way out. Keep the shortest one.
        double out = glm::dot(w, n);
        if (out < double(best.depth)) best = { glm::vec3(n), float(out) };
        if (double(best.depth) - nearBy <= 1e-4) break;                   // a curve is never exact, so 0.1 mm is close enough
        if (out - nearBy <= 1e-9) break;
        skin.pts.push_back(w);
        skin.grow(int(skin.pts.size()) - 1, side, 1e-10);
    }
    best.depth = std::max(best.depth, 0.0f);
    return best;
}

// A ball is a point with a round coat, and a capsule is a line with one. bare(s) is the shape without its coat, and
// coat(s) is how thick that was. Flat and thin things are what GJK and EPA are good at, and curves are what they are bad at.
template <class S> const S& bare(const S& s) { return s; }
template <class S> double coat(const S&) { return 0.0; }
inline Segment<glm::vec3> bare(const Sphere& s) { return { s.c, s.c }; }
inline double coat(const Sphere& s) { return double(s.r); }
inline Segment<glm::vec3> bare(const Capsule3& s) { return core(s); }
inline double coat(const Capsule3& s) { return double(s.r); }

} // namespace detail

// The closest points of a and b, to about 0.01 mm for shapes around a meter in size. If they overlap, the distance is 0,
// and both points are the same place inside of both.
template <class A, class B> auto closestConvex(const A& a, const B& b) {
    using V = decltype(center(a));
    detail::Nearest<V> s = detail::nearest(a, b);
    typename detail::Twice<V>::type pa(0.0), pb(0.0);
    for (std::size_t k = 0; k < s.at.size(); ++k) {
        pa += decltype(pa)(s.at[k].a) * s.mix[k];
        pb += decltype(pb)(s.at[k].b) * s.mix[k];
    }
    return Closest<V>{ V(pa), V(pb), float(glm::length(s.w)) };
}

// The Hit3 means the same as in contacts3d.h: moving b by n * depth separates them.
template <class A, class B> std::enable_if_t<std::is_same<decltype(center(std::declval<A>())), glm::vec3>::value, std::optional<Hit3>>
overlapConvex(const A& a, const B& b) {
    const auto& p = detail::bare(a);
    const auto& q = detail::bare(b);
    const double round = detail::coat(a) + detail::coat(b);
    detail::Nearest<glm::vec3> s = detail::nearest(p, q, round + double(detail::TINY));
    if (s.least > round + double(detail::TINY)) return std::nullopt;
    // If only the coats overlap, GJK's answer is enough: the closest points give the way out, and it is exact. Any closer
    // than 0.1 mm, and rounding blurs the direction.
    const double gap = glm::length(s.w);
    if (round > 0.0 && gap > 1e-4) return Hit3{ glm::vec3(-s.w / gap), float(std::max(round - gap, 0.0)) };
    Hit3 hit = detail::epa3(p, q, s);
    hit.depth += float(round);
    return hit;
}

}} // namespace atlas::physics
