#include "atlas/physics/convex2d.h"
#include "atlas/physics/overlap3d.h"
#include "atlas/physics/springs.h"
#include "atlas/test.h"
#include "shapes3d.h"

namespace {
Capsule3 moved(Capsule3 s, vec3 d) { s.a += d; s.b += d; return s; }
Triangle3 moved(Triangle3 s, vec3 d) { s.a += d; s.b += d; s.c += d; return s; }
Box3 moved(Box3 s, vec3 d) { s.c += d; return s; }
float gap(const Capsule3& a, const Capsule3& b) { return closest(detail::core(a), detail::core(b)).distance - a.r - b.r; }
template <class S> float gap(const Capsule3& a, const S& b) { return closest(detail::core(a), b).distance - a.r; }

// The gap comes from closest.h, which has its own proof. Then the way out must part the two shapes, just barely, and
// none of many other directions may do it in 97% of the distance.
template <class S> void tryShapes(S (*make)(Random&), int needDeep) {
    Random r;
    int hits = 0, deep = 0, wrong = 0, notApart = 0, notShort = 0, notSwapped = 0;
    for (int i = 0; i < 3000; ++i) {
        Capsule3 a = anyCapsule(r);
        if (i % 5 == 0) a.b = a.a;
        S b = make(r);
        std::optional<Hit3> h = overlap(a, b), back = overlap(b, a);
        if (bool(h) != (gap(a, b) <= 0)) ++wrong;
        if (!h) continue;
        ++hits;
        if (gap(a, b) + a.r < 1e-5f) ++deep;
        if (std::abs(gap(a, moved(b, h->n * h->depth))) > 2e-4f || std::abs(glm::length(h->n) - 1) > 1e-4f) ++notApart;
        for (int k = 0; k < 40; ++k) {
            vec3 u = k < 30 ? glm::normalize(anywhere<vec3>(r, 1) + vec3(1e-4f)) : glm::normalize(h->n + anywhere<vec3>(r, 0.2f));
            if (gap(a, moved(b, u * (0.97f * h->depth))) > 1e-4f) { ++notShort; break; }
        }
        if (!back || std::abs(back->depth - h->depth) > 2e-4f || std::abs(gap(a, moved(b, -back->n * back->depth))) > 2e-4f) ++notSwapped;
    }
    CHECK(wrong == 0);
    CHECK(notApart == 0);
    CHECK(notShort == 0);
    CHECK(notSwapped == 0);
    CHECK(hits > 500 && deep >= needDeep);
}
} // namespace

TEST_CASE(capsule_against_capsule) { tryShapes<Capsule3>(anyCapsule, 0); }
TEST_CASE(capsule_against_box) { tryShapes<Box3>(anyBox, 300); }
TEST_CASE(capsule_against_triangle) { tryShapes<Triangle3>(anyTriangle, 100); }

TEST_CASE(overlap3d_known_answers) {
    std::optional<Hit3> h = overlap(Sphere{ { 0, 0, 0 }, 1 }, Sphere{ { 0, 1.5f, 0 }, 1 });
    CHECK(h && h->n == vec3(0, 1, 0));
    if (h) CHECK_NEAR(h->depth, 0.5, 1e-6);
    CHECK(overlap(Sphere{ { 0, 0, 0 }, 1 }, Sphere{ { 2, 0, 0 }, 1 }));             // just touching
    CHECK(!overlap(Sphere{ { 0, 0, 0 }, 1 }, Sphere{ { 2.001f, 0, 0 }, 1 }));
    h = overlap(Sphere{ { 1, 1, 1 }, 1 }, Sphere{ { 1, 1, 1 }, 2 });                // the same center: any way out will do
    CHECK(h && std::abs(h->depth - 3) < 1e-5f && std::abs(glm::length(h->n) - 1) < 1e-5f);

    Box3 box{ { 0, 0, 0 }, { 1, 2, 3 } };
    h = overlap(Sphere{ { 0.8f, 0, 0 }, 0.5f }, box);                               // its center is inside: out by the closest side
    CHECK(h && glm::length(h->n - vec3(-1, 0, 0)) < 1e-6f);
    if (h) CHECK_NEAR(h->depth, 0.7, 1e-5);

    // Two capsules that cross, that lie in line, and that share a center line.
    Capsule3 x{ { -1, 0, 0 }, { 1, 0, 0 }, 0.25f };
    h = overlap(x, Capsule3{ { 0, 0, -1 }, { 0, 0, 1 }, 0.25f });
    CHECK(h && std::abs(std::abs(h->n.y) - 1) < 1e-5f && std::abs(h->depth - 0.5f) < 1e-5f);
    h = overlap(x, Capsule3{ { 0.5f, 0, 0 }, { 3, 0, 0 }, 0.25f });
    CHECK(h && std::abs(h->n.x) < 1e-5f && std::abs(h->depth - 0.5f) < 1e-5f);
    h = overlap(x, Sphere{ { 0, 0, 0 }, 0.25f });
    CHECK(h && std::abs(h->n.x) < 1e-5f && std::abs(h->depth - 0.5f) < 1e-5f);

    // A sphere on a floor made of triangles.
    h = overlap(Triangle3{ { -5, 0, -5 }, { 5, 0, -5 }, { 0, 0, 9 } }, Sphere{ { 0, 0.9f, 0 }, 1 });
    CHECK(h && glm::length(h->n - vec3(0, 1, 0)) < 1e-5f && std::abs(h->depth - 0.1f) < 1e-5f);
}

