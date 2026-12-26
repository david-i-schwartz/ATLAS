#include "atlas/physics/overlap2d.h"
#include "atlas/test.h"
#include "random.h"
using namespace atlas::physics;
using glm::vec2;

namespace {
Box randomBox(Random& r) {
    return { vec2(r(-2, 2), r(-2, 2)), vec2(r(0.1f, 1.5f), r(0.1f, 1.5f)), r(-3.2f, 3.2f) };
}
float cross(vec2 a, vec2 b) { return a.x * b.y - a.y * b.x; }
bool inside(const Polygon& p, vec2 x) {
    bool pos = false, neg = false;
    for (std::size_t i = 0; i < p.pts.size(); ++i) {
        float s = cross(p.pts[(i + 1) % p.pts.size()] - p.pts[i], x - p.pts[i]);
        pos |= s > 0;
        neg |= s < 0;
    }
    return !(pos && neg);
}
bool cross(vec2 a, vec2 b, vec2 c, vec2 d) {
    return cross(b - a, c - a) * cross(b - a, d - a) < 0 && cross(d - c, a - c) * cross(d - c, b - c) < 0;
}
// The second method: a corner of one is inside the other, or two sides cross.
bool byGeometry(const Polygon& a, const Polygon& b) {
    for (vec2 q : a.pts) if (inside(b, q)) return true;
    for (vec2 q : b.pts) if (inside(a, q)) return true;
    for (std::size_t i = 0; i < a.pts.size(); ++i)
        for (std::size_t j = 0; j < b.pts.size(); ++j)
            if (cross(a.pts[i], a.pts[(i + 1) % a.pts.size()], b.pts[j], b.pts[(j + 1) % b.pts.size()])) return true;
    return false;
}
Box moved(Box s, vec2 d) { s.c += d; return s; }
Polygon moved(Polygon s, vec2 d) { for (vec2& p : s.pts) p += d; return s; }

// A hit's way out must work, and going 2% less far must not.
template <class A, class B> void checkWayOut(const A& a, const B& b, const Hit& h) {
    CHECK_NEAR(glm::length(h.n), 1.0, 1e-5);
    CHECK(h.depth >= 0.0f);
    std::optional<Hit> after = overlap(a, moved(b, h.n * (h.depth + 1e-4f)));
    CHECK(!after || after->depth < 1e-4f);
    if (h.depth > 1e-2f) CHECK(overlap(a, moved(b, h.n * (0.98f * h.depth))));
}
} // namespace

TEST_CASE(boxes_agree_with_geometry_and_the_way_out_works) {
    Random r;
    int hits = 0;
    for (int i = 0; i < 20000; ++i) {
        Box a = randomBox(r), b = randomBox(r);
        std::optional<Hit> h = overlap(a, b);
        if (h && h->depth < 1e-4f) continue;                 // too close to call in single precision
        CHECK(bool(h) == byGeometry(toPolygon(a), toPolygon(b)));
        if (!h) continue;
        ++hits;
        checkWayOut(a, b, *h);
        // the polygon version must give the same depth
        std::optional<Hit> p = overlap(toPolygon(a), toPolygon(b));
        CHECK(p);
        if (p) CHECK_NEAR(p->depth, h->depth, 1e-4);
    }
    CHECK(hits > 5000 && hits < 15000);                      // the cases must not be all one kind
}

// No shorter way out exists: try 720 directions, and the best of them is never shorter.
TEST_CASE(no_direction_gives_a_shorter_way_out) {
    Random r;
    for (int i = 0; i < 300; ++i) {
        Box a = randomBox(r), b = randomBox(r);
        std::optional<Hit> h = overlap(a, b);
        if (!h) continue;
        float best = 1e9f;
        for (int k = 0; k < 720; ++k) {
            float t = float(k) * 6.2831853f / 720.0f;
            vec2 u(std::cos(t), std::sin(t));
            best = std::min(best, detail::shadow(a, u).hi - detail::shadow(b, u).lo);
        }
        CHECK(h->depth <= best + 1e-4f);
    }
}

TEST_CASE(circles_and_boxes_agree_with_a_many_sided_polygon) {
    Random r;
    int hits = 0;
    for (int i = 0; i < 2000; ++i) {
        Circle a{ vec2(r(-2, 2), r(-2, 2)), r(0.1f, 1.2f) };
        Box b = randomBox(r);
        Polygon round;
        for (int k = 0; k < 256; ++k) {
            float t = float(k) * 6.2831853f / 256.0f;
            round.pts.push_back(a.c + a.r * vec2(std::cos(t), std::sin(t)));
        }
        std::optional<Hit> h = overlap(a, b), p = overlap(round, toPolygon(b));
        if (h && h->depth < 1e-2f) continue;
        CHECK(bool(h) == bool(p));
        if (!h || !p) continue;
        ++hits;
        CHECK_NEAR(h->depth, p->depth, 1e-2);
        checkWayOut(a, b, *h);
        std::optional<Hit> flipped = overlap(b, a);
        CHECK(flipped && flipped->n == -h->n && flipped->depth == h->depth);
    }
    CHECK(hits > 300);
}

TEST_CASE(circles_known_answers) {
    std::optional<Hit> h = overlap(Circle{ { 0, 0 }, 5 }, Circle{ { 6, 0 }, 3 });
    CHECK(h && h->n == vec2(1, 0) && h->depth == 2.0f);
    CHECK(!overlap(Circle{ { 0, 0 }, 5 }, Circle{ { 9, 0 }, 3 }));
    h = overlap(Circle{ { 0, 0 }, 5 }, Circle{ { 8, 0 }, 3 });                 // only just touching
    CHECK(h && h->depth == 0.0f);
    h = overlap(Circle{ { 1, 1 }, 2 }, Circle{ { 1, 1 }, 3 });                 // the same center
    CHECK(h && glm::length(h->n) == 1.0f && h->depth == 5.0f);
}

TEST_CASE(boxes_known_answers) {
    std::optional<Hit> h = overlap(Box{ { 0, 0 }, { 1, 1 } }, Box{ { 1.5f, 0.2f }, { 1, 1 } });
    CHECK(h && h->n == vec2(1, 0));
    if (h) CHECK_NEAR(h->depth, 0.5, 1e-6);
    h = overlap(Box{ { 0, 0 }, { 5, 5 } }, Box{ { 1, 0 }, { 1, 1 } });         // one inside the other
    if (h) CHECK_NEAR(h->depth, 5.0, 1e-5);
    CHECK(h);
    h = overlap(Box{ { 0, 0 }, { 1, 1 } }, Box{ { 0, 0 }, { 1, 1 } });         // the same box twice
    CHECK(h && h->depth == 2.0f);
}

// The IGME 309 version of this test missed this overlap.
TEST_CASE(a_repeated_corner_does_not_hide_an_overlap) {
    Polygon a = toPolygon(Box{ { 0, 0 }, { 1, 1 } }), b = toPolygon(Box{ { 0.5f, 0 }, { 1, 1 } });
    a.pts.push_back(a.pts.back());
    std::optional<Hit> h = overlap(a, b);
    CHECK(h);
    if (h) CHECK_NEAR(h->depth, 1.5, 1e-6);
    CHECK(!overlap(a, moved(b, { 5, 0 })));
    CHECK(!overlap(Polygon{}, b));
}
