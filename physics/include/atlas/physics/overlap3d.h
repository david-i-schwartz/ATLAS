#pragma once
// atlas/physics/overlap3d.h -- overlap tests for spheres, capsules, and triangles in 3D.
//
// overlap(a, b) works for a sphere or a capsule with a sphere, a capsule, a triangle, or a Box3, in either order.
// As in 2D, it returns nothing when they are apart, and touching counts as a hit of depth 0.
// (Two boxes are in contacts3d.h. For 2D capsules, use overlapConvex in convex2d.h.)
//
// A triangle has no thickness and no inside. A shape whose middle has gone through it is pushed out of the other
// side, so for a fast shape, use a shorter time step or cast a ray along its path.
#include "atlas/physics/closest.h"

namespace atlas { namespace physics {

using Capsule3 = Capsule<glm::vec3>;
using Triangle3 = Triangle<glm::vec3>;

namespace detail {
inline Segment<glm::vec3> core(const Capsule3& s) { return { s.a, s.b }; }
inline Capsule3 pill(const Sphere& s) { return { s.c, s.c, s.r }; }

// The shortest way to part two shapes that meet, given as their corners. It is square to one of the `ways`.
// Directions of length 0, which come from parallel edges, are left out.
inline Hit3 partCorners(const std::vector<glm::vec3>& a, const std::vector<glm::vec3>& b, const std::vector<glm::vec3>& ways) {
    Hit3 best{ glm::vec3(0.0f, 1.0f, 0.0f), 0.0f };
    bool any = false;
    for (glm::vec3 u : ways) {
        float len = glm::length(u);
        if (len < 1e-6f) continue;
        u /= len;
        auto shadow = [&](const std::vector<glm::vec3>& pts) {
            glm::vec2 s(glm::dot(pts[0], u));
            for (glm::vec3 p : pts) s = { std::min(s.x, glm::dot(p, u)), std::max(s.y, glm::dot(p, u)) };
            return s;
        };
        glm::vec2 x = shadow(a), y = shadow(b);
        for (Hit3 h : { Hit3{ u, x.y - y.x }, Hit3{ -u, y.y - x.x } })
            if (!any || h.depth < best.depth) { best = h; any = true; }
    }
    return best;
}

// Two round shapes are as far apart as their cores, less both radii. If the cores themselves meet, `deep` finds the way.
template <class Deep> std::optional<Hit3> roundHit(const Closest<glm::vec3>& c, float r, Deep deep) {
    if (c.distance > r) return std::nullopt;
    if (c.distance > 1e-4f) return Hit3{ glm::normalize(c.b - c.a), r - c.distance };    // any closer, and rounding blurs the direction
    Hit3 h = deep();
    h.depth = std::max(h.depth + r, 0.0f);
    return h;
}
} // namespace detail

inline std::optional<Hit3> overlap(const Capsule3& a, const Capsule3& b) {
    return detail::roundHit(closest(detail::core(a), detail::core(b)), a.r + b.r, [&] {
        glm::vec3 u = a.b - a.a, v = b.b - b.a, across = glm::cross(u, v);
        if (glm::length(across) <= 1e-4f * glm::length(u) * glm::length(v)) {       // in line, or a sphere: any way that is square to both
            glm::vec3 d = glm::dot(u, u) > glm::dot(v, v) ? u : v, s = glm::abs(d);
            glm::vec3 other = s.x <= s.y && s.x <= s.z ? glm::vec3(1, 0, 0) : s.y <= s.z ? glm::vec3(0, 1, 0) : glm::vec3(0, 0, 1);
            across = glm::dot(d, d) > 0.0f ? glm::cross(d, other) : glm::vec3(0, 1, 0);
        }
        return detail::partCorners({ a.a, a.b }, { b.a, b.b }, { across });
    });
}

inline std::optional<Hit3> overlap(const Capsule3& a, const Triangle3& t) {
    return detail::roundHit(closest(detail::core(a), t), a.r, [&] {
        glm::vec3 d = a.b - a.a, u = t.b - t.a, v = t.c - t.b, w = t.a - t.c;
        return detail::partCorners({ a.a, a.b }, { t.a, t.b, t.c }, { glm::cross(u, v), glm::cross(d, u), glm::cross(d, v), glm::cross(d, w) });
    });
}

inline std::optional<Hit3> overlap(const Capsule3& a, const Box3& b) {
    return detail::roundHit(closest(detail::core(a), b), a.r, [&] {
        glm::mat3 R = detail::axes(b);
        std::vector<glm::vec3> corners, ways;
        for (int k = 0; k < 8; ++k)
            corners.push_back(b.c + R * (b.half * glm::vec3(k & 1 ? 1 : -1, k & 2 ? 1 : -1, k & 4 ? 1 : -1)));
        for (int k = 0; k < 3; ++k) { ways.push_back(R[k]); ways.push_back(glm::cross(a.b - a.a, R[k])); }
        return detail::partCorners({ a.a, a.b }, corners, ways);
    });
}

// A sphere is a capsule whose two ends are in the same place.
inline std::optional<Hit3> overlap(const Sphere& a, const Sphere& b) { return overlap(detail::pill(a), detail::pill(b)); }
inline std::optional<Hit3> overlap(const Sphere& a, const Capsule3& b) { return overlap(detail::pill(a), b); }
inline std::optional<Hit3> overlap(const Sphere& a, const Triangle3& b) { return overlap(detail::pill(a), b); }
inline std::optional<Hit3> overlap(const Sphere& a, const Box3& b) { return overlap(detail::pill(a), b); }

namespace detail {
template <class A, class B> std::optional<Hit3> swapped(const A& a, const B& b) {
    std::optional<Hit3> h = overlap(b, a);
    if (h) h->n = -h->n;
    return h;
}
} // namespace detail
inline std::optional<Hit3> overlap(const Capsule3& a, const Sphere& b) { return detail::swapped(a, b); }
inline std::optional<Hit3> overlap(const Triangle3& a, const Sphere& b) { return detail::swapped(a, b); }
inline std::optional<Hit3> overlap(const Triangle3& a, const Capsule3& b) { return detail::swapped(a, b); }
inline std::optional<Hit3> overlap(const Box3& a, const Sphere& b) { return detail::swapped(a, b); }
inline std::optional<Hit3> overlap(const Box3& a, const Capsule3& b) { return detail::swapped(a, b); }

}} // namespace atlas::physics
