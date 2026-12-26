#include "atlas/physics/world2d.h"
#include "atlas/physics/world3d.h"
#include "atlas/test.h"
#include "random.h"
using namespace atlas::physics;
using glm::vec3;

namespace {
const float g = 9.81f;
float drift(const World3& w, const Joint3& j) {
    const Solid3 &a = w.solids[j.a], &b = w.solids[j.b];
    return glm::length(a.x + a.q * j.atA - b.x - b.q * j.atB);
}
} // namespace

// A weight on a rod can go around in a level circle: spin^2 = g / (L cos(angle)).
TEST_CASE(conical_pendulum) {
    World3 w;
    float L = 1.2f, angle = 0.6f, spin = std::sqrt(g / (L * std::cos(angle)));
    vec3 at(L * std::sin(angle), -L * std::cos(angle), 0);
    w.solids = { makePin3(vec3(0)), makeBox3(at, vec3(0.05f), 1) };
    w.solids[1].v = { 0, 0, spin * at.x };
    w.addRod(0, 1, vec3(0), at);
    int steps = 2000;
    float lap = 6.2831853f / spin, highest = -9, lowest = 9;
    for (int i = 0; i < steps; ++i) {
        w.step(lap / steps);
        highest = std::max(highest, w.solids[1].x.y);
        lowest = std::min(lowest, w.solids[1].x.y);
    }
    CHECK(highest - lowest < 0.01f);
    CHECK(glm::length(w.solids[1].x - at) < 0.02f);
}

// A box on a hinge, swinging in a plane, must move as it does in 2D. The hinge starts off tilted in the world, and
// the box is turned, so the axes are not simple ones.
TEST_CASE(hinge_in_3d_matches_2d) {
    World flat;
    flat.solids = { makePin({ 0, 0 }), makeBox({ 0.5f, 0 }, { 0.5f, 0.1f }, 2) };
    flat.addHinge(0, 1, { 0, 0 });

    glm::quat tilt = glm::angleAxis(0.7f, glm::normalize(vec3(1, 2, 0.5f)));
    World3 w;
    w.gravity = tilt * vec3(0, -g, 0);
    w.solids = { makePin3(vec3(0)), makeBox3(tilt * vec3(0.5f, 0, 0), { 0.5f, 0.1f, 0.3f }, 2, tilt) };
    w.addHinge(0, 1, vec3(0), tilt * vec3(0, 0, 1));
    float worst = 0;
    for (int i = 0; i < 1000; ++i) {
        flat.step(0.001f);
        w.step(0.001f);
        worst = std::max(worst, glm::length(glm::conjugate(tilt) * w.solids[1].x - vec3(flat.solids[1].x, 0)));
    }
    CHECK(worst < 0.005f);
    CHECK(std::abs(flat.solids[1].angle) > 1);      // and it did swing
}

// A long box thrown sideways on a hinge would tumble. The hinge must keep it turning about one line.
TEST_CASE(hinge_keeps_its_axis) {
    World3 w;
    w.solids = { makePin3(vec3(0)), makeBox3({ 0.6f, 0.2f, 0.3f }, { 0.5f, 0.1f, 0.2f }, 1) };
    w.solids[1].w = { 2, 5, -3 };
    w.addHinge(0, 1, vec3(0), { 0, 1, 0 });
    for (int i = 0; i < 1200; ++i) {
        w.step(1.0f / 240);
        if (i < 60) continue;                       // the wild start takes a moment to settle
        CHECK(drift(w, w.joints[0]) < 0.005f);
        CHECK((w.solids[1].q * vec3(0, 1, 0)).y > 0.9999f);
    }
    CHECK(std::abs(w.solids[1].w.y) > 0.5f);        // it still turns
}

