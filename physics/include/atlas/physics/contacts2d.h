#pragma once
// atlas/physics/contacts2d.h -- where do two overlapping shapes touch?
//
// contacts(a, b) returns nothing when the shapes are apart. Otherwise it returns the Hit from overlap2d.h
// and one or two points. Two boxes that meet along a side touch at two points; most other hits have one.
#include "atlas/physics/overlap2d.h"

namespace atlas { namespace physics {

struct Contact {
    glm::vec2 p{0.0f};      // where
    float depth = 0.0f;     // how far in, at this point
};

struct Contacts {           // engines often call this a contact manifold
    Hit hit;
    Contact at[2];
    int count = 0;          // how many of at[] are used: 1 or 2
};

// With a circle there is one point: the middle of the overlap.
inline std::optional<Contacts> contacts(const Circle& a, const Circle& b) {
    std::optional<Hit> h = overlap(a, b);
    if (!h) return std::nullopt;
    return Contacts{ *h, { { a.c + h->n * (a.r - 0.5f * h->depth), h->depth } }, 1 };
}
inline std::optional<Contacts> contacts(const Circle& a, const Box& b) {
    std::optional<Hit> h = overlap(a, b);
    if (!h) return std::nullopt;
    return Contacts{ *h, { { a.c + h->n * (a.r - 0.5f * h->depth), h->depth } }, 1 };
}
inline std::optional<Contacts> contacts(const Box& a, const Circle& b) {
    std::optional<Contacts> c = contacts(b, a);
    if (c) c->hit.n = -c->hit.n;
    return c;
}

namespace detail {

// One side of a box: its two ends, and the way it faces.
struct Side { glm::vec2 a, b, n; };

// The side that faces most nearly along d.
inline Side facing(const Box& box, glm::vec2 d) {
    glm::vec2 r = box.right(), u = box.up();
    float x = glm::dot(r, d), y = glm::dot(u, d);
    bool wide = std::abs(x) >= std::abs(y);
    glm::vec2 n = wide ? r : u;
    if ((wide ? x : y) < 0.0f) n = -n;
    glm::vec2 mid = box.c + n * (wide ? box.half.x : box.half.y);
    glm::vec2 t = glm::vec2(-n.y, n.x) * (wide ? box.half.y : box.half.x);
    return { mid - t, mid + t, n };
}

// Cuts the line p-q where it goes past "end", in the direction "way".
inline void cut(glm::vec2& p, glm::vec2& q, glm::vec2 end, glm::vec2 way) {
    float x = glm::dot(p - end, way), y = glm::dot(q - end, way);
    if (x > 0.0f && y <= 0.0f) p += (q - p) * (x / (x - y));
    else if (y > 0.0f && x <= 0.0f) q += (p - q) * (y / (y - x));
}

// How squarely the box's best side faces along the unit vector n: 1 is exactly.
inline float squareness(const Box& b, glm::vec2 n) {
    return std::max(std::abs(glm::dot(b.right(), n)), std::abs(glm::dot(b.up(), n)));
}

} // namespace detail

// Two boxes, by clipping. The box whose side gave the way out keeps that side whole. The other box's
// facing side is cut at its two ends, and what lies behind it is where the boxes touch.
inline std::optional<Contacts> contacts(const Box& a, const Box& b) {
    std::optional<Hit> h = overlap(a, b);
    if (!h) return std::nullopt;

    // In a near tie, a is always the one kept whole, so that the points don't jump from step to step.
    bool keepA = detail::squareness(a, h->n) >= detail::squareness(b, h->n) - 1e-6f;
    glm::vec2 out = keepA ? h->n : -h->n;
    detail::Side whole = detail::facing(keepA ? a : b, out);
    detail::Side other = detail::facing(keepA ? b : a, -out);

    glm::vec2 p = other.a, q = other.b, t(-whole.n.y, whole.n.x);
    detail::cut(p, q, whole.b, t);
    detail::cut(p, q, whole.a, -t);

    Contacts c{ *h, {}, 0 };
    float dp = glm::dot(whole.a - p, whole.n), dq = glm::dot(whole.a - q, whole.n);
    if (dp >= 0.0f) c.at[c.count++] = { p, dp };
    if (dq >= 0.0f) c.at[c.count++] = { q, dq };
    if (c.count == 0) c.at[c.count++] = { dp > dq ? p : q, 0.0f };     // they only just touch, and rounding hid it
    return c;
}

// One point that stands for them all: the deepest, or the middle if two are level (within 1 mm).
// Use it when each hit gets a single push. Pushing at just one corner of a level side would start a false spin.
inline glm::vec2 meetingPoint(const Contacts& c, float level = 0.001f) {
    if (c.count == 2 && std::abs(c.at[0].depth - c.at[1].depth) <= level) return (c.at[0].p + c.at[1].p) * 0.5f;
    return c.count == 2 && c.at[1].depth > c.at[0].depth ? c.at[1].p : c.at[0].p;
}

}} // namespace atlas::physics
