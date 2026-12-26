#include "atlas/physics/steps.h"
#include "atlas/test.h"
using namespace atlas::physics;
using glm::vec2;
using glm::vec3;

namespace {
const char* names[] = { "Euler", "semi-implicit Euler", "midpoint", "Verlet", "RK4" };
template <class V, class A> void step(int how, V& x, V& v, float dt, A accel) {
    switch (how) {
    case 0: stepEuler(x, v, dt, accel); break;
    case 1: stepSemiImplicitEuler(x, v, dt, accel); break;
    case 2: stepMidpoint(x, v, dt, accel); break;
    case 3: stepVerlet(x, v, dt, accel); break;
    default: stepRK4(x, v, dt, accel); break;
    }
}
vec2 spring(vec2 x) { return -x; }     // x'' = -x, so from (1, 0) at rest the answer is cos t

// how far off the spring is after one second
float springError(int how, int steps) {
    vec2 x(1.0f, 0.0f), v(0.0f);
    for (int i = 0; i < steps; ++i) step(how, x, v, 1.0f / float(steps), spring);
    return glm::length(x - vec2(std::cos(1.0f), 0.0f));
}
} // namespace

// Halving the step should divide the error by 2 (first order), 4 (second), or 16 (fourth).
TEST_CASE(each_rule_has_its_order_of_accuracy) {
    const float expected[] = { 2.0f, 2.0f, 4.0f, 4.0f, 16.0f };
    for (int how = 0; how < 5; ++how) {
        int n = how == 4 ? 3 : 20;     // few steps for RK4, or rounding hides its error
        float ratio = springError(how, n) / springError(how, 2 * n);
        std::printf("       %s: %.2f\n", names[how], ratio);
        CHECK(ratio > 0.8f * expected[how] && ratio < 1.25f * expected[how]);
    }
}

// With a steady pull, the second-order rules and RK4 are exact, even when the step keeps changing.
TEST_CASE(a_fall_is_exact_with_uneven_steps) {
    for (int how = 2; how < 5; ++how) {
        vec3 x(0.0f), v(3.0f, 0.0f, -1.0f), g(0.0f, -9.81f, 0.0f);
        double t = 0;
        for (int i = 0; i < 120; ++i) {
            float dt = i % 2 ? 1.0f / 30.0f : 1.0f / 120.0f;
            step(how, x, v, dt, [g](vec3) { return g; });
            t += dt;
        }
        CHECK_NEAR(x.x, 3.0 * t, 1e-3);
        CHECK_NEAR(x.y, -0.5 * 9.81 * t * t, 1e-3);
        CHECK_NEAR(x.z, -t, 1e-3);
        CHECK_NEAR(v.y, -9.81 * t, 1e-3);
    }
}

TEST_CASE(euler_gains_energy_and_semi_implicit_euler_does_not) {
    float energy[2];
    for (int how = 0; how < 2; ++how) {
        vec2 x(1.0f, 0.0f), v(0.0f);
        for (int i = 0; i < 6000; ++i) step(how, x, v, 0.01f, spring);
        energy[how] = 0.5f * (glm::dot(v, v) + glm::dot(x, x));       // starts at 0.5
    }
    CHECK(energy[0] > 0.8f);
    CHECK_NEAR(energy[1], 0.5, 0.01);
}