TEST_CASE(hinge_motor_and_limits_in_3d) {
    World3 w;
    w.gravity = vec3(0);
    w.solids = { makePin3(vec3(0)), makeBox3(vec3(0), vec3(0.5f), 3) };     // a cube with I = 0.5
    CHECK_NEAR(1 / w.solids[1].invMoments.x, 0.5, 1e-5);
    Joint3& j = w.addHinge(0, 1, vec3(0), { 1, 0, 0 });
    j.motorSpeed = 5;
    j.motorTorque = 3;
    for (int i = 0; i < 60; ++i) w.step(1.0f / 120);
    CHECK_NEAR(w.solids[1].w.x, 3, 1e-2);
    for (int i = 0; i < 60; ++i) w.step(1.0f / 120);
    CHECK_NEAR(w.solids[1].w.x, 5, 1e-2);

    World3 f;                                                               // a flap that falls to its limit
    f.solids = { makePin3(vec3(0)), makeBox3({ 0.5f, 0, 0 }, { 0.5f, 0.05f, 0.2f }, 2) };
    f.addHinge(0, 1, vec3(0), { 0, 0, 1 }).least = -0.8f;
    for (int i = 0; i < 480; ++i) f.step(1.0f / 240);
    CHECK_NEAR(f.solids[1].x.y, -0.5 * std::sin(0.8), 5e-3);
    CHECK_NEAR(f.joints[0].stop.total() * 240, 2 * g * 0.5 * std::cos(0.8), 0.05);
}

TEST_CASE(ball_joints) {
    // A chain thrown in space keeps its momentum, and holds together.
    Random r;
    World3 w;
    w.gravity = vec3(0);
    w.passes = 30;
    for (int i = 0; i < 5; ++i) {
        w.solids.push_back(makeBox3({ 0.4f * i, 0, 0 }, { 0.2f, 0.05f, 0.08f }, 1));
        w.solids[i].v = { r(-1, 1), r(-1, 1), r(-1, 1) };
        w.solids[i].w = { r(-2, 2), r(-2, 2), r(-2, 2) };
        if (i) w.addBall(i - 1, i, { 0.4f * i - 0.2f, 0, 0 });
    }
    auto sums = [&] {
        std::pair<vec3, vec3> s{ vec3(0), vec3(0) };
        for (const Solid3& b : w.solids) { s.first += b.v / b.invMass; s.second += glm::cross(b.x, b.v) / b.invMass + angularMomentum(b); }
        return s;
    };
    auto before = sums();
    float worst = 0;
    for (int i = 0; i < 960; ++i) {
        w.step(1.0f / 480);
        for (const Joint3& j : w.joints) worst = std::max(worst, drift(w, j));
    }
    auto after = sums();
    CHECK(worst < 0.005f);
    CHECK(glm::length(after.first - before.first) < 1e-3f);
    CHECK(glm::length(after.second - before.second) < 0.03f);

    // The same chain, hung up, comes to rest, and each ball holds up what is below it.
    w.gravity = { 0, -g, 0 };
    w.solids.push_back(makePin3(w.solids[0].x));
    w.addBall(5, 0, w.solids[0].x);
    for (int i = 0; i < 4000; ++i) {
        w.step(1.0f / 240);
        for (Solid3& s : w.solids) { s.v *= 0.98f; s.w *= 0.98f; }
    }
    for (int i = 0; i < 4; ++i) CHECK_NEAR(w.joints[i].push.y * 240, (4 - i) * g, 0.1);
    CHECK_NEAR(w.joints[4].push.y * 240, 5 * g, 0.1);
}

TEST_CASE(cord_in_3d) {
    World3 w;
    w.solids = { makePin3(vec3(0)), makeBox3({ 0.2f, -0.2f, 0.1f }, vec3(0.05f), 1) };
    w.addCord(0, 1, vec3(0), w.solids[1].x, 1);
    float longest = 0;
    for (int i = 0; i < 1200; ++i) { w.step(1.0f / 300); longest = std::max(longest, glm::length(w.solids[1].x)); }
    CHECK_NEAR(longest, 1, 5e-3);
}
