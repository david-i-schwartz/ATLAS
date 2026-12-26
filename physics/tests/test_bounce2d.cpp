#include "atlas/physics/bounce2d.h"
#include "atlas/test.h"
#include "random.h"
using namespace atlas::physics;
using glm::vec2;

TEST_CASE(momentum_is_kept_and_restitution_sets_the_parting_speed) {
    Random r;
    int hits = 0;
    for (int i = 0; i < 5000; ++i) {
        float ma = r(0.5f, 20), mb = r(0.5f, 20), e = r(0, 1);
        Mover a{ {}, { r(-9, 9), r(-9, 9) }, 1 / ma }, b{ {}, { r(-9, 9), r(-9, 9) }, 1 / mb };
        float t = r(0, 6.28f);
        vec2 n(std::cos(t), std::sin(t));
        vec2 before = ma * a.v + mb * b.v;
        float energy = ma * glm::dot(a.v, a.v) + mb * glm::dot(b.v, b.v);
        float vn = glm::dot(b.v - a.v, n);
        float j = bounce(a, b, n, e);
        float after = glm::dot(b.v - a.v, n);
        if (vn >= 0) { CHECK(j == 0.0f && after == vn); continue; }
        ++hits;
        CHECK_NEAR(after, -e * vn, 1e-4);
        CHECK_NEAR(glm::length(ma * a.v + mb * b.v - before), 0.0, 1e-3);
        CHECK(ma * glm::dot(a.v, a.v) + mb * glm::dot(b.v, b.v) <= energy * 1.0001f);
    }
    CHECK(hits > 1000);
}

TEST_CASE(equal_masses_swap_and_a_wall_stays_put) {
    Mover a{ { 0, 0 }, { 3, 0 }, 1 }, b{ { 1, 0 }, { -1, 0 }, 1 };
    bounce(a, b, { 1, 0 }, 1);
    CHECK(a.v == vec2(-1, 0) && b.v == vec2(3, 0));

    Mover ball{ { 0, 0 }, { 4, 2 }, 0.5f }, wall{ { 1, 0 }, { 0, 0 }, 0 };
    pushApart(ball, wall, { { 1, 0 }, 0.25f });
    bounce(ball, wall, { 1, 0 }, 0.5f);
    CHECK(ball.x == vec2(-0.25f, 0) && ball.v == vec2(-2, 2));
    CHECK(wall.x == vec2(1, 0) && wall.v == vec2(0, 0));

    Mover w2 = wall;
    pushApart(wall, w2, { { 1, 0 }, 1 });              // two walls: nothing to do, and no 0 / 0
    CHECK(bounce(wall, w2, { 1, 0 }, 1) == 0.0f && wall.x == vec2(1, 0));
}

// Two circles on one center used to stay stuck together in IGME 309 example 21.
TEST_CASE(circles_with_one_center_come_apart) {
    Mover a{ { 2, 2 }, {}, 1 }, b{ { 2, 2 }, {}, 0.25f };
    std::optional<Hit> h = overlap(Circle{ a.x, 1 }, Circle{ b.x, 1 });
    CHECK(h);
    if (!h) return;
    pushApart(a, b, *h);
    CHECK_NEAR(glm::length(b.x - a.x), 2.0, 1e-5);
    CHECK_NEAR(glm::length(a.x - vec2(2, 2)), 1.6, 1e-5);      // the lighter one moves farther
}
