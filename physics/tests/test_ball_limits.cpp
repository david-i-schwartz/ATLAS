// Limits on how far a ball joint bends and twists.
#include "atlas/physics/world3d.h"
#include "atlas/test.h"
#include "random.h"
using namespace atlas::physics;
using glm::vec3;
using glm::quat;

namespace {
const float g = 9.81f;
vec3 someWay(Random& r) { return glm::normalize(vec3(r(-1, 1), r(-1, 1), r(-1, 1)) + vec3(0.001f, 0, 0)); }
float bendOf(const World3& w, const Joint3& j) {
    vec3 a = w.solids[j.a].q * j.axisA, b = w.solids[j.b].q * j.axisB;
    return std::atan2(glm::length(glm::cross(a, b)), glm::dot(a, b));
}
float twistNow(const World3& w, const Joint3& j) {
    quat A = w.solids[j.a].q, B = w.solids[j.b].q;
    return detail::twistOf(A * j.axisA, B * j.axisB, A * j.sideA, B * j.sideB).angle;
}
} // namespace

TEST_CASE(the_twist_and_its_rate_are_right) {
    Random r;
    for (int i = 0; i < 2000; ++i) {
        vec3 a = someWay(r), side = glm::normalize(glm::cross(a, someWay(r)));
        float turned = r(-3, 3), bent = r(0, 2.5f);
        vec3 about = glm::normalize(glm::cross(a, someWay(r)));
        // Twist first, and then bend about a line that is square to a.
        quat q = glm::angleAxis(bent, about) * glm::angleAxis(turned, a);
        detail::TwistOf t = detail::twistOf(a, q * a, side, q * side);
        CHECK_NEAR(t.angle, turned, 2e-3);

        // Spin a and b a little, and see how much the angle changes.
        vec3 wa = someWay(r) * 0.01f, wb = someWay(r) * 0.01f;
        auto spun = [&](float s) {
            quat A = glm::angleAxis(s * 0.01f, glm::normalize(wa)), B = glm::angleAxis(s * 0.01f, glm::normalize(wb)) * q;
            return detail::twistOf(A * a, B * a, A * side, B * side).angle;
        };
        CHECK_NEAR((spun(1) - spun(-1)) / 2, glm::dot(wb - wa, t.rate), 1e-4 + 1e-3 * glm::length(t.rate));
    }
}

TEST_CASE(an_arm_falls_to_its_limit_and_hangs_there) {
    World3 w;
    w.solids = { makePin3(vec3(0)), makeCapsule3({ 0.1f, 0, 0 }, { 0.9f, 0, 0 }, 0.1f, 2) };
    w.addBall(0, 1, vec3(0), { 1, 0, 0 }, 0.8f);
    for (int i = 0; i < 480; ++i) w.step(1.0f / 240);
    CHECK_NEAR(bendOf(w, w.joints[0]), 0.8, 5e-3);
    CHECK_NEAR(w.solids[1].x.y, -0.5 * std::sin(0.8), 5e-3);
    CHECK_NEAR(w.joints[0].stopBend.total() * 240, -2 * g * 0.5 * std::cos(0.8), 0.05);     // it holds the arm's weight up

    // Inside its limits, a joint does nothing: this arm swings just as one with no limits does.
    World3 with, without;
    with.solids = without.solids = { makePin3(vec3(0)), makeCapsule3({ 0.1f, 0, 0 }, { 0.9f, 0, 0 }, 0.1f, 2) };
    with.solids[1].w = without.solids[1].w = { 0.5f, 1, 0 };
    with.addBall(0, 1, vec3(0), { 1, 0, 0 }, 3.1f, 3);
    without.addBall(0, 1, vec3(0));
    for (int i = 0; i < 120; ++i) { with.step(1.0f / 240); without.step(1.0f / 240); }
    CHECK(glm::length(with.solids[1].x - without.solids[1].x) < 1e-5f);
}

