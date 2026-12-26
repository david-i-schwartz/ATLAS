#pragma once
// atlas/physics/shapes2d.h -- the 2D shapes that every test in the library shares.
//
// Units are meters and radians. Nothing here depends on which way y points.
#include <glm/glm.hpp>
#include <cmath>
#include <vector>

namespace atlas { namespace physics {

struct Circle {
    glm::vec2 c{0.0f};      // center
    float r = 0.0f;         // radius
};

// A box. Leave angle at 0 for an upright box (an AABB); any other angle makes it a turned box (an OBB).
struct Box {
    glm::vec2 c{0.0f};      // center
    glm::vec2 half{0.0f};   // half of the width, half of the height
    float angle = 0.0f;     // radians

    glm::vec2 right() const { return { std::cos(angle), std::sin(angle) }; }
    glm::vec2 up() const { return { -std::sin(angle), std::cos(angle) }; }
};

// A convex polygon: its corners in order around the shape, either way round.
struct Polygon {
    std::vector<glm::vec2> pts;
};

// The four corners of a box, in order.
inline Polygon toPolygon(const Box& b) {
    glm::vec2 r = b.right() * b.half.x, u = b.up() * b.half.y;
    return { { b.c - r - u, b.c + r - u, b.c + r + u, b.c - r + u } };
}

}} // namespace atlas::physics
