#include "atlas/physics/moving.h"
#include "atlas/physics/sweep2d.h"
#include "atlas/test.h"
#include "shapes3d.h"

namespace {
// Compares firstTouch with small steps: they must not overlap before that time, and they must be close at that time.
template <class A, class B, class V> void tryTouch(const A& a, const Motion<V>& ma, const B& b, const Motion<V>& mb, int& hits, int& misses) {
    const float dt = 1;
    if (overlapConvex(a, b)) return;
    std::optional<FirstTouch<V>> got = firstTouch(a, ma, b, mb, dt);
    float end = got ? got->time : dt;
    for (int k = 0; k <= 60; ++k) {
        float t = end * float(k) / 60;
        std::optional<float> depth;
        if (auto o = overlapConvex(moved(a, ma, t), moved(b, mb, t))) depth = o->depth;
        CHECK(!depth || *depth < 1e-5f);
    }
    if (!got) { ++misses; return; }
    ++hits;
    A na = moved(a, ma, got->time);
    B nb = moved(b, mb, got->time);
    Closest<V> c = closestConvex(na, nb);
    CHECK(c.distance <= 1.01e-3f && glm::length(c.a - got->p) < 0.05f);
    CHECK(std::abs(glm::length(got->n) - 1) < 1e-4f && glm::dot(center(nb) - center(na), got->n) > -1e-3f);
}
Motion<vec3> any3(Random& r) { return { anywhere<vec3>(r, 1), anywhere<vec3>(r, 5) }; }
Motion<vec3> toward3(Random& r) { return { anywhere<vec3>(r, 1.5f) + vec3(3, 0, 0), anywhere<vec3>(r, 5) }; }
Motion<vec2> any2(Random& r) { return { anywhere<vec2>(r, 4), r(-8, 8) }; }
} // namespace

TEST_CASE(first_touch_3d) {
    Random r;
    int hits = 0, misses = 0;
    for (int i = 0; i < 250; ++i) {
        Box3 a = anyBox(r), b = anyBox(r);
        a.c.x -= 2.5f;
        tryTouch(a, toward3(r), b, any3(r), hits, misses);
        Cylinder c{ anywhere<vec3>(r, 1), anywhere<vec3>(r, 1) + vec3(0, 0.1f, 0), r(0.1f, 0.5f) };
        tryTouch(a, toward3(r), c, any3(r), hits, misses);
        std::vector<vec3> pts;
        for (int k = 0; k < 10; ++k) pts.push_back(anywhere<vec3>(r, 0.8f));
        tryTouch(anyTriangle(r), toward3(r), moved(hull(pts), Motion<vec3>{ { 3, 0, 0 }, {} }, 1), any3(r), hits, misses);
    }
    CHECK(hits > 150 && misses > 150);
}

TEST_CASE(first_touch_2d) {
    Random r;
    int hits = 0, misses = 0;
    for (int i = 0; i < 400; ++i) {
        Box a{ { r(-4, -2), r(-1, 1) }, { r(0.1f, 1), r(0.1f, 1) }, r(-3, 3) };
        tryTouch(a, any2(r), Box{ { 0, 0 }, { r(0.02f, 1), r(0.1f, 1) }, r(-3, 3) }, any2(r), hits, misses);
        tryTouch(a, any2(r), Ellipse{ { 0, 0 }, { r(0.2f, 1), r(0.2f, 1) }, r(-3, 3) }, any2(r), hits, misses);
    }
    CHECK(hits > 100 && misses > 100);
}

TEST_CASE(first_touch_matches_the_box_sweep) {
    Random r;
    int hits = 0;
    for (int i = 0; i < 2000; ++i) {
        Box a{ anywhere<vec2>(r, 3), { r(0.1f, 1), r(0.1f, 1) }, 0 }, b{ anywhere<vec2>(r, 3), { r(0.1f, 1), r(0.1f, 1) }, 0 };
        vec2 v = anywhere<vec2>(r, 8);
        if (overlap(a, b)) continue;
        std::optional<SweepHit> want = sweep(a, v, b, 1);
        std::optional<FirstTouch<vec2>> got = firstTouch(a, Motion<vec2>{ v, 0 }, b, Motion<vec2>{}, 1, 1e-4f);
        if (want && got) {
            ++hits;
            CHECK(got->time <= want->time + 1e-5f);
            // It stops 0.1 mm early, measured across the gap.
            float into = std::abs(glm::dot(v, want->n));
            CHECK(want->time - got->time < 1.2e-4f / into + 1e-5f);
        } else if (want) {
            CHECK(want->time > 0.999f);                     // it may be just past the end for one of the two
        } else if (got) {                                   // a near miss, or right at the end
            Box end = moved(a, Motion<vec2>{ v, 0 }, got->time);
            CHECK(closestConvex(end, b).distance <= 1.1e-4f);
        }
    }
    CHECK(hits > 200);
}

TEST_CASE(first_touch_known_times) {
    // A bullet through a thin wall: at 900 m/s, a step of 1/60 s goes 15 m.
    Sphere bullet{ { 0, 0, 0 }, 0.01f };
    Box3 wall{ { 9.1f, 0, 0 }, { 0.05f, 2, 2 } };
    auto hit = firstTouch(bullet, Motion<vec3>{ { 900, 0, 0 }, {} }, wall, Motion<vec3>{}, 1.0f / 60);
    CHECK(hit.has_value());
    if (hit) { CHECK_NEAR(hit->time, 9.04 / 900, 2e-6); CHECK_NEAR(hit->n.x, 1, 1e-5); CHECK_NEAR(hit->p.x, 9.05, 2e-3); }

    // A bar that only turns: its tip, 2 m from the middle, comes down on a small ball after a sixth of a turn.
    Segment<vec2> bar{ { -2, 0 }, { 2, 0 } };
    float a = 1.0471976f;
    Circle ball{ vec2(std::cos(a), std::sin(a)) * 1.9f, 0.05f };
    auto turn = firstTouch(bar, Motion<vec2>{ {}, 2 }, ball, Motion<vec2>{}, 5, 1e-4f);
    CHECK(turn.has_value());
    if (turn) CHECK_NEAR(turn->time, (a - std::asin(0.05 / 1.9)) / 2, 1e-4);

    CHECK(!firstTouch(bar, Motion<vec2>{ { 0, -1 }, 0 }, ball, Motion<vec2>{}, 100));      // moving away
    auto start = firstTouch(wall, Motion<vec3>{}, Box3{ { 9, 0, 0 }, vec3(0.5f) }, Motion<vec3>{}, 1);
    CHECK(start && start->time == 0.0f && std::abs(glm::length(start->n) - 1) < 1e-4f);    // they overlap already
}
