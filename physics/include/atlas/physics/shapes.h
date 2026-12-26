#pragma once
// atlas/physics/shapes.h -- shapes that are the same idea in 2D and in 3D. V is glm::vec2 or glm::vec3.
//
// The others are Circle, Box, and Polygon in shapes2d.h, and Box3 in contacts3d.h.
#include <glm/glm.hpp>

namespace atlas { namespace physics {

template <class V> struct Segment { V a{0.0f}, b{0.0f}; };
template <class V> struct Triangle { V a{0.0f}, b{0.0f}, c{0.0f}; };

// Every point within r of a segment: a pill. Good for arms, legs, and whole characters.
template <class V> struct Capsule {
    V a{0.0f}, b{0.0f};     // the two ends of the segment. The pill reaches r past each one
    float r = 0.0f;
};

// Every point p with dot(n, p) = d. In 2D it is a line.
template <class V> struct Plane {
    V n{0.0f};              // unit vector, square to the plane
    float d = 0.0f;         // how far the plane is from the origin, along n
};

struct Sphere {
    glm::vec3 c{0.0f};
    float r = 0.0f;
};

}} // namespace atlas::physics
