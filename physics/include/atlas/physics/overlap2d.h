#pragma once
// atlas/physics/overlap2d.h -- do two 2D shapes overlap, and if so, which way out is shortest?
//
// Every test has the same form: overlap(a, b) returns nothing when the shapes are apart, or a Hit.
// Shapes that only just touch count as a hit with a depth of 0.
#include "atlas/physics/shapes2d.h"
#include <algorithm>
#include <limits>
#include <optional>

namespace atlas { namespace physics {

struct Hit {
    glm::vec2 n{0.0f};      // unit vector, from a toward b: moving b by n * depth separates them
    float depth = 0.0f;     // how far they overlap along n
};

inline std::optional<Hit> overlap(const Circle& a, const Circle& b) {
    glm::vec2 d = b.c - a.c;
    float r = a.r + b.r;
    if (glm::dot(d, d) > r * r) return std::nullopt;
    float dist = glm::length(d);
    // The same center gives no direction, and any direction is equally short.
    glm::vec2 n = dist > 0.0f ? d / dist : glm::vec2(0.0f, 1.0f);
    return Hit{ n, r - dist };
}

namespace detail {

// The shadow (projection) of a shape on the unit vector u, from lo to hi.
struct Shadow { float lo, hi; };

inline Shadow shadow(const Box& b, glm::vec2 u) {
    float mid = glm::dot(b.c, u);
    float reach = b.half.x * std::abs(glm::dot(b.right(), u)) + b.half.y * std::abs(glm::dot(b.up(), u));
    return { mid - reach, mid + reach };
}
inline Shadow shadow(const Polygon& p, glm::vec2 u) {
    float inf = std::numeric_limits<float>::infinity();
    Shadow s{ inf, -inf };
    for (glm::vec2 q : p.pts) {
        float x = glm::dot(q, u);
        s.lo = std::min(s.lo, x);
        s.hi = std::max(s.hi, x);
    }
    return s;
}

// The shortest way out found so far, over the directions tried.
struct Search {
    Hit best{ glm::vec2(0.0f), std::numeric_limits<float>::infinity() };
    bool apart = false;

    void tryDirection(Shadow a, Shadow b, glm::vec2 u) {
        float forward = a.hi - b.lo;      // move b this far along u, and it clears a
        float back = b.hi - a.lo;         // or this far the other way
        if (forward < 0.0f || back < 0.0f) { apart = true; return; }
        float depth = std::min(forward, back);
        if (depth < best.depth) best = { forward <= back ? u : -u, depth };
    }
};

} // namespace detail

// The separating axis test (the "gap test"). Two convex shapes are apart exactly when their shadows have
// a gap on some line. For boxes, only the four directions of their sides need checking.
inline std::optional<Hit> overlap(const Box& a, const Box& b) {
    detail::Search s;
    for (glm::vec2 u : { a.right(), a.up(), b.right(), b.up() }) {
        s.tryDirection(detail::shadow(a, u), detail::shadow(b, u), u);
        if (s.apart) return std::nullopt;
    }
    return s.best;
}

// The same test for any two convex polygons with at least three corners that are not all on one line.
inline std::optional<Hit> overlap(const Polygon& a, const Polygon& b) {
    detail::Search s;
    for (const Polygon* p : { &a, &b })
        for (std::size_t i = 0; i < p->pts.size(); ++i) {
            glm::vec2 e = p->pts[(i + 1) % p->pts.size()] - p->pts[i];
            float len = glm::length(e);
            if (len == 0.0f) continue;    // a repeated corner: this side has no direction
            glm::vec2 u(-e.y / len, e.x / len);
            s.tryDirection(detail::shadow(a, u), detail::shadow(b, u), u);
            if (s.apart) return std::nullopt;
        }
    if (std::isinf(s.best.depth)) return std::nullopt;    // no sides at all
    return s.best;
}

// A circle and a box, upright or turned: find the point of the box nearest to the center.
inline std::optional<Hit> overlap(const Circle& a, const Box& b) {
    glm::vec2 right = b.right(), up = b.up(), d = a.c - b.c;
    glm::vec2 p(glm::dot(d, right), glm::dot(d, up));       // the center, in the box's own axes
    glm::vec2 q = glm::clamp(p, -b.half, b.half);           // the nearest point of the box
    glm::vec2 toBox = q - p;
    float dist = glm::length(toBox);
    if (dist > a.r) return std::nullopt;

    glm::vec2 n;
    float depth;
    if (dist > 0.0f) {
        n = toBox / dist;
        depth = a.r - dist;
    } else {                                                // the center is inside: leave by the nearest side
        glm::vec2 room = b.half - glm::abs(p);
        if (room.x <= room.y) {
            n = { p.x > 0.0f ? -1.0f : 1.0f, 0.0f };
            depth = a.r + room.x;
        } else {
            n = { 0.0f, p.y > 0.0f ? -1.0f : 1.0f };
            depth = a.r + room.y;
        }
    }
    return Hit{ right * n.x + up * n.y, depth };            // back to the world's axes
}
inline std::optional<Hit> overlap(const Box& a, const Circle& b) {
    std::optional<Hit> h = overlap(b, a);
    if (h) h->n = -h->n;
    return h;
}

}} // namespace atlas::physics