// In 2D a capsule goes through GJK and EPA, so it works with every 2D shape. Check it against closest points.
TEST_CASE(capsules_in_2d) {
    Random r;
    int hits = 0, wrong = 0, off = 0;
    for (int i = 0; i < 4000; ++i) {
        Capsule<vec2> a{ anywhere<vec2>(r, 1.5f), anywhere<vec2>(r, 1.5f), r(0.1f, 0.5f) }, c{ anywhere<vec2>(r, 1.5f), anywhere<vec2>(r, 1.5f), r(0.1f, 0.5f) };
        Box b{ anywhere<vec2>(r, 1.5f), { r(0.2f, 0.8f), r(0.2f, 0.8f) }, r(-3, 3) };
        Segment<vec2> core{ a.a, a.b };
        for (int k = 0; k < 2; ++k) {
            float gap = k ? closest(core, b).distance - a.r : closest(core, Segment<vec2>{ c.a, c.b }).distance - a.r - c.r;
            std::optional<Hit> h = k ? overlapConvex(a, b) : overlapConvex(a, c);
            if (std::abs(gap) > 1e-3f && bool(h) != (gap < 0)) ++wrong;
            if (!h) continue;
            ++hits;
            vec2 d = h->n * h->depth;
            Box b2{ b.c + d, b.half, b.angle };
            float after = k ? closest(core, b2).distance - a.r : closest(core, Segment<vec2>{ c.a + d, c.b + d }).distance - a.r - c.r;
            if (std::abs(after) > 2e-3f) ++off;
        }
    }
    CHECK(hits > 1000);
    CHECK(wrong == 0);
    CHECK(off == 0);
}

// A cloth falls on a capsule, the way the README shows. Every point stays out of it, and the cloth is held up.
TEST_CASE(cloth_falls_on_a_capsule) {
    Net<vec3> cloth = makeCloth(vec3(-0.5f, 0.5f, -0.5f), vec3(1, 0, 0), vec3(0, 0, 1), 12, 12, 0.5f, 500.0f, 0.5f);
    cloth.air = 0.01f;
    Capsule3 log{ { -1, 0, 0 }, { 1, 0, 0 }, 0.2f };
    for (int i = 0; i < 120; ++i) {
        stepSpringsImplicit(cloth, 1.0f / 60.0f);
        for (NetPoint<vec3>& p : cloth.points)
            if (auto hit = overlap(log, Sphere{ p.x, 0.01f })) {
                p.x += hit->n * hit->depth;
                p.v -= hit->n * std::min(glm::dot(p.v, hit->n), 0.0f);
            }
    }
    float top = -9;
    for (const NetPoint<vec3>& p : cloth.points) {
        CHECK(glm::length(closest(p.x, Segment<vec3>{ log.a, log.b }) - p.x) > 0.2099f);
        top = std::max(top, p.x.y);
    }
    CHECK_NEAR(top, 0.21, 0.01);
}
