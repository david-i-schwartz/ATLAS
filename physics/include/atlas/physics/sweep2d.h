#pragma once
// atlas/physics/sweep2d.h -- when does a fast box first touch a wall?
//
// A test at the end of each step can miss a thin wall, because a fast box may jump right past it. A sweep
// looks at the whole path instead, and finds the moment of touch.
#include "atlas/physics/shapes2d.h"
#include <algorithm>
#include <limits>
#include <optional>

namespace atlas { namespace physics {

struct SweepHit {
    float time = 0.0f;      // seconds from the start of the step, from 0 to dt
    glm::vec2 n{0.0f};      // unit vector, from the moving box toward the wall
};

// Two upright boxes (their angles are not used). v is how fast the box moves as seen from the wall: if the
// wall moves too, pass box velocity - wall velocity. Sliding along a side does not count as a hit. If the
// boxes overlap at the start there is nothing to find, so test for that with overlap2d.h first.
inline std::optional<SweepHit> sweep(const Box& box, glm::vec2 v, const Box& wall, float dt) {
    // Growing the wall by half of the box, and shrinking the box to a point, changes nothing about when they touch.
    glm::vec2 lo = wall.c - wall.half - box.half, hi = wall.c + wall.half + box.half;
    float in = -std::numeric_limits<float>::infinity(), out = -in;
    SweepHit hit;
    for (int k = 0; k < 2; ++k) {                       // x, then y: when is the point between these two lines?
        if (v[k] == 0.0f) {
            if (box.c[k] <= lo[k] || box.c[k] >= hi[k]) return std::nullopt;
            continue;
        }
        float t1 = (lo[k] - box.c[k]) / v[k], t2 = (hi[k] - box.c[k]) / v[k];
        if (std::min(t1, t2) > in) {                    // the last line to be crossed is the side that is hit
            in = std::min(t1, t2);
            hit.n = glm::vec2(0.0f);
            hit.n[k] = v[k] > 0.0f ? 1.0f : -1.0f;
        }
        out = std::min(out, std::max(t1, t2));
    }
    if (in < 0.0f || in > out || in > dt) return std::nullopt;
    hit.time = in;
    return hit;
}

}} // namespace atlas::physics
