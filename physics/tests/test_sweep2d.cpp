#include "atlas/physics/overlap2d.h"
#include "atlas/physics/sweep2d.h"
#include "atlas/test.h"
#include "random.h"
using namespace atlas::physics;
using glm::vec2;

// A second method: move the box along its path in 500 small steps, and look at each one.
TEST_CASE(sweep_agrees_with_small_steps) {
    Random r;
    int hits = 0, misses = 0;
    for (int i = 0; i < 800; ++i) {
        Box box{ { r(-4, 4), r(-4, 4) }, { r(0.1f, 0.6f), r(0.1f, 0.6f) } }, wall{ { 0, 0 }, { r(0.1f, 2), r(0.1f, 2) } };
        vec2 v(r(-8, 8), r(-8, 8));
        if (i % 10 == 0) v.x = 0;
        if (i % 10 == 1) v.y = 0;
        if (overlap(box, wall)) { CHECK(!sweep(box, v, wall, 1)); continue; }
        std::optional<SweepHit> h = sweep(box, v, wall, 1);
        float first = -1;
        for (int k = 0; k <= 500 && first < 0; ++k) {
            Box now = box;
            now.c += v * (k / 500.0f);
            if (overlap(now, wall)) first = k / 500.0f;
        }
        if (first < 0) {                                        // the small steps may miss a clipped corner, but only by a hair
            ++misses;
            if (h) { Box in = box; in.c += v * (h->time + 1e-3f); std::optional<Hit> d = overlap(in, wall); CHECK(!d || d->depth < 0.05f); }
            continue;
        }
        CHECK(h);
        if (!h) continue;
        ++hits;
        CHECK_NEAR(h->time, first, 3e-3);
        Box at = box;
        at.c += v * h->time;
        vec2 gap = glm::abs(at.c) - at.half - wall.half;        // at that moment the side named by n just touches
        CHECK_NEAR(h->n.x != 0 ? gap.x : gap.y, 0.0, 1e-4);
        CHECK(glm::dot(h->n, v) > 0 && glm::dot(h->n, wall.c - at.c) > 0);
    }
    CHECK(hits > 80 && misses > 150);
}

TEST_CASE(sweep_known_answers) {
    Box bullet{ { 0, 0 }, { 0.1f, 0.1f } }, wall{ { 5, 0 }, { 0.05f, 2 } };
    std::optional<SweepHit> h = sweep(bullet, { 600, 0 }, wall, 1.0f / 60);     // it moves 10 m in this step, right past the wall
    CHECK(h && h->n == vec2(1, 0));
    if (h) CHECK_NEAR(h->time * 600, 4.85, 1e-4);
    Box end = bullet;
    end.c.x = 10;
    CHECK(!overlap(bullet, wall) && !overlap(end, wall));                       // a test at each end of the step sees nothing
    CHECK(!sweep(bullet, { 200, 0 }, wall, 1.0f / 60));                         // too slow to get there in this step
    CHECK(!sweep(bullet, { -600, 0 }, wall, 1.0f / 60));                        // going away
    CHECK(!sweep(bullet, { 0, 0 }, wall, 1));

    Box ground{ { 0, -1 }, { 9, 1 } }, crate{ { 0, 0.5f }, { 0.5f, 0.5f } };    // it rests on the ground, exactly
    CHECK(!sweep(crate, { 3, 0 }, ground, 1));                                  // sliding along is not a hit
    h = sweep(crate, { 0, -3 }, ground, 1);
    CHECK(h && h->time == 0 && h->n == vec2(0, -1));                            // pushing into it is one, right away
    CHECK(!sweep(crate, { 0, 3 }, ground, 1));
}
