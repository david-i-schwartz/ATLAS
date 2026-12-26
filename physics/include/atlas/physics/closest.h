#pragma once
// atlas/physics/closest.h -- which point of a shape is closest to here, and where are two shapes closest?
//
//   closest(p, shape)      the point of a Segment, Triangle, Plane, Box, or Box3 that is closest to p.
//                          A point inside a box or a flat triangle is its own closest point.
//   closest(segment, x)    the closest pair of points, for x = a Segment, a Box, a Box3, or a 3D Triangle.
#include "atlas/physics/contacts3d.h"
#include "atlas/physics/shapes.h"
#include "atlas/physics/shapes2d.h"

namespace atlas { namespace physics {

template <class V> struct Closest {
    V a{0.0f}, b{0.0f};         // a is on the first shape, and b is on the second
    float distance = 0.0f;      // between them. 0 if the shapes meet
};

template <class V> V closest(V p, const Segment<V>& s) {
    V d = s.b - s.a;
    float len2 = glm::dot(d, d);
    if (len2 == 0.0f) return s.a;
    return s.a + d * glm::clamp(glm::dot(p - s.a, d) / len2, 0.0f, 1.0f);
}

template <class V> V closest(V p, const Plane<V>& s) { return p - s.n * (glm::dot(s.n, p) - s.d); }

// Either the point straight below p is inside the triangle, or the closest point is on one of the three sides.
template <class V> V closest(V p, const Triangle<V>& t) {
    V best = closest(p, Segment<V>{ t.a, t.b });
    auto offer = [&](V q) { if (glm::dot(q - p, q - p) < glm::dot(best - p, best - p)) best = q; };
    offer(closest(p, Segment<V>{ t.b, t.c }));
    offer(closest(p, Segment<V>{ t.c, t.a }));

    V u = t.b - t.a, v = t.c - t.a, w = p - t.a;        // find x and y where w - x u - y v is square to u and v
    float uu = glm::dot(u, u);
    V high = uu > 0.0f ? v - u * (glm::dot(v, u) / uu) : V(0.0f);       // the part of v that is square to u
    if (float hh = glm::dot(high, high); hh > 0.0f) {
        float y = glm::dot(w, high) / hh, x = glm::dot(w - v * y, u) / uu;
        if (x >= 0.0f && y >= 0.0f && x + y <= 1.0f) offer(t.a + u * x + v * y);
    }
    return best;
}

namespace detail {
// A box's own axes, as the columns of a matrix. v * axes(b) turns v into them, and axes(b) * v turns it back.
inline glm::mat2 axes(const Box& b) { return { b.right(), b.up() }; }
inline glm::mat3 axes(const Box3& b) { return glm::mat3_cast(b.q); }

template <class V, class B> V closestOnBox(V p, const B& b) {
    auto R = axes(b);
    return b.c + R * glm::clamp((p - b.c) * R, -b.half, b.half);
}

// How far along a segment does it come closest to a box? The slope of the squared distance only ever goes up, and
// it is a straight line between the places where the segment passes a side. So find the piece where it reaches 0.
template <class V, class B> Closest<V> closestToBox(const Segment<V>& s, const B& b) {
    auto R = axes(b);
    V from = (s.a - b.c) * R, d = (s.b - s.a) * R;
    std::vector<float> at{ 0.0f, 1.0f };
    for (int k = 0; k < V::length(); ++k)
        for (float side : { -b.half[k], b.half[k] }) {
            float t = d[k] != 0.0f ? (side - from[k]) / d[k] : -1.0f;
            if (t > 0.0f && t < 1.0f) at.push_back(t);
        }
    std::sort(at.begin(), at.end());
    auto slope = [&](float t) { V p = from + d * t; return glm::dot(p - glm::clamp(p, -b.half, b.half), d); };
    float t = 0.0f, before = slope(0.0f);
    for (std::size_t i = 1; i < at.size() && before < 0.0f; ++i) {
        float now = slope(at[i]);
        t = now < 0.0f ? at[i] : at[i - 1] + (at[i] - at[i - 1]) * (before / (before - now));
        before = now;
    }
    V p = s.a + (s.b - s.a) * t, q = closestOnBox(p, b);
    V local = from + d * t;
    return { p, q, glm::length(local - glm::clamp(local, -b.half, b.half)) };
}

// Where from + t dir passes through a triangle, from either side. This is the method of Moller and Trumbore,
// "Fast, Minimum Storage Ray/Triangle Intersection" (1997).
inline std::optional<float> through(glm::vec3 from, glm::vec3 dir, const Triangle<glm::vec3>& t) {
    glm::vec3 u = t.b - t.a, v = t.c - t.a, h = glm::cross(dir, v), w = from - t.a, q = glm::cross(w, u);
    float det = glm::dot(u, h);
    if (det == 0.0f) return std::nullopt;               // the line runs along the triangle
    float x = glm::dot(w, h) / det, y = glm::dot(dir, q) / det;
    if (x < 0.0f || y < 0.0f || x + y > 1.0f) return std::nullopt;
    return glm::dot(v, q) / det;
}
} // namespace detail

inline glm::vec2 closest(glm::vec2 p, const Box& b) { return detail::closestOnBox(p, b); }
inline glm::vec3 closest(glm::vec3 p, const Box3& b) { return detail::closestOnBox(p, b); }
inline Closest<glm::vec2> closest(const Segment<glm::vec2>& s, const Box& b) { return detail::closestToBox(s, b); }
inline Closest<glm::vec3> closest(const Segment<glm::vec3>& s, const Box3& b) { return detail::closestToBox(s, b); }

// Either an end of one segment is part of the answer, or both points are in between the ends.
template <class V> Closest<V> closest(const Segment<V>& s, const Segment<V>& t) {
    Closest<V> best;
    bool any = false;
    auto offer = [&](V p, V q) {
        float distance = glm::length(q - p);
        if (!any || distance < best.distance) best = { p, q, distance };
        any = true;
    };
    offer(s.a, closest(s.a, t));
    offer(s.b, closest(s.b, t));
    offer(closest(t.a, s), t.a);
    offer(closest(t.b, s), t.b);

    V u = s.b - s.a, v = t.b - t.a, w = t.a - s.a;      // the closest points of the two full lines
    float uu = glm::dot(u, u);
    V side = uu > 0.0f ? v - u * (glm::dot(v, u) / uu) : V(0.0f);       // the part of v that is square to u
    if (float ss = glm::dot(side, side); ss > 0.0f) {   // 0: they are parallel, so an end is as good as any point
        float y = -glm::dot(w, side) / ss, x = glm::dot(w + v * y, u) / uu;
        if (x >= 0.0f && x <= 1.0f && y >= 0.0f && y <= 1.0f) offer(s.a + u * x, t.a + v * y);
    }
    return best;
}

inline Closest<glm::vec3> closest(const Segment<glm::vec3>& s, const Triangle<glm::vec3>& t) {
    std::optional<float> x = detail::through(s.a, s.b - s.a, t);
    if (x && *x >= 0.0f && *x <= 1.0f) {
        glm::vec3 p = s.a + (s.b - s.a) * *x;
        return { p, p, 0.0f };
    }
    Closest<glm::vec3> best = closest(s, Segment<glm::vec3>{ t.a, t.b });
    auto offer = [&](const Closest<glm::vec3>& c) { if (c.distance < best.distance) best = c; };
    offer(closest(s, Segment<glm::vec3>{ t.b, t.c }));
    offer(closest(s, Segment<glm::vec3>{ t.c, t.a }));
    for (glm::vec3 p : { s.a, s.b }) {
        glm::vec3 q = closest(p, t);
        offer({ p, q, glm::length(q - p) });
    }
    return best;
}

}} // namespace atlas::physics
