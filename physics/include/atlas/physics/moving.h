#pragma once
// atlas/physics/moving.h -- when do two convex shapes that move and turn first touch?
//
// A test at the end of each step can miss a thin wall. sweep2d.h finds the moment for two upright boxes that don't turn.
// firstTouch finds it for any two convex shapes, in 2D or in 3D.
//
// This is conservative advancement, from B. Mirtich's thesis "Impulse-based Dynamic Simulation of Rigid Body Systems"
// (1996). Measure the gap, and work out the fastest that it could close. Nothing can touch before gap / speed has passed,
// so jump ahead by that much, and measure again.
#include "atlas/physics/convex3d.h"

namespace atlas { namespace physics {

template <class V> struct SpinOf;                       // in 2D, radians per second counterclockwise
template <> struct SpinOf<glm::vec2> { using type = float; };
template <> struct SpinOf<glm::vec3> { using type = glm::vec3; };       // in 3D, about the world's axes

// How something moves during the step: a steady velocity of its center, and a steady spin around its center.
template <class V> struct Motion {
    V v{0.0f};
    typename SpinOf<V>::type w{0.0f};
};

namespace detail {
inline glm::vec2 spun(glm::vec2 r, float angle) { return { r.x * std::cos(angle) - r.y * std::sin(angle), r.x * std::sin(angle) + r.y * std::cos(angle) }; }
inline glm::quat turnBy(glm::vec3 turn) {               // radians about each of the world's axes, all in one turn
    float angle = glm::length(turn);
    return angle > 0.0f ? glm::angleAxis(angle, turn / angle) : glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
}
inline glm::vec3 spun(glm::vec3 r, glm::vec3 turn) { return turnBy(turn) * r; }
inline float fast(float w) { return std::abs(w); }
inline float fast(glm::vec3 w) { return glm::length(w); }

// Every corner of a shape made of points, moved.
template <class V> struct Carry {
    V c;
    const Motion<V>& m;
    float t;
    V operator()(V p) const { return c + m.v * t + spun(p - c, m.w * t); }
};
template <class V> float reachOf(V c, const std::vector<V>& pts) {
    float r = 0.0f;
    for (V p : pts) r = std::max(r, glm::length(p - c));
    return r;
}
} // namespace detail

// moved(shape, motion, t) is where the shape is after t seconds. size(shape) is how far it reaches from its center.
// For your own shape, write these two beside center and farthest.
inline Circle moved(Circle s, const Motion<glm::vec2>& m, float t) { s.c += m.v * t; return s; }
inline Box moved(Box s, const Motion<glm::vec2>& m, float t) { s.c += m.v * t; s.angle += m.w * t; return s; }
inline Ellipse moved(Ellipse s, const Motion<glm::vec2>& m, float t) { s.c += m.v * t; s.angle += m.w * t; return s; }
inline Sphere moved(Sphere s, const Motion<glm::vec3>& m, float t) { s.c += m.v * t; return s; }
inline Box3 moved(Box3 s, const Motion<glm::vec3>& m, float t) { s.c += m.v * t; s.q = glm::normalize(detail::turnBy(m.w * t) * s.q); return s; }
inline Ellipsoid moved(Ellipsoid s, const Motion<glm::vec3>& m, float t) { s.c += m.v * t; s.q = glm::normalize(detail::turnBy(m.w * t) * s.q); return s; }
inline Cylinder moved(const Cylinder& s, const Motion<glm::vec3>& m, float t) { detail::Carry<glm::vec3> go{ center(s), m, t }; return { go(s.a), go(s.b), s.r }; }
template <class V> Segment<V> moved(const Segment<V>& s, const Motion<V>& m, float t) { detail::Carry<V> go{ center(s), m, t }; return { go(s.a), go(s.b) }; }
template <class V> Capsule<V> moved(const Capsule<V>& s, const Motion<V>& m, float t) { detail::Carry<V> go{ center(s), m, t }; return { go(s.a), go(s.b), s.r }; }
template <class V> Triangle<V> moved(const Triangle<V>& s, const Motion<V>& m, float t) { detail::Carry<V> go{ center(s), m, t }; return { go(s.a), go(s.b), go(s.c) }; }
inline Polygon moved(Polygon s, const Motion<glm::vec2>& m, float t) { detail::Carry<glm::vec2> go{ center(s), m, t }; for (glm::vec2& p : s.pts) p = go(p); return s; }
inline Hull moved(Hull s, const Motion<glm::vec3>& m, float t) { detail::Carry<glm::vec3> go{ center(s), m, t }; for (glm::vec3& p : s.pts) p = go(p); return s; }

inline float size(const Circle& s) { return s.r; }
inline float size(const Sphere& s) { return s.r; }
inline float size(const Box& s) { return glm::length(s.half); }
inline float size(const Box3& s) { return glm::length(s.half); }
inline float size(const Ellipse& s) { return std::max(s.half.x, s.half.y); }
inline float size(const Ellipsoid& s) { return std::max(s.half.x, std::max(s.half.y, s.half.z)); }
inline float size(const Cylinder& s) { return glm::length(glm::vec2(glm::length(s.b - s.a) * 0.5f, s.r)); }
template <class V> float size(const Segment<V>& s) { return glm::length(s.b - s.a) * 0.5f; }
template <class V> float size(const Capsule<V>& s) { return glm::length(s.b - s.a) * 0.5f + s.r; }
template <class V> float size(const Triangle<V>& s) { return detail::reachOf(center(s), { s.a, s.b, s.c }); }
inline float size(const Polygon& s) { return detail::reachOf(center(s), s.pts); }
inline float size(const Hull& s) { return detail::reachOf(center(s), s.pts); }

template <class V> struct FirstTouch {
    float time = 0.0f;      // seconds from the start of the step, from 0 to dt
    V n{0.0f};              // unit vector, from a toward b
    V p{0.0f};              // where they touch
};

// It stops when the gap is `close` meters or less, so the shapes are still just apart, and a near miss by less than that
// counts as a touch. If they overlap at the start, the time is 0.
template <class A, class B, class V = decltype(center(std::declval<A>()))>
std::optional<FirstTouch<V>> firstTouch(const A& a, const Motion<V>& ma, const B& b, const Motion<V>& mb, float dt, float close = 1e-3f) {
    const float spin = detail::fast(ma.w) * size(a) + detail::fast(mb.w) * size(b);        // the most that turning can add
    float t = 0.0f;
    for (int i = 0;; ++i) {
        A na = moved(a, ma, t);
        B nb = moved(b, mb, t);
        Closest<V> gap = closestConvex(na, nb);
        if (gap.distance <= 1e-5f) {                    // too close to tell the direction from the gap
            auto hit = overlapConvex(na, nb);
            return FirstTouch<V>{ t, hit ? hit->n : glm::normalize(center(nb) - center(na)), (gap.a + gap.b) * 0.5f };
        }
        V n = glm::normalize(gap.b - gap.a);
        if (gap.distance <= close || i == 1000) return FirstTouch<V>{ t, n, (gap.a + gap.b) * 0.5f };
        float speed = glm::dot(ma.v - mb.v, n) + spin;
        if (speed <= 0.0f) return std::nullopt;         // the gap can't close along n, now or later
        t += (gap.distance - 0.5f * close) / speed;     // stop a little short, on the safe side
        if (t > dt) return std::nullopt;
    }
}

}} // namespace atlas::physics
