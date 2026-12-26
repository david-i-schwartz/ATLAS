#pragma once
// atlas/physics/convex2d.h -- do any two convex shapes overlap, and which way out is shortest?
//
// GJK and EPA never look at sides. They only ask a shape one question: which of your points is farthest along d?
// So they also work for curved shapes. To add your own shape, write two functions beside it, center(shape) and
// farthest(shape, d), where d is a unit vector. Then call overlapConvex(a, b).
//
// Take every point of a minus every point of b. That makes one new convex shape, a - b, and the origin is
// inside it exactly when a and b overlap. For boxes and polygons, overlap2d.h gives the same answers.
#include "atlas/physics/overlap2d.h"
#include "atlas/physics/shapes.h"
#include <type_traits>
#include <utility>

namespace atlas { namespace physics {

struct Ellipse {
    glm::vec2 c{0.0f};      // center
    glm::vec2 half{0.0f};   // half of the width, half of the height. Both must be above 0
    float angle = 0.0f;     // radians
};

inline glm::vec2 center(const Circle& s) { return s.c; }
inline glm::vec2 center(const Box& s) { return s.c; }
inline glm::vec2 center(const Ellipse& s) { return s.c; }
inline glm::vec2 center(const Capsule<glm::vec2>& s) { return (s.a + s.b) * 0.5f; }
inline glm::vec2 center(const Polygon& s) {
    glm::vec2 sum(0.0f);
    for (glm::vec2 p : s.pts) sum += p;
    return sum / float(s.pts.size());
}

inline glm::vec2 farthest(const Circle& s, glm::vec2 d) { return s.c + d * s.r; }
inline glm::vec2 farthest(const Box& s, glm::vec2 d) {
    glm::vec2 r = s.right() * s.half.x, u = s.up() * s.half.y;
    return s.c + (glm::dot(r, d) < 0.0f ? -r : r) + (glm::dot(u, d) < 0.0f ? -u : u);
}
inline glm::vec2 farthest(const Ellipse& s, glm::vec2 d) {
    glm::vec2 r(std::cos(s.angle), std::sin(s.angle)), u(-r.y, r.x);
    glm::vec2 e = glm::normalize(glm::vec2(glm::dot(d, r), glm::dot(d, u)) * s.half) * s.half;
    return s.c + r * e.x + u * e.y;
}
inline glm::vec2 farthest(const Capsule<glm::vec2>& s, glm::vec2 d) { return (glm::dot(s.b - s.a, d) > 0.0f ? s.b : s.a) + d * s.r; }
inline glm::vec2 farthest(const Polygon& s, glm::vec2 d) {
    glm::vec2 best = s.pts[0];
    for (glm::vec2 p : s.pts) if (glm::dot(p - best, d) > 0.0f) best = p;
    return best;
}

namespace detail {

const float TINY = 1e-6f;       // meters: closer than this counts as touching
const int MOST_ROUNDS = 60;

// A unit vector square to p-q, on the side away from r.
inline glm::vec2 squareAway(glm::vec2 p, glm::vec2 q, glm::vec2 r) {
    glm::vec2 e = q - p, n = glm::normalize(glm::vec2(-e.y, e.x));
    return glm::dot(n, r - p) > 0.0f ? -n : n;
}

struct Gjk {
    bool touch = false;
    std::vector<glm::vec2> around;      // a triangle of points of a - b with the origin inside, or empty if they only just touch
    glm::vec2 d{1.0f, 0.0f};            // the last direction tried
};

// GJK: is the origin inside a - b? It keeps up to three points, and always looks from them toward the origin.
template <class A, class B> Gjk gjk(const A& a, const B& b) {
    auto reachTo = [&](glm::vec2 d) { return farthest(a, d) - farthest(b, -d); };
    Gjk found;
    glm::vec2 start = center(a) - center(b);
    if (glm::length(start) > TINY) found.d = glm::normalize(start);
    std::vector<glm::vec2> t{ reachTo(found.d) };
    if (glm::dot(t[0], found.d) < -TINY) return found;
    found.touch = true;
    if (glm::length(t[0]) < TINY) return found;
    found.d = -glm::normalize(t[0]);
    for (int i = 0; i < MOST_ROUNDS; ++i) {
        glm::vec2 w = reachTo(found.d);
        float reach = glm::dot(w, found.d);
        if (reach < -TINY) { found.touch = false; return found; }           // nothing reaches past the origin: apart
        if (reach - glm::dot(t[0], found.d) < TINY) return found;           // nothing new: the origin is on the outline
        t.push_back(w);
        if (t.size() == 2) {
            glm::vec2 e = w - t[0], m = glm::normalize(glm::vec2(-e.y, e.x));
            found.d = glm::dot(m, w) > 0.0f ? -m : m;                   // square to the line, toward the origin
            continue;
        }
        glm::vec2 n1 = squareAway(w, t[1], t[0]), n0 = squareAway(w, t[0], t[1]);
        if (glm::dot(n1, w) < 0.0f) { t.erase(t.begin()); found.d = n1; }               // the origin is past this side
        else if (glm::dot(n0, w) < 0.0f) { t.erase(t.begin() + 1); found.d = n0; }      // or past that one
        else { found.around = t; return found; }
    }
    return found;                                                       // too close to call: say that they touch
}

// EPA: push out the side nearest the origin, until it is on the outline of a - b.
template <class A, class B> Hit epa(const A& a, const B& b, std::vector<glm::vec2> p) {
    glm::vec2 e1 = p[1] - p[0], e2 = p[2] - p[0];
    if (e1.x * e2.y - e1.y * e2.x < 0.0f) std::swap(p[1], p[2]);    // counterclockwise
    for (int i = 0;; ++i) {
        std::size_t side = 0;
        float dist = std::numeric_limits<float>::infinity();
        glm::vec2 n(1.0f, 0.0f);
        for (std::size_t k = 0; k < p.size(); ++k) {
            glm::vec2 e = p[(k + 1) % p.size()] - p[k];
            if (glm::length(e) < TINY) continue;
            glm::vec2 m = glm::normalize(glm::vec2(e.y, -e.x));
            float x = glm::dot(m, p[k]);
            if (x < dist) { dist = x; n = m; side = k; }
        }
        glm::vec2 w = farthest(a, n) - farthest(b, -n);
        float more = glm::dot(w, n) - dist;
        // A curve is never exact, so 0.1 mm is close enough. Going to the outline makes n * depth a true way out.
        if (more <= 1e-4f || i == MOST_ROUNDS) return { n, std::max(0.0f, dist + more) };
        p.insert(p.begin() + std::ptrdiff_t(side) + 1, w);
    }
}

} // namespace detail

// The Hit means the same as in overlap2d.h: moving b by n * depth separates them.
template <class A, class B> std::enable_if_t<std::is_same<decltype(center(std::declval<A>())), glm::vec2>::value, std::optional<Hit>>
overlapConvex(const A& a, const B& b) {
    detail::Gjk found = detail::gjk(a, b);
    if (!found.touch) return std::nullopt;
    if (found.around.empty()) return Hit{ found.d, 0.0f };
    return detail::epa(a, b, found.around);
}

}} // namespace atlas::physics
