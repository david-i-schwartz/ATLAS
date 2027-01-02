#include "atlas/physics/convex3d.h"
#include "atlas/test.h"
#include "shapes3d.h"

namespace {
Hull anyHull(Random& r) {
    std::vector<vec3> pts;
    vec3 c = anywhere<vec3>(r, 1);
    for (int i = 0; i < 12; ++i) pts.push_back(c + anywhere<vec3>(r, 0.8f));
    return hull(pts);
}
Cylinder anyCylinder(Random& r) { return { anywhere<vec3>(r, 1.5f), anywhere<vec3>(r, 1.5f), r(0.1f, 0.6f) }; }
Ellipsoid anyEllipsoid(Random& r) { return { anywhere<vec3>(r, 1.5f), { r(0.2f, 1), r(0.2f, 1), r(0.2f, 1) }, turned(r) }; }
Sphere anySphere(Random& r) { return { anywhere<vec3>(r, 1.5f), r(0.1f, 0.8f) }; }

// Is p in the shape? For any direction d, it may not be past the farthest point.
template <class S> bool inside(const S& s, vec3 p, Random& r, float slack) {
    for (int i = 0; i < 30; ++i) {
        vec3 d = glm::normalize(anywhere<vec3>(r, 1) + vec3(1e-4f));
        if (glm::dot(p - farthest(s, d), d) > slack) return false;
    }
    return true;
}

// A plane between the two shapes that is as wide as their distance proves that they are no closer than that.
template <class A, class B> void tryPair(Random& r, A makeA, B makeB, int& apart, int& meet) {
    for (int i = 0; i < 400; ++i) {
        auto a = makeA(r);
        auto b = makeB(r);
        Closest<vec3> c = closestConvex(a, b);
        std::optional<Hit3> hit = overlapConvex(a, b);
        CHECK(inside(a, c.a, r, 1e-4f) && inside(b, c.b, r, 1e-4f));
        CHECK(std::abs(glm::length(c.b - c.a) - c.distance) < 1e-5f);
        if (c.distance > 1e-3f) {
            ++apart;
            CHECK(!hit);
            vec3 n = (c.b - c.a) / c.distance;
            CHECK(std::abs(glm::dot(farthest(b, -n) - farthest(a, n), n) - c.distance) < 1e-4f);
        } else if (hit && hit->depth > 1e-3f) {
            ++meet;
            CHECK(c.distance < 1e-5f);
            // A true way out, and no other direction is shorter.
            CHECK(std::abs(glm::length(hit->n) - 1) < 1e-5f);
            CHECK(std::abs(glm::dot(farthest(a, hit->n) - farthest(b, -hit->n), hit->n) - hit->depth) < 2e-4f);
            for (int k = 0; k < 300; ++k) {
                vec3 d = glm::normalize(k % 2 ? hit->n + anywhere<vec3>(r, 0.1f) : anywhere<vec3>(r, 1) + vec3(1e-4f));
                CHECK(glm::dot(farthest(a, d) - farthest(b, -d), d) > hit->depth - 3e-4f);
            }
        }
    }
}
} // namespace

TEST_CASE(convex3d_curved_and_mixed) {
    Random r;
    int apart = 0, meet = 0;
    tryPair(r, anyCylinder, anyCylinder, apart, meet);
    tryPair(r, anyEllipsoid, anyEllipsoid, apart, meet);
    tryPair(r, anyCylinder, anyBox, apart, meet);
    CHECK(apart > 100 && meet > 100);
}
TEST_CASE(convex3d_flat_sided) {
    Random r;
    int apart = 0, meet = 0;
    tryPair(r, anyHull, anyHull, apart, meet);
    tryPair(r, anyHull, anyTriangle, apart, meet);
    tryPair(r, anySphere, anyHull, apart, meet);
    CHECK(apart > 100 && meet > 100);
}

TEST_CASE(convex3d_matches_the_box_test) {
    Random r;
    int both = 0;
    for (int i = 0; i < 1500; ++i) {
        Box3 a = anyBox(r), b = anyBox(r);
        if (i % 3 == 0) a.q = b.q = glm::quat(1, 0, 0, 0);          // upright boxes have the most ties
        b.c *= 1.5f;
        std::optional<Hit3> sat = overlap(a, b), gjk = overlapConvex(a, b);
        if (sat && gjk) { ++both; CHECK(gjk->depth < sat->depth + 2e-4f && gjk->depth > 0.95f * sat->depth - 0.0022f); }     // overlap prefers sides to edges by that much
        else CHECK((!sat && !gjk) || (sat ? sat->depth : gjk->depth) < 1e-4f);
    }
    CHECK(both > 300);
}

