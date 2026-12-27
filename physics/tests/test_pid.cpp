#include "atlas/physics/body3d.h"
#include "atlas/physics/pid.h"
#include "atlas/test.h"
using namespace atlas::physics;
using glm::vec3;

// Both sets of strengths have exact answers, from the equations m x'' = push and m x'' = push + load.
TEST_CASE(pid_follows_its_exact_answer) {
    const float m = 2.5f, k = 4.0f, dt = 1.0f / 4000, load = -7.0f;
    Pid<float> plain = springDamper<float>(m, k), full = springDamperAndSum<float>(m, k);
    double x = 0, v = 0, y = 0, u = 0, worst = 0, worstFull = 0;
    for (int n = 1; n <= 12000; ++n) {
        v += plain.push(float(1 - x), float(v), dt) / m * dt;
        x += v * dt;
        u += (full.push(float(1 - y), float(u), dt) + load) / m * dt;
        y += u * dt;
        double t = n * double(dt), fade = std::exp(-k * t);
        worst = std::max(worst, std::abs(1 - x - (1 + k * t) * fade));
        worstFull = std::max(worstFull, std::abs(1 - y - (1 + k * t + (-k * k - load / (2 * m)) * t * t) * fade));
    }
    CHECK(worst < 2e-3);
    CHECK(worstFull < 4e-3);
    CHECK_NEAR(x, 1, 1e-3);
    CHECK_NEAR(y, 1, 1e-3);                                 // the load does not hold it away
}

// With only P and D, a weight pulls it down by weight / p. I takes that away.
TEST_CASE(pid_needs_the_i_part_to_carry_a_weight) {
    const float m = 3, g = 9.81f, dt = 1.0f / 60;
    for (bool withI : { false, true }) {
        Pid<vec3> pid = withI ? springDamperAndSum<vec3>(m, 5) : springDamper<vec3>(m, 5);
        vec3 x(0), v(0), target(1, 2, -1);
        for (int n = 0; n < 600; ++n) {
            v += (pid.push(target - x, v, dt) / m - vec3(0, g, 0)) * dt;
            x += v * dt;
        }
        CHECK(glm::length(x - target + vec3(0, withI ? 0 : m * g / pid.p, 0)) < 1e-3f);
    }
}

// A weak motor needs a long time to get there. I must not add up all the while, or it flies far past the target.
TEST_CASE(pid_does_not_wind_up_at_its_limit) {
    const float dt = 1.0f / 120;
    float past[2];
    for (int careless = 0; careless < 2; ++careless) {
        Pid<float> pid = springDamperAndSum<float>(1, 0.8f);
        pid.strongest = 2;
        float x = 0, v = 0, highest = 0;
        for (int n = 0; n < 6000; ++n) {
            float before = pid.sum, force = pid.push(10 - x, v, dt);
            CHECK(std::abs(force) <= 2.0001f);
            if (careless) pid.sum = before + (10 - x) * dt;
            v += force * dt;
            x += v * dt;
            highest = std::max(highest, x);
        }
        past[careless] = highest - 10;
        if (!careless) CHECK_NEAR(x, 10, 1e-2);
    }
    std::printf("       past the target by %.2f m, and by %.2f m if it winds up\n", past[0], past[1]);
    CHECK(past[0] < 0.5f * past[1]);
}

TEST_CASE(pid_does_not_kick_when_the_target_jumps) {
    Pid<float> pid;
    pid.d = 10;                                             // only D
    CHECK_NEAR(pid.follow(0, 5, 0.01f), 0, 0);              // the first step has no speed yet
    CHECK_NEAR(pid.follow(100, 5, 0.01f), 0, 0);            // the target jumped, and the thing did not move
    CHECK_NEAR(pid.follow(100, 5.02f, 0.01f), -20, 1e-2);   // it moves at 2, so D pushes back with 20
}

TEST_CASE(turns_go_the_short_way) {
    CHECK_NEAR(turnTo(3.0f, -3.0f), 0.28318531, 1e-5);
    CHECK_NEAR(turnTo(-3.0f, 3.0f), -0.28318531, 1e-5);
    CHECK_NEAR(turnTo(1.0f, 1.0f + 20 * 6.28318531f), 0, 1e-4);
    vec3 axis = glm::normalize(vec3(1, -2, 0.5f));
    glm::quat q = glm::angleAxis(0.8f, glm::normalize(vec3(0, 1, 1)));
    for (float angle : { 0.0f, 1e-4f, 0.5f, 3.0f, -3.0f }) {
        CHECK(glm::length(turnTo(q, glm::angleAxis(angle, axis) * q) - axis * angle) < 1e-5f);
        CHECK(glm::length(turnTo(q, -(glm::angleAxis(angle, axis) * q)) - axis * angle) < 1e-5f);
    }
    CHECK(glm::length(turnTo(q, glm::angleAxis(4.0f, axis) * q) + axis * (6.28318531f - 4.0f)) < 1e-5f);
}

// A satellite with three different moments turns itself to face a new way, and stays there.
TEST_CASE(pid_turns_a_body_in_3d) {
    Body3 b;
    b.invMoments = { 1.0f / 2, 1.0f / 3, 1.0f / 4 };
    b.w = { 1, -2, 0.5f };
    glm::quat target = glm::angleAxis(2.5f, glm::normalize(vec3(1, 1, -1)));
    Pid<vec3> pid = springDamper<vec3>(4, 3);               // the largest moment, to be on the safe side
    for (int n = 0; n < 600; ++n) {
        b.w += worldInvInertia(b) * pid.push(turnTo(b.q, target), b.w, 1.0f / 60) * (1.0f / 60);
        turn(b, 1.0f / 60);
    }
    CHECK(glm::length(turnTo(b.q, target)) < 1e-3f);
    CHECK(glm::length(b.w) < 1e-3f);
}
