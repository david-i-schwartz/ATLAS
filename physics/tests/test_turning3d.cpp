#include "atlas/physics/body3d.h"
#include "atlas/test.h"
#include "random.h"
using namespace atlas::physics;
using glm::vec3;
using glm::quat;

namespace {
Body3 box(float mass, vec3 half, vec3 spin) {
    Body3 b;
    b.invMass = 1 / mass;
    b.invMoments = 1.0f / boxMoments(mass, half);
    b.w = spin;
    return b;
}
float energy(const Body3& b) { return 0.5f * glm::dot(b.w, angularMomentum(b)); }

// A second method: Euler's equations for the spin in the body's own axes, in doubles, with RK4 and tiny steps.
glm::dquat trueTurn(glm::dvec3 I, glm::dvec3 w, double seconds) {
    struct State { glm::dquat q; glm::dvec3 w; };
    auto rate = [&](State s) { return State{ s.q * glm::dquat(0, s.w.x, s.w.y, s.w.z) * 0.5, -glm::cross(s.w, I * s.w) / I }; };
    auto add = [](State s, State d, double h) { return State{ s.q + d.q * h, s.w + d.w * h }; };
    State s{ glm::dquat(1, 0, 0, 0), w };
    int n = int(seconds * 5000 + 0.5);
    double h = seconds / n;
    for (int i = 0; i < n; ++i) {
        State a = rate(s), b = rate(add(s, a, h / 2)), c = rate(add(s, b, h / 2)), d = rate(add(s, c, h));
        s = add(add(add(add(s, a, h / 6), b, h / 3), c, h / 3), d, h / 6);
    }
    return glm::normalize(s.q);
}
double angleBetween(glm::dquat a, glm::dquat b) { return 2 * std::acos(std::min(1.0, std::abs(glm::dot(a, b)))); }
} // namespace

TEST_CASE(moments_of_a_box) {
    vec3 I = boxMoments(12, { 0.5f, 1, 1.5f });         // sides 1, 2, and 3, so I = 4 + 9, 1 + 9, 1 + 4
    CHECK_NEAR(glm::length(I - vec3(13, 10, 5)), 0.0, 1e-5);
}

TEST_CASE(turning_agrees_with_eulers_equations) {
    Random r;
    for (int i = 0; i < 40; ++i) {
        vec3 half(r(0.15f, 1), r(0.15f, 1), r(0.15f, 1)), spin(r(-4, 4), r(-4, 4), r(-4, 4));
        float mass = r(1, 20);
        glm::dquat want = trueTurn(boxMoments(mass, half), spin, 1);
        double error[2];
        for (int fine = 0; fine < 2; ++fine) {
            Body3 b = box(mass, half, spin);
            int n = fine ? 240 : 120;
            for (int k = 0; k < n; ++k) turn(b, 1.0f / n);
            error[fine] = angleBetween(glm::dquat(b.q), want);
        }
        CHECK(error[0] < 0.03 && error[1] < 0.01);
        CHECK(error[0] < 2e-3 || error[0] / error[1] > 3);      // half the step, about a quarter of the error
    }
}

TEST_CASE(turning_keeps_angular_momentum_and_nearly_keeps_energy) {
    Body3 b = box(2, { 0.1f, 0.5f, 1 }, { 0.1f, 5, 0.1f });
    vec3 L = angularMomentum(b);
    float E = energy(b);
    for (int i = 0; i < 6000; ++i) turn(b, 1.0f / 120);         // 50 seconds
    CHECK(glm::length(angularMomentum(b) - L) < 0.01f * glm::length(L));
    CHECK_NEAR(energy(b) / E, 1.0, 0.02);
    CHECK_NEAR(glm::length(b.q), 1.0, 1e-5);
}

TEST_CASE(only_the_middle_axis_flips_over) {
    vec3 half(0.1f, 0.5f, 1);                                   // the moments are largest about x, middle about y, and smallest about z
    for (int axis = 0; axis < 3; ++axis) {
        vec3 spin(0.01f);
        spin[axis] = 5;
        Body3 b = box(2, half, spin);
        float least = 1;
        for (int i = 0; i < 120 * 10; ++i) {
            turn(b, 1.0f / 120);
            vec3 own = glm::transpose(glm::mat3_cast(b.q)) * b.w;
            least = std::min(least, own[axis] / glm::length(own));
        }
        if (axis == 1) CHECK(least < -0.9f);
        else CHECK(least > 0.99f);
    }
}

TEST_CASE(a_platform_turns_at_the_spin_it_is_given) {
    Body3 b;
    b.w = { 0, 0, 1 };
    for (int i = 0; i < 120; ++i) turn(b, 1.0f / 120);
    CHECK(b.w == vec3(0, 0, 1));
    CHECK_NEAR(2 * std::acos(b.q.w), 1.0, 1e-3);
}