TEST_CASE(a_twist_stops_at_its_limit) {
    for (float way : { -1.0f, 1.0f }) {
        World3 w;
        w.gravity = vec3(0);
        w.solids = { makePin3(vec3(0)), makeBox3({ 0, 0.5f, 0 }, { 0.2f, 0.5f, 0.1f }, 2) };
        w.addBall(0, 1, vec3(0), { 0, 1, 0 }, 1.5f, 0.6f);
        w.solids[1].w = { 0, 4 * way, 0 };
        float most = 0;
        for (int i = 0; i < 240; ++i) { w.step(1.0f / 240); most = std::max(most, std::abs(twistNow(w, w.joints[0]))); }
        CHECK_NEAR(most, 0.6, 5e-3);
        CHECK_NEAR(twistNow(w, w.joints[0]), 0.6 * way, 5e-3);
        CHECK(glm::length(w.solids[1].w) < 1e-3f);
    }
}

// A body with a head, two arms, and two legs, thrown in space and then dropped on a floor.
TEST_CASE(a_ragdoll_keeps_to_its_limits) {
    Random r;
    for (int go = 0; go < 6; ++go) {
        World3 w;
        w.gravity = vec3(0);
        w.passes = 30;
        w.solids.push_back(makeBox3({ 0, 5, 0 }, { 0.2f, 0.3f, 0.12f }, 30));
        auto limb = [&](vec3 from, vec3 to, float radius, float mass, float bend, float twist) {
            vec3 d = glm::normalize(to - from);
            w.solids.push_back(makeCapsule3(from + d * radius, to - d * radius, radius, mass));
            w.addBall(0, int(w.solids.size()) - 1, from, d, bend, twist);
        };
        limb({ 0, 5.3f, 0 }, { 0, 5.62f, 0 }, 0.1f, 5, 0.6f, 1.0f);
        for (float s : { -1.0f, 1.0f }) {
            limb({ s * 0.2f, 5.22f, 0 }, { s * 0.8f, 5.22f, 0 }, 0.05f, 4, 1.4f, 0.8f);
            limb({ s * 0.1f, 4.7f, 0 }, { s * 0.1f, 3.9f, 0 }, 0.08f, 9, 1.0f, 0.4f);
        }
        for (Solid3& s : w.solids) { s.v = someWay(r); s.w = someWay(r) * 6.0f; }
        auto sums = [&] {
            std::pair<vec3, vec3> s{ vec3(0), vec3(0) };
            for (const Solid3& b : w.solids) { s.first += b.v / b.invMass; s.second += glm::cross(b.x - vec3(0, 5, 0), b.v) / b.invMass + angularMomentum(b); }
            return s;
        };
        float past = 0;
        auto look = [&] {
            for (const Joint3& j : w.joints) past = std::max(past, std::max(bendOf(w, j) - j.bend, std::abs(twistNow(w, j)) - j.most));
        };
        auto before = sums();
        for (int i = 0; i < 480; ++i) { w.step(1.0f / 240); look(); }
        auto after = sums();
        CHECK(glm::length(after.first - before.first) < 0.01f);
        CHECK(glm::length(after.second - before.second) < 0.03f * (1 + glm::length(before.second)));
        CHECK(past < 0.06f);

        w.gravity = { 0, -g, 0 };
        w.solids.push_back(makeBox3(w.solids[0].x - vec3(0, 3, 0), { 30, 1, 30 }, 0));
        for (Solid3& s : w.solids) { s.v = vec3(0); s.w *= 0.2f; }
        past = 0;
        for (int i = 0; i < 1200; ++i) {
            w.step(1.0f / 240);
            look();
            for (Solid3& s : w.solids) { s.v *= 0.998f; s.w *= 0.998f; }
        }
        CHECK(past < 0.15f);
        for (std::size_t k = 0; k + 1 < w.solids.size(); ++k) {     // it lies on the floor. A limb may still swing a little
            CHECK(bounds(w.solids[k]).lo.y > bounds(w.solids.back()).hi.y - 0.03f);
            CHECK(glm::length(w.solids[k].v) < 1.0f);
        }
    }
}
