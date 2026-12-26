#pragma once
// atlas/physics/bounds.h -- an upright box around a shape. It is quick to test, so test it before the shape itself.
//
// If the bounds of two shapes are apart, then so are the shapes. pairs.h and trees.h work on lists of bounds.
#include "atlas/physics/contacts3d.h"
#include "atlas/physics/hull.h"
#include "atlas/physics/shapes.h"
#include "atlas/physics/shapes2d.h"

namespace atlas { namespace physics {

template <class V> struct Range { V lo{0.0f}, hi{0.0f}; };      // from its lowest corner to its highest
using Bounds = Range<glm::vec2>;
using Bounds3 = Range<glm::vec3>;

template <class V> bool overlaps(const Range<V>& a, const Range<V>& b) {
    return glm::all(glm::lessThanEqual(a.lo, b.hi)) && glm::all(glm::lessThanEqual(b.lo, a.hi));
}
template <class V> Range<V> both(const Range<V>& a, const Range<V>& b) { return { glm::min(a.lo, b.lo), glm::max(a.hi, b.hi) }; }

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
inline Bounds3 bounds(const Sphere& s) { return { s.c - s.r, s.c + s.r }; }
inline Bounds3 bounds(const Box3& s) {
    glm::mat3 R = glm::mat3_cast(s.q);
    glm::vec3 reach = glm::abs(R[0]) * s.half.x + glm::abs(R[1]) * s.half.y + glm::abs(R[2]) * s.half.z;
    return { s.c - reach, s.c + reach };
}
inline Bounds3 bounds(const Hull& s) {
    Bounds3 b{ s.pts[0], s.pts[0] };
    for (glm::vec3 p : s.pts) b = { glm::min(b.lo, p), glm::max(b.hi, p) };
    return b;
}
template <class V> Range<V> bounds(const Segment<V>& s) { return { glm::min(s.a, s.b), glm::max(s.a, s.b) }; }
template <class V> Range<V> bounds(const Capsule<V>& s) { return { glm::min(s.a, s.b) - s.r, glm::max(s.a, s.b) + s.r }; }
template <class V> Range<V> bounds(const Triangle<V>& s) { return { glm::min(s.a, glm::min(s.b, s.c)), glm::max(s.a, glm::max(s.b, s.c)) }; }

}} // namespace atlas::physics
