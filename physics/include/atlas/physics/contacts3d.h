#pragma once
// atlas/physics/contacts3d.h -- do two 3D boxes overlap, which way out is short, and where do they touch?
//
// overlap(a, b) and contacts(a, b) work as in 2D: they return nothing when the boxes are apart.
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <algorithm>
#include <cmath>
#include <optional>
#include <vector>

namespace atlas { namespace physics {

struct Box3 {
    glm::vec3 c{0.0f};                      // center
    glm::vec3 half{0.0f};                   // half of each side
    glm::quat q{1.0f, 0.0f, 0.0f, 0.0f};    // how it is turned: a quaternion of length 1
};

struct Hit3 {
    glm::vec3 n{0.0f};      // unit vector, from a toward b: moving b by n * depth separates them
    float depth = 0.0f;
};

struct Contact3 {
    glm::vec3 p{0.0f};      // where
    float depth = 0.0f;     // how far in, at this point
};

struct Contacts3 {
    Hit3 hit;
    std::vector<Contact3> at;       // 1 to 8 points
};

namespace detail {

// How far a box reaches from its center along the unit vector u. The columns of R are the box's own axes.
inline float reach(glm::vec3 half, const glm::mat3& R, glm::vec3 u) { return glm::dot(half, glm::abs(u * R)); }

struct Way {                // the way out, and the direction that gave it:
    Hit3 hit;
    int k = -1;             // 0 to 2, a side of a; 3 to 5, a side of b; 6 to 14, square to an edge of each
};

// The separating axis test in 3D has 15 directions. The 9 from pairs of edges matter: without them, two
// crossed edges look like a hit when there is still a gap between them.
inline std::optional<Way> wayOut(const Box3& a, const glm::mat3& A, const Box3& b, const glm::mat3& B) {
    glm::vec3 d = b.c - a.c;
    Way side, edge;
    side.hit.depth = edge.hit.depth = 1e30f;
    auto gap = [&](int k, glm::vec3 u, Way& best) {
        float along = glm::dot(d, u);
        float depth = reach(a.half, A, u) + reach(b.half, B, u) - std::abs(along);
        if (depth < best.hit.depth - 1e-6f) best = { { along < 0.0f ? -u : u, depth }, k };
        return depth < 0.0f;
    };
    for (int i = 0; i < 3; ++i) if (gap(i, A[i], side)) return std::nullopt;
    for (int i = 0; i < 3; ++i) if (gap(3 + i, B[i], side)) return std::nullopt;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) {
            glm::vec3 u = glm::cross(A[i], B[j]);
            float len = glm::length(u);
            if (len < 1e-4f) continue;                              // parallel edges give no new direction
            if (gap(6 + 3 * i + j, u / len, edge)) return std::nullopt;
        }
    return edge.hit.depth < 0.95f * side.hit.depth - 0.002f ? edge : side;
}

struct Side3 { glm::vec3 n, mid, u, w; };       // the way it faces, its middle, and half of it along each edge

inline Side3 facing(const Box3& b, const glm::mat3& R, glm::vec3 d) {
    int k = 0;
    float best = 0.0f;
    for (int i = 0; i < 3; ++i) {
        float x = glm::dot(R[i], d);
        if (std::abs(x) > std::abs(best) + 1e-6f) { best = x; k = i; }
    }
    int i = (k + 1) % 3, j = (k + 2) % 3;
    glm::vec3 n = best < 0.0f ? -R[k] : R[k];
    return { n, b.c + n * b.half[k], R[i] * b.half[i], R[j] * b.half[j] };
}

// Cuts a flat shape: keeps the part where dot(p, u) <= most.
inline std::vector<glm::vec3> cut(const std::vector<glm::vec3>& ring, glm::vec3 u, float most) {
    std::vector<glm::vec3> out;
    for (std::size_t i = 0; i < ring.size(); ++i) {
        glm::vec3 p = ring[i], q = ring[(i + 1) % ring.size()];
        float x = glm::dot(p, u) - most, y = glm::dot(q, u) - most;
        if (x <= 0.0f) out.push_back(p);
        if ((x < 0.0f && y > 0.0f) || (x > 0.0f && y < 0.0f)) out.push_back(p + (q - p) * (x / (x - y)));
    }
    return out;
}

// The middle of the edge along the box's axis k that reaches farthest along d.
inline glm::vec3 edgeMiddle(const Box3& b, const glm::mat3& R, int k, glm::vec3 d) {
    glm::vec3 m = b.c;
    for (int i = 0; i < 3; ++i) if (i != k) m += R[i] * (glm::dot(R[i], d) < 0.0f ? -b.half[i] : b.half[i]);
    return m;
}

} // namespace detail

// The way out is the shortest, with one exception. If a way through a side is almost as short as a way
// through two edges, the side wins (within 5% and 2 mm), because a side gives more points to rest on.
inline std::optional<Hit3> overlap(const Box3& a, const Box3& b) {
    std::optional<detail::Way> way = detail::wayOut(a, glm::mat3_cast(a.q), b, glm::mat3_cast(b.q));
    if (!way) return std::nullopt;
    return way->hit;
}

inline std::optional<Contacts3> contacts(const Box3& a, const Box3& b) {
    glm::mat3 A = glm::mat3_cast(a.q), B = glm::mat3_cast(b.q);
    std::optional<detail::Way> way = detail::wayOut(a, A, b, B);
    if (!way) return std::nullopt;
    Contacts3 out{ way->hit, {} };
    glm::vec3 n = way->hit.n;

    if (way->k >= 6) {      // two edges cross: one point, halfway between them where they pass closest
        int i = (way->k - 6) / 3, j = (way->k - 6) % 3;
        glm::vec3 p = detail::edgeMiddle(a, A, i, n), q = detail::edgeMiddle(b, B, j, -n), d = q - p;
        float c = glm::dot(A[i], B[j]), s = 1.0f - c * c, x = glm::dot(d, A[i]), y = glm::dot(d, B[j]);
        p += A[i] * ((x - c * y) / s);
        q += B[j] * ((c * x - y) / s);
        out.at.push_back({ (p + q) * 0.5f, way->hit.depth });
        return out;
    }

    // One side stays whole. The other box's facing side is cut at its four edges, and what lies behind it touches.
    bool keepA = way->k < 3;
    glm::vec3 m = keepA ? n : -n;
    detail::Side3 whole = detail::facing(keepA ? a : b, keepA ? A : B, m);
    detail::Side3 other = detail::facing(keepA ? b : a, keepA ? B : A, -m);
    std::vector<glm::vec3> ring{ other.mid - other.u - other.w, other.mid + other.u - other.w,
                                 other.mid + other.u + other.w, other.mid - other.u + other.w };
    glm::vec3 lowest = ring[0];
    for (glm::vec3 p : ring) if (glm::dot(p - lowest, m) < 0.0f) lowest = p;
    for (glm::vec3 e : { whole.u, -whole.u, whole.w, -whole.w }) ring = detail::cut(ring, e, glm::dot(whole.mid + e, e));
    for (glm::vec3 p : ring) {
        float depth = glm::dot(whole.mid - p, m);
        if (depth >= 0.0f) out.at.push_back({ p, depth });
    }
    if (out.at.empty()) out.at.push_back({ lowest, 0.0f });         // they only just touch, and rounding hid it
    return out;
}

}} // namespace atlas::physics
