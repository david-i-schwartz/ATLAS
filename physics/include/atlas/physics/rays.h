#pragma once
// atlas/physics/rays.h -- what does a ray hit first, and where?
//
// cast(ray, shape) returns nothing if it misses. In 2D the shape can be a Circle, a Box, a convex Polygon, a
// Capsule, a Segment, or a Plane (a line). In 3D it can be a Sphere, a Box3, a Capsule, a Triangle, or a Plane.
//
// A ray that starts inside a solid shape hits it at once: t is 0, and n points back along the ray. So start a
// bounced ray a little way off the surface that it left.
#include "atlas/physics/closest.h"
#include <limits>

namespace atlas { namespace physics {

template <class V> struct Ray {
    V from{0.0f};
    V dir{0.0f};            // any length but 0. For a line from p to q, use dir = q - p and most = 1
    float most = std::numeric_limits<float>::infinity();    // how far it goes, in lengths of dir
};

template <class V> struct RayHit {
    float t = 0.0f;         // how far, in lengths of dir: the place is from + t dir
    V p{0.0f};              // the place
    V n{0.0f};              // unit vector out of the surface, on the side that the ray came from
};

namespace detail {
template <class V> std::optional<RayHit<V>> rayAt(const Ray<V>& ray, float t, V n) {
    if (!(t >= 0.0f && t <= ray.most)) return std::nullopt;
    return RayHit<V>{ t, ray.from + ray.dir * t, n };
}
template <class V> std::optional<RayHit<V>> rayInside(const Ray<V>& ray) {
    return RayHit<V>{ 0.0f, ray.from, -glm::normalize(ray.dir) };
}

template <class V> std::optional<RayHit<V>> castRound(const Ray<V>& ray, V c, float r) {
    V m = ray.from - c;
    if (glm::dot(m, m) <= r * r) return rayInside(ray);
    float dd = glm::dot(ray.dir, ray.dir), mid = -glm::dot(m, ray.dir) / dd;    // where it passes closest to the center
    V miss = m + ray.dir * mid;
    float room = r * r - glm::dot(miss, miss);
    if (room < 0.0f) return std::nullopt;
    float t = mid - std::sqrt(room / dd);
    return rayAt(ray, t, (m + ray.dir * t) / r);
}

// The ray is inside the box while it is between every pair of sides, so it goes in at the last side that it crosses.
template <class V, class B> std::optional<RayHit<V>> castBox(const Ray<V>& ray, const B& b) {
    auto R = axes(b);
    V p = (ray.from - b.c) * R, d = ray.dir * R, n(0.0f);
    if (glm::all(glm::lessThanEqual(glm::abs(p), b.half))) return rayInside(ray);
    float in = -std::numeric_limits<float>::infinity(), out = -in;
    for (int k = 0; k < V::length(); ++k) {
        if (d[k] == 0.0f) {
            if (std::abs(p[k]) > b.half[k]) return std::nullopt;
            continue;
        }
        float s = d[k] > 0.0f ? 1.0f : -1.0f, t = (-s * b.half[k] - p[k]) / d[k];
        if (t > in) { in = t; n = V(0.0f); n[k] = -s; }
        out = std::min(out, (s * b.half[k] - p[k]) / d[k]);
    }
    if (in > out) return std::nullopt;
    return rayAt(ray, in, V(R * n));
}
} // namespace detail

inline std::optional<RayHit<glm::vec2>> cast(const Ray<glm::vec2>& ray, const Circle& s) { return detail::castRound(ray, s.c, s.r); }
inline std::optional<RayHit<glm::vec3>> cast(const Ray<glm::vec3>& ray, const Sphere& s) { return detail::castRound(ray, s.c, s.r); }
inline std::optional<RayHit<glm::vec2>> cast(const Ray<glm::vec2>& ray, const Box& s) { return detail::castBox(ray, s); }
inline std::optional<RayHit<glm::vec3>> cast(const Ray<glm::vec3>& ray, const Box3& s) { return detail::castBox(ray, s); }

// Both sides of a plane count. A ray that runs along the plane misses it.
template <class V> std::optional<RayHit<V>> cast(const Ray<V>& ray, const Plane<V>& s) {
    float toward = glm::dot(s.n, ray.dir);
    if (toward == 0.0f) return std::nullopt;
    return detail::rayAt(ray, (s.d - glm::dot(s.n, ray.from)) / toward, toward > 0.0f ? -s.n : s.n);
}

// A capsule is a round end at a, a round end at b, and the straight part between them: take whichever comes first.
template <class V> std::optional<RayHit<V>> cast(const Ray<V>& ray, const Capsule<V>& s) {
    V nearby = closest(ray.from, Segment<V>{ s.a, s.b }), off = ray.from - nearby;
    if (glm::dot(off, off) <= s.r * s.r) return detail::rayInside(ray);
    std::optional<RayHit<V>> best = detail::castRound(ray, s.a, s.r), other = detail::castRound(ray, s.b, s.r);
    if (other && (!best || other->t < best->t)) best = other;

    float len = glm::length(s.b - s.a);
    if (len == 0.0f) return best;
    V u = (s.b - s.a) / len, m = ray.from - s.a;
    V side = m - u * glm::dot(m, u), d = ray.dir - u * glm::dot(ray.dir, u);    // the same ray, seen from straight along the capsule
    float dd = glm::dot(d, d);
    if (dd <= 1e-12f * glm::dot(ray.dir, ray.dir)) return best;
    float mid = -glm::dot(side, d) / dd;
    V miss = side + d * mid;
    float room = s.r * s.r - glm::dot(miss, miss);
    if (room < 0.0f) return best;
    float t = mid - std::sqrt(room / dd), along = glm::dot(m + ray.dir * t, u);
    if (along < 0.0f || along > len || (best && best->t <= t)) return best;
    std::optional<RayHit<V>> middle = detail::rayAt(ray, t, (side + d * t) / s.r);
    return middle ? middle : best;
}

// Both sides of a triangle count. A ray that runs along it misses.
inline std::optional<RayHit<glm::vec3>> cast(const Ray<glm::vec3>& ray, const Triangle<glm::vec3>& s) {
    std::optional<float> t = detail::through(ray.from, ray.dir, s);
    if (!t) return std::nullopt;
    glm::vec3 n = glm::normalize(glm::cross(s.b - s.a, s.c - s.a));
    return detail::rayAt(ray, *t, glm::dot(n, ray.dir) > 0.0f ? -n : n);
}

// A wall from a to b, in 2D. A ray that runs along it misses.
inline std::optional<RayHit<glm::vec2>> cast(const Ray<glm::vec2>& ray, const Segment<glm::vec2>& s) {
    auto cross = [](glm::vec2 p, glm::vec2 q) { return p.x * q.y - p.y * q.x; };
    glm::vec2 e = s.b - s.a, w = s.a - ray.from;
    float det = cross(ray.dir, e);
    if (det == 0.0f) return std::nullopt;
    float along = cross(w, ray.dir) / det;
    if (along < 0.0f || along > 1.0f) return std::nullopt;
    glm::vec2 n = glm::normalize(glm::vec2(-e.y, e.x));
    return detail::rayAt(ray, cross(w, e) / det, glm::dot(n, ray.dir) > 0.0f ? -n : n);
}

// A convex polygon, corners either way round. As with a box, the ray goes in at the last side that it crosses.
inline std::optional<RayHit<glm::vec2>> cast(const Ray<glm::vec2>& ray, const Polygon& s) {
    std::size_t count = s.pts.size();
    float area = 0.0f;
    for (std::size_t i = 0; i < count; ++i) {
        glm::vec2 p = s.pts[i] - s.pts[0], q = s.pts[(i + 1) % count] - s.pts[0];
        area += p.x * q.y - p.y * q.x;
    }
    float in = -std::numeric_limits<float>::infinity(), out = -in;
    glm::vec2 n(0.0f);
    bool inside = true;
    for (std::size_t i = 0; i < count; ++i) {
        glm::vec2 e = s.pts[(i + 1) % count] - s.pts[i];
        if (e == glm::vec2(0.0f)) continue;                                     // a repeated corner
        glm::vec2 u = glm::normalize(area > 0.0f ? glm::vec2(e.y, -e.x) : glm::vec2(-e.y, e.x));     // out of this side
        float room = glm::dot(u, s.pts[i] - ray.from), toward = glm::dot(u, ray.dir);
        if (room < 0.0f) inside = false;
        if (toward == 0.0f && room < 0.0f) return std::nullopt;
        if (toward < 0.0f && room / toward > in) { in = room / toward; n = u; }
        if (toward > 0.0f) out = std::min(out, room / toward);
    }
    if (area == 0.0f) return std::nullopt;
    if (inside) return detail::rayInside(ray);
    if (in > out) return std::nullopt;
    return detail::rayAt(ray, in, n);
}

}} // namespace atlas::physics
