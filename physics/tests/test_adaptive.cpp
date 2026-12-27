#include "atlas/physics/adaptive.h"
#include "atlas/physics/steps.h"
#include "atlas/test.h"
#include <limits>
using namespace atlas::physics;
using glm::vec2;
using glm::vec3;

namespace {
// A long, thin orbit around a star at the origin, with G M = 1 and half its length 1. One lap takes 2 pi. It starts far out.
const float thin = 0.9f, lap = 6.28318531f;
struct Orbit { vec2 x{ 1 + thin, 0 }, v{ 0, std::sqrt((1 - thin) / (1 + thin)) }; };
vec2 star(vec2 x) { float r = glm::length(x); return -x / (r * r * r); }
} // namespace

TEST_CASE(adaptive_steps_close_an_orbit) {
    int calls = 0;
    auto pull = [&](vec2 x) { ++calls; return star(x); };
    Orbit a;
    Adaptive how;
    how.allowed = 1e-5f;
    stepAdaptive(a.x, a.v, lap, pull, how);
    float off = glm::length(a.x - Orbit{}.x);
    int used = calls;
    Orbit b;                                                // RK4 with a fixed step, and as much work
    int n = used / 4;
    for (int i = 0; i < n; ++i) stepRK4(b.x, b.v, lap / float(n), star);
    float offFixed = glm::length(b.x - Orbit{}.x);
    std::printf("       off by %.4f with %d steps and %d retries, and by %.4f with fixed steps\n", off, how.steps, how.retries, offFixed);
    CHECK(how.close);
    CHECK(off < 0.01f);
    CHECK(offFixed > 10 * off);
}

TEST_CASE(adaptive_steps_are_short_near_the_star) {
    Orbit a;
    Adaptive how;
    float shortestStep = 9, longestStep = 0, rAtShortest = 0, rAtLongest = 0;
    for (int i = 0; i < 200; ++i) {
        stepAdaptive(a.x, a.v, lap / 200, star, how);
        float r = glm::length(a.x);
        if (how.next < shortestStep) { shortestStep = how.next; rAtShortest = r; }
        if (how.next > longestStep) { longestStep = how.next; rAtLongest = r; }
    }
    CHECK(longestStep > 20 * shortestStep);
    CHECK(rAtShortest < 0.3f && rAtLongest > 1.0f);
}

// A tighter `allowed` must give a better answer. Each step keeps its error below it, and the error is of third order, so
// 1000 times tighter means about 10 times as many steps.
TEST_CASE(adaptive_error_follows_what_is_allowed) {
    float offs[3];
    int steps[3], k = 0;
    for (float allowed : { 1e-2f, 1e-3f, 1e-5f }) {
        vec2 x(1, 0), v(0);
        Adaptive how;
        how.allowed = allowed;
        stepAdaptive(x, v, 6, [](vec2 p) { return -p; }, how);      // the answer is cos t
        offs[k] = std::abs(x.x - std::cos(6.0f));
        steps[k++] = how.steps;
        CHECK(how.close);
        CHECK(offs[k - 1] < 10 * allowed);
    }
    CHECK(offs[1] < offs[0] && offs[2] < offs[1]);
    CHECK(steps[2] > 6 * steps[0] && steps[2] < 16 * steps[0]);
}

// A steady pull is exact at any length, so one step will do, and the time must add up to dt.
TEST_CASE(adaptive_fall_is_exact) {
    vec3 x(0), v(3, 0, -1), g(0, -9.81f, 0);
    Adaptive how;
    for (int i = 0; i < 60; ++i) stepAdaptive(x, v, 1.0f / 60, [&](vec3) { return g; }, how);
    CHECK_NEAR(x.y, -0.5 * 9.81, 1e-4);
    CHECK_NEAR(x.x, 3, 1e-4);
    CHECK_NEAR(v.y, -9.81, 1e-4);
    CHECK(how.steps == 1 && how.retries == 0);
    CHECK(how.next >= 1.0f / 60);
}

// What can't be done must still end, and say so.
TEST_CASE(adaptive_gives_up_politely) {
    for (int kind = 0; kind < 3; ++kind) {
        vec2 x(1, 0), v(0);
        Adaptive how;
        how.mostSteps = 500;
        int calls = 0;
        stepAdaptive(x, v, 2, [&](vec2 p) -> vec2 {
            ++calls;
            if (kind == 0) return star(p);                                          // straight into the star
            if (kind == 1) return vec2(std::numeric_limits<float>::quiet_NaN());
            return -p * 1e12f;                                                      // much too stiff
        }, how);
        CHECK(!how.close);
        CHECK(how.steps <= 1000 && calls < 10000);
    }
}
