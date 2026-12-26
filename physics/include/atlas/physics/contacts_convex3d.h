#pragma once
// atlas/physics/contacts_convex3d.h -- where do capsules, hulls, and boxes touch?
//
// contacts(a, b) works as in contacts3d.h, for any two of Capsule3, Hull, and Box3. For a ball, use a capsule whose two
// ends are in the same place. A hull must be solid: one that is flat has no sides to rest on.
//
// If one of the shapes has a flat side that faces the other, that side stays whole, and the side of the other shape that
// faces it is cut at its edges. What is left lies on it, and those are the points. If not, there is one point.
#include "atlas/physics/convex3d.h"

namespace atlas { namespace physics {

inline std::optional<Hit3> overlap(const Capsule3& a, const Hull& b) {
    Segment<glm::vec3> line = detail::core(a);
    return detail::roundHit(closestConvex(line, b), a.r, [&] { return overlapConvex(line, b).value_or(Hit3{ { 0.0f, 1.0f, 0.0f }, 0.0f }); });
}
inline std::optional<Hit3> overlap(const Hull& a, const Capsule3& b) { return detail::swapped(a, b); }
inline std::optional<Hit3> overlap(const Hull& a, const Hull& b) { return overlapConvex(a, b); }
inline std::optional<Hit3> overlap(const Hull& a, const Box3& b) { return overlapConvex(a, b); }
inline std::optional<Hit3> overlap(const Box3& a, const Hull& b) { return overlapConvex(a, b); }

namespace detail {

// The side of a shape that faces most nearly along d: its corners in order around it, and the way it faces.
struct Facet {
    std::vector<glm::vec3> ring;
    glm::vec3 n{0.0f};              // 0 for a capsule, which has no flat side
};

inline Facet facet(const Box3& b, glm::vec3 d) {
    Side3 s = facing(b, glm::mat3_cast(b.q), d);
    return { { s.mid - s.u - s.w, s.mid + s.u - s.w, s.mid + s.u + s.w, s.mid - s.u + s.w }, s.n };
}
inline Facet facet(const Capsule3& c, glm::vec3 d) {        // the two ends, moved out to the surface
    return { { c.a + d * c.r, c.b + d * c.r }, glm::vec3(0.0f) };
}
inline Facet facet(const Hull& h, glm::vec3 d) {
    Facet out;
    float best = -2.0f, tall = 0.0f;
    glm::vec3 corner(0.0f), u(0.0f);
    for (const std::array<int, 3>& f : h.faces) {
        glm::vec3 a = h.pts[f[0]], e = h.pts[f[1]] - a, across = glm::cross(e, h.pts[f[2]] - a);
        float len = glm::length(across);
        if (len <= 1e-5f * glm::dot(e, e)) continue;        // a sliver
        if (glm::dot(across, d) / len > best + 1e-5f) { best = glm::dot(across, d) / len; out.n = across / len; corner = a; u = glm::normalize(e); }
    }
    // The side can be made of many triangles, so gather every corner that lies in it, and put them in order.
    for (glm::vec3 p : h.pts) tall = std::max(tall, glm::length(p - corner));
    glm::vec3 w = glm::cross(out.n, u);
    std::vector<glm::vec2> flat;
    for (glm::vec3 p : h.pts) if (glm::dot(p - corner, out.n) > -1e-4f * tall) flat.push_back({ glm::dot(p - corner, u), glm::dot(p - corner, w) });
    for (glm::vec2 p : hull(flat).pts) out.ring.push_back(corner + u * p.x + w * p.y);
    return out;
}

// The points of `other`'s near side that lie behind this side, and its deepest point, which can be on another side.
// Points past this side's edges are left out: they are beside the shape, not in it.
template <class B> std::vector<Contact3> pointsOn(const Facet& side, const B& other) {
    std::vector<glm::vec3> ring = facet(other, -side.n).ring;
    glm::vec3 low = farthest(other, -side.n);
    bool lowIsIn = true;
    glm::vec3 mid(0.0f);
    for (glm::vec3 p : side.ring) mid += p / float(side.ring.size());
    for (std::size_t k = 0; k < side.ring.size(); ++k) {
        glm::vec3 p = side.ring[k], out = glm::cross(side.ring[(k + 1) % side.ring.size()] - p, side.n);
        if (glm::dot(out, mid - p) > 0.0f) out = -out;
        ring = cut(ring, out, glm::dot(out, p));
        lowIsIn = lowIsIn && glm::dot(out, low - p) <= 0.0f;
    }
    std::vector<Contact3> at;
    float deepest = 0.0f;
    auto add = [&](glm::vec3 p) {
        float depth = glm::dot(side.ring[0] - p, side.n);
        for (const Contact3& c : at) if (glm::length(c.p - p) < 1e-4f) return;      // cutting a line gives a point twice
        if (depth < 0.0f) return;
        at.push_back({ p, depth });
        deepest = std::max(deepest, depth);
    };
    for (glm::vec3 p : ring) add(p);
    if (lowIsIn && glm::dot(side.ring[0] - low, side.n) > deepest + 0.001f) add(low);
    return at;
}

inline void shift(Box3& s, glm::vec3 by) { s.c += by; }
inline void shift(Capsule3& s, glm::vec3 by) { s.a += by; s.b += by; }
inline void shift(Hull& s, glm::vec3 by) { for (glm::vec3& p : s.pts) p += by; }

template <class A, class B> std::optional<Contacts3> contactsOf(const A& a, const B& b) {
    std::optional<Hit3> hit = overlap(a, b);
    if (!hit) return std::nullopt;
    // As for boxes: a way out through a flat side wins if it is almost as short as the shortest (within 5% and 2 mm).
    const Facet sideA = facet(a, hit->n), sideB = facet(b, -hit->n);
    const float worst = hit->depth / 0.95f + 0.002f, none = std::numeric_limits<float>::infinity();
    const float byA = sideA.n == glm::vec3(0.0f) ? none : glm::dot(sideA.ring[0] - farthest(b, -sideA.n), sideA.n);
    const float byB = sideB.n == glm::vec3(0.0f) ? none : glm::dot(sideB.ring[0] - farthest(a, -sideB.n), sideB.n);
    const bool keepA = byA <= byB + 1e-5f;
    if (std::min(byA, byB) <= worst) {
        Contacts3 out{ keepA ? Hit3{ sideA.n, std::max(byA, 0.0f) } : Hit3{ -sideB.n, std::max(byB, 0.0f) }, keepA ? pointsOn(sideA, b) : pointsOn(sideB, a) };
        if (!out.at.empty()) return out;
    }
    // One point. Move b out until there is a small gap, and take the middle of where they are closest.
    glm::vec3 away = hit->n * (hit->depth + 0.001f);
    B apart = b;
    shift(apart, away);
    Closest<glm::vec3> c = closestConvex(a, apart);
    return Contacts3{ *hit, { { (c.a + c.b - away) * 0.5f, hit->depth } } };
}

} // namespace detail

inline std::optional<Contacts3> contacts(const Hull& a, const Hull& b) { return detail::contactsOf(a, b); }
inline std::optional<Contacts3> contacts(const Hull& a, const Box3& b) { return detail::contactsOf(a, b); }
inline std::optional<Contacts3> contacts(const Box3& a, const Hull& b) { return detail::contactsOf(a, b); }
inline std::optional<Contacts3> contacts(const Hull& a, const Capsule3& b) { return detail::contactsOf(a, b); }
inline std::optional<Contacts3> contacts(const Capsule3& a, const Hull& b) { return detail::contactsOf(a, b); }
inline std::optional<Contacts3> contacts(const Box3& a, const Capsule3& b) { return detail::contactsOf(a, b); }
inline std::optional<Contacts3> contacts(const Capsule3& a, const Box3& b) { return detail::contactsOf(a, b); }

// Two capsules touch at one point, or at two if they lie side by side.
inline std::optional<Contacts3> contacts(const Capsule3& a, const Capsule3& b) {
    std::optional<Hit3> hit = overlap(a, b);
    if (!hit) return std::nullopt;
    Contacts3 out{ *hit, {} };
    float deepest = -1.0f;
    auto add = [&](glm::vec3 p, glm::vec3 q) {              // p and q are on the two center lines
        float depth = a.r + b.r - glm::dot(q - p, hit->n);
        if (depth < 0.0f) return;
        out.at.push_back({ p + hit->n * (a.r - 0.5f * depth), depth });
        deepest = std::max(deepest, depth);
    };
    glm::vec3 u = a.b - a.a, v = b.b - b.a;
    float uu = glm::dot(u, u);
    if (glm::length(glm::cross(u, v)) < 0.1f * glm::length(u) * glm::length(v)) {
        float s = glm::dot(b.a - a.a, u) / uu, t = glm::dot(b.b - a.a, u) / uu;     // the ends of b, along a
        float lo = std::max(0.0f, std::min(s, t)), hi = std::min(1.0f, std::max(s, t));
        if ((hi - lo) * std::sqrt(uu) > 0.01f)
            for (float k : { lo, hi }) { glm::vec3 p = a.a + u * k; add(p, closest(p, detail::core(b))); }
    }
    if (deepest < hit->depth - 0.001f) {                    // the deepest point is not one of those two
        Closest<glm::vec3> c = closest(detail::core(a), detail::core(b));
        out.at.push_back({ c.a + hit->n * (a.r - 0.5f * hit->depth), hit->depth });
    }
    return out;
}

}} // namespace atlas::physics
