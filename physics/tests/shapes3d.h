#pragma once
// Random shapes, and their corners, for the tests of closest points, rays, and capsules.
#include "atlas/physics/overlap3d.h"
#include "random.h"
#include <string>
using namespace atlas::physics;
using glm::vec2;
using glm::vec3;

template <class V> V anywhere(Random& r, float size) { V v(0.0f); for (int k = 0; k < V::length(); ++k) v[k] = r(-size, size); return v; }
inline glm::quat turned(Random& r) { return glm::normalize(glm::quat(r(-1, 1), r(-1, 1), r(-1, 1), r(-1, 1))); }
inline Box3 anyBox(Random& r) { return { anywhere<vec3>(r, 1), { r(0.2f, 1), r(0.2f, 1), r(0.2f, 1) }, turned(r) }; }
inline Triangle3 anyTriangle(Random& r) { return { anywhere<vec3>(r, 1.5f), anywhere<vec3>(r, 1.5f), anywhere<vec3>(r, 1.5f) }; }
inline Capsule3 anyCapsule(Random& r) { return { anywhere<vec3>(r, 1.5f), anywhere<vec3>(r, 1.5f), r(0.1f, 0.6f) }; }

template <class V> std::vector<V> corners(const Segment<V>& s) { return { s.a, s.b }; }
template <class V> std::vector<V> corners(const Triangle<V>& s) { return { s.a, s.b, s.c }; }
inline std::vector<vec2> corners(const Box& b) { return toPolygon(b).pts; }
inline std::vector<vec3> corners(const Box3& b) {
    std::vector<vec3> all;
    for (int k = 0; k < 8; ++k) all.push_back(b.c + b.q * (b.half * vec3(k & 1 ? 1 : -1, k & 2 ? 1 : -1, k & 4 ? 1 : -1)));
    return all;
}