TEST_CASE(convex3d_matches_spheres_capsules_and_triangles) {
    Random r;
    auto same = [](std::optional<Hit3> want, std::optional<Hit3> got) {
        if (want && got) CHECK(std::abs(want->depth - got->depth) < 5e-4f);
        else CHECK((!want && !got) || (want ? want->depth : got->depth) < 1e-4f);
    };
    for (int i = 0; i < 1000; ++i) {
        Sphere s = anySphere(r);
        Capsule3 p = anyCapsule(r), q = anyCapsule(r);
        Box3 b = anyBox(r);
        Triangle3 t = anyTriangle(r);
        same(overlap(s, b), overlapConvex(s, b));
        same(overlap(p, q), overlapConvex(p, q));
        same(overlap(p, b), overlapConvex(p, b));
        same(overlap(p, t), overlapConvex(p, t));
        Closest<vec3> want = closest(Segment<vec3>{ p.a, p.b }, t), got = closestConvex(Segment<vec3>{ p.a, p.b }, t);
        CHECK(std::abs(want.distance - got.distance) < 2e-5f);
    }
}

// The library knows that a ball is a point with a coat, and a capsule a line with one. Plain hides that, so GJK and EPA must
// work from the curve itself. Both ways must agree, and the one that knows must be exact.
namespace {
template <class S> struct Plain { S s; };
template <class S> vec3 center(const Plain<S>& p) { return atlas::physics::center(p.s); }
template <class S> vec3 farthest(const Plain<S>& p, vec3 d) { return atlas::physics::farthest(p.s, d); }
}
TEST_CASE(convex3d_round_coats) {
    Random r;
    int meet = 0;
    for (int i = 0; i < 1500; ++i) {
        Sphere a = anySphere(r), b = anySphere(r);
        b.c = a.c + (b.c - a.c) * 0.4f;
        float want = a.r + b.r - glm::length(b.c - a.c);
        std::optional<Hit3> hit = overlapConvex(a, b), plain = overlapConvex(Plain<Sphere>{ a }, Plain<Sphere>{ b });
        if (std::abs(want) > 1e-4f) CHECK(bool(hit) == (want > 0.0f) && bool(plain) == (want > 0.0f));
        if (!hit || !plain || want < 1e-4f) continue;
        ++meet;
        CHECK(std::abs(hit->depth - want) < 2e-6f && std::abs(plain->depth - want) < 1.1e-4f);
        if (glm::length(b.c - a.c) > 0.01f) CHECK(glm::length(hit->n - glm::normalize(b.c - a.c)) < 1e-4f);
        Capsule3 p = anyCapsule(r), q = anyCapsule(r);
        hit = overlapConvex(p, q);
        plain = overlapConvex(Plain<Capsule3>{ p }, Plain<Capsule3>{ q });
        if (hit && plain) CHECK(std::abs(hit->depth - plain->depth) < 2.1e-4f);
        else CHECK((hit ? hit->depth : plain ? plain->depth : 0.0f) < 1e-4f);
    }
    CHECK(meet > 200);
}

TEST_CASE(closest_convex_in_2d) {
    Random r;
    int apart = 0;
    for (int i = 0; i < 1500; ++i) {
        Box a{ anywhere<vec2>(r, 1.5f), { r(0.1f, 1), r(0.1f, 1) }, r(-3, 3) }, b{ anywhere<vec2>(r, 1.5f), { r(0.1f, 1), r(0.1f, 1) }, r(-3, 3) };
        float want = 99;                                    // the closest pair of sides
        std::vector<vec2> p = corners(a), q = corners(b);
        for (int x = 0; x < 4; ++x) for (int y = 0; y < 4; ++y)
            want = std::min(want, closest(Segment<vec2>{ p[x], p[(x + 1) % 4] }, Segment<vec2>{ q[y], q[(y + 1) % 4] }).distance);
        if (overlap(a, b)) want = 0;
        Closest<vec2> got = closestConvex(a, b);
        CHECK(std::abs(got.distance - want) < 1e-5f);
        apart += want > 0;
    }
    CHECK(apart > 300);
}

TEST_CASE(convex3d_touching_and_in_the_middle) {
    Box3 a{ vec3(0), vec3(1) }, b{ { 2, 0, 0 }, vec3(1) };              // side to side
    std::optional<Hit3> hit = overlapConvex(a, b);
    CHECK(hit && hit->depth < 1e-4f && std::abs(hit->n.x - 1) < 1e-4f);
    CHECK(closestConvex(a, b).distance < 1e-6f);
    b.c.x = 2.001f;
    CHECK(!overlapConvex(a, b));
    CHECK_NEAR(closestConvex(a, b).distance, 0.001, 1e-5);
    b.c = vec3(0);                                                      // exactly on top of each other
    hit = overlapConvex(a, b);
    CHECK(hit && std::abs(hit->depth - 2) < 1e-3f);
    hit = overlapConvex(Sphere{ vec3(1), 0.5f }, Sphere{ vec3(1), 0.25f });
    CHECK(hit && std::abs(hit->depth - 0.75f) < 5e-3f);                 // every way is as short, so this one is the least exact
    Triangle3 t{ { 0, 0, 0 }, { 1, 0, 0 }, { 0, 1, 0 } }, u{ { 0.2f, 0.2f, 0 }, { 1, 1, 0 }, { 0.2f, 1, 0 } };
    hit = overlapConvex(t, u);                                          // two flat things in one plane
    CHECK(hit && hit->depth == 0.0f && std::abs(std::abs(hit->n.z) - 1) < 1e-5f);
}
