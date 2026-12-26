#include "atlas/physics/steps.h"
#include "atlas/physics/world2d.h"
#include "atlas/test.h"
#include "random.h"
#include <array>
using namespace atlas::physics;
using glm::vec2;

namespace {
const float g = 9.81f;

// How far apart a hinge's two points have drifted.
float drift(const World& w, const Joint& j) {
    auto place = [](const Body& b, vec2 r) { return b.x + vec2(std::cos(b.angle) * r.x - std::sin(b.angle) * r.y, std::sin(b.angle) * r.x + std::cos(b.angle) * r.y); };
    return glm::length(place(w.solids[j.a], j.atA) - place(w.solids[j.b], j.atB));
}
double energy(const World& w) {
    double e = 0;
    for (const Solid& s : w.solids) if (s.invMass > 0) {
        e += (0.5 * glm::dot(s.v, s.v) - glm::dot(w.gravity, s.x)) / s.invMass;
        if (s.invInertia > 0) e += 0.5 * s.w * s.w / s.invInertia;
    }
    return e;
}
// The time from one crossing of angle 0 to the next but one: a full swing.
template <class Angle> float swingTime(World& w, float dt, Angle angle) {
    float t = 0, first = 0, last = angle();
    for (int crossings = 0; t < 20;) {
        w.step(dt);
        t += dt;
        float now = angle();
        if (now * last < 0) {
            float when = t - dt * now / (now - last);
            if (++crossings == 1) first = when;
            if (crossings == 3) return when - first;
        }
        last = now;
    }
    return -1;
}
// A row of boxes, end to end along x from `from`, each hinged to the next. Solid 0 of the row is number `first`.
void addChain(World& w, vec2 from, int count, vec2 half, float mass) {
    int first = int(w.solids.size());
    for (int i = 0; i < count; ++i) w.solids.push_back(makeBox(from + vec2((2 * i + 1) * half.x, 0), half, mass));
    for (int i = 1; i < count; ++i) w.addHinge(first + i - 1, first + i, from + vec2(2 * i * half.x, 0));
}
} // namespace

TEST_CASE(pendulums_keep_time) {
    // A small weight on a rod: 2 pi sqrt(L / g).
    World w;
    w.solids = { makePin({ 0, 0 }), makeCircle({ 1.5f * std::sin(0.1f), -1.5f * std::cos(0.1f) }, 0.1f, 2) };
    w.addRod(0, 1, w.solids[0].x, w.solids[1].x);
    float want = 6.2831853f * std::sqrt(1.5f / g) * (1 + 0.1f * 0.1f / 16);
    CHECK_NEAR(swingTime(w, 0.001f, [&] { return w.solids[1].x.x; }), want, 0.003 * want);

    // A box that hangs from a hinge at its top: 2 pi sqrt(I / (m g d)), where I is about the hinge.
    World b;
    vec2 half(0.1f, 0.5f);
    b.solids = { makePin({ 0, 0 }), makeBox({ 0.5f * std::sin(0.1f), -0.5f * std::cos(0.1f) }, half, 3, 0.1f) };
    b.addHinge(0, 1, { 0, 0 });
    want = 6.2831853f * std::sqrt((boxInertia(1, half) + 0.25f) / (g * 0.5f)) * (1 + 0.1f * 0.1f / 16);
    CHECK_NEAR(swingTime(b, 0.001f, [&] { return b.solids[1].angle; }), want, 0.003 * want);
}

// A double pendulum has known equations. Solve them with RK4, and compare. (Two weights on massless rods, with
// angles from straight down. Derived from Lagrange's equations, and solved for the two angular accelerations.)
TEST_CASE(double_pendulum_matches_its_equations) {
    using P = std::array<double, 4>;                                // two angles, two spins
    const double m1 = 1, m2 = 2, L1 = 1, L2 = 0.7, G = 9.81;
    auto rate = [&](const P& s) {
        double d = s[0] - s[1], M = m1 + m2, c = std::cos(d), n = std::sin(d);
        // M L1 a1 + m2 L2 c a2 = -m2 L2 n w2^2 - M G sin1,   L1 c a1 + L2 a2 = L1 n w1^2 - G sin2
        double r1 = -m2 * L2 * n * s[3] * s[3] - M * G * std::sin(s[0]), r2 = L1 * n * s[2] * s[2] - G * std::sin(s[1]);
        double det = M * L1 * L2 - m2 * L2 * c * L1 * c;
        return P{ s[2], s[3], (r1 * L2 - m2 * L2 * c * r2) / det, (M * L1 * r2 - L1 * c * r1) / det };
    };
    P s{ 1.2, -0.5, 0, 0 };
    auto plus = [](const P& a, const P& b, double k) { P r; for (int i = 0; i < 4; ++i) r[i] = a[i] + b[i] * k; return r; };
    for (int i = 0; i < 1000; ++i) {
        double h = 0.001;
        P a = rate(s), b = rate(plus(s, a, h / 2)), c = rate(plus(s, b, h / 2)), d = rate(plus(s, c, h));
        for (int k = 0; k < 4; ++k) s[k] += h / 6 * (a[k] + 2 * b[k] + 2 * c[k] + d[k]);
    }
    float error[2];
    for (int fine = 0; fine < 2; ++fine) {
        World w;
        vec2 p(float(L1 * std::sin(1.2)), float(-L1 * std::cos(1.2))), q = p + vec2(float(L2 * std::sin(-0.5)), float(-L2 * std::cos(0.5)));
        w.solids = { makePin({ 0, 0 }), makeCircle(p, 0.01f, 1), makeCircle(q, 0.01f, 2) };
        w.addRod(0, 1, { 0, 0 }, p);
        w.addRod(1, 2, p, q);
        int steps = fine ? 2000 : 500;
        for (int i = 0; i < steps; ++i) w.step(1.0f / steps);
        vec2 end(float(L1 * std::sin(s[0]) + L2 * std::sin(s[1])), float(-L1 * std::cos(s[0]) - L2 * std::cos(s[1])));
        error[fine] = glm::length(w.solids[2].x - end);
    }
    CHECK(error[1] < 0.01f);
    CHECK(error[1] < 0.4f * error[0]);      // shorter steps go to the true motion
}

TEST_CASE(a_chain_at_rest_holds_its_weight) {
    World w;
    w.solids.push_back(makePin({ 0, 0 }));
    addChain(w, { 0, 0 }, 6, { 0.2f, 0.05f }, 1.5f);
    w.addHinge(0, 1, { 0, 0 });                                     // joints 0 to 4 join the links, and joint 5 holds the top
    for (int i = 0; i < 6000; ++i) {
        w.step(1.0f / 240);
        for (Solid& s : w.solids) { s.v *= 0.99f; s.w *= 0.99f; }
    }
    for (int i = 0; i < 6; ++i) {
        const Joint& j = w.joints[i];
        int below = i == 5 ? 6 : 5 - i;                             // how many links hang from this joint
        CHECK_NEAR(j.push.y * 240, below * 1.5 * g, 0.05);          // the push is on the lower link, so it points up
        CHECK_NEAR(j.push.x * 240, 0, 0.05);
        CHECK(drift(w, j) < 1e-3f);
    }
}

TEST_CASE(a_swinging_chain_holds_together) {
    World w;
    w.solids.push_back(makePin({ 0, 0 }));
    addChain(w, { 0, 0 }, 10, { 0.1f, 0.03f }, 0.5f);
    w.addHinge(0, 1, { 0, 0 });
    double start = energy(w), highest = start;
    float worst = 0;
    for (int i = 0; i < 1200; ++i) {
        w.step(1.0f / 240);
        highest = std::max(highest, energy(w));
        for (const Joint& j : w.joints) worst = std::max(worst, drift(w, j));
    }
    CHECK(worst < 0.02f);                                           // 10% of a link, as the end whips around
    CHECK(highest < start + 0.02 * (10 * 0.5 * g * 1.0));           // it doesn't gain energy: 2% of m g L
}

TEST_CASE(joints_keep_momentum) {
    Random r;
    World w;
    w.gravity = vec2(0);
    w.passes = 30;
    addChain(w, { 0, 0 }, 5, { 0.2f, 0.05f }, 1);
    for (Solid& s : w.solids) { s.v = { r(-1, 1), r(-1, 1) }; s.w = r(-2, 2); }
    w.addCord(0, 4, w.solids[0].x, w.solids[4].x, 1.61f);
    auto sums = [&] {
        glm::vec3 all(0);
        for (const Solid& s : w.solids) all += glm::vec3(s.v, cross(s.x, s.v)) / s.invMass + glm::vec3(0, 0, s.w / s.invInertia);
        return all;
    };
    glm::vec3 before = sums();
    for (int i = 0; i < 960; ++i) w.step(1.0f / 480);
    CHECK(glm::length(vec2(sums()) - vec2(before)) < 1e-3f);
    CHECK(std::abs(sums().z - before.z) < 0.01f);                   // the two points of a hinge drift a little apart, so spin is not exact
}

TEST_CASE(a_cord_is_slack_until_it_is_tight) {
    World w;
    w.solids = { makePin({ 0, 0 }), makeCircle({ 0, -0.2f }, 0.05f, 1) };
    w.addCord(0, 1, { 0, 0 }, { 0, -0.2f }, 1);
    for (int i = 0; i < 90; ++i) w.step(1.0f / 300);                // 0.3 s of falling: still slack
    CHECK_NEAR(w.solids[1].v.y, -g * 0.3, 1e-3);
    CHECK(w.joints[0].along.total() == 0.0f);
    float lowest = 0;
    for (int i = 0; i < 600; ++i) { w.step(1.0f / 300); lowest = std::min(lowest, w.solids[1].x.y); }
    CHECK_NEAR(lowest, -1, 2e-3);
    CHECK_NEAR(w.solids[1].x.y, -1, 2e-3);
    CHECK_NEAR(w.joints[0].along.total() * 300, -g, 0.05);          // it pulls with the weight
}

TEST_CASE(hinge_motor_and_limits) {
    // A motor of 3 N m turns a wheel with I = 0.5 up to speed at 6 rad/s^2, and then holds that speed.
    World w;
    w.gravity = vec2(0);
    w.solids = { makePin({ 0, 0 }), makeCircle({ 0, 0 }, 1, 1) };
    Joint& j = w.addHinge(0, 1, { 0, 0 });
    j.motorSpeed = 5;
    j.motorTorque = 3;
    for (int i = 0; i < 60; ++i) w.step(1.0f / 120);
    CHECK_NEAR(w.solids[1].w, 3, 1e-3);
    for (int i = 0; i < 60; ++i) w.step(1.0f / 120);
    CHECK_NEAR(w.solids[1].w, 5, 1e-3);

    // A flap that falls until its limit stops it, 0.8 radians down, and then rests there.
    World f;
    f.solids = { makePin({ 0, 0 }), makeBox({ 0.5f, 0 }, { 0.5f, 0.05f }, 2) };
    Joint& h = f.addHinge(0, 1, { 0, 0 });
    h.least = -0.8f;
    h.most = 0.3f;
    float lowest = 0;
    for (int i = 0; i < 480; ++i) { f.step(1.0f / 240); lowest = std::min(lowest, f.solids[1].angle); }
    CHECK_NEAR(lowest, -0.8, 5e-3);
    CHECK_NEAR(f.solids[1].angle, -0.8, 5e-3);
    CHECK_NEAR(f.joints[0].stop.total() * 240, 2 * g * 0.5 * std::cos(0.8), 0.05);     // it holds up the flap's weight
}

// A bridge of planks between two pins, with crates on it. This uses joints and touches together.
TEST_CASE(crates_stand_on_a_bridge) {
    World w;
    w.passes = 30;
    addChain(w, { 0, 0 }, 10, { 0.2f, 0.05f }, 2);
    w.solids.push_back(makePin({ 0, 0 }));
    w.solids.push_back(makePin({ 4.2f, 0 }));
    w.addHinge(10, 0, { 0, 0 });
    w.addCord(11, 9, { 4.2f, 0 }, { 4, 0 }, 0.4f);                  // with some slack: a straight, tight bridge can't hold any weight
    for (float x : { 1.7f, 2.3f }) w.solids.push_back(makeBox({ x, 0.3f }, { 0.2f, 0.2f }, 1));
    for (int i = 0; i < 1500; ++i) {
        w.step(1.0f / 120);
        if (i < 1200) for (Solid& s : w.solids) { s.v *= 0.99f; s.w *= 0.99f; }     // some drag, so that it stops swaying
    }
    float worst = 0;
    for (const Joint& j : w.joints) if (j.kind == Joint::Hinge) worst = std::max(worst, drift(w, j));
    CHECK(worst < 0.02f);
    for (int k : { 12, 13 }) CHECK(w.solids[k].x.y > -0.5f && glm::length(w.solids[k].v) < 0.05f);
    const Joint& cord = w.joints[10];
    vec2 end = w.solids[9].x + vec2(std::cos(w.solids[9].angle), std::sin(w.solids[9].angle)) * 0.2f, along = glm::normalize(end - w.solids[11].x);
    float up = (w.joints[9].push.y + cord.along.total() * along.y) * 120;       // the two ends hold up everything
    CHECK_NEAR(up, 22 * g, 0.5);
}

TEST_CASE(joined_solids_pass_through_each_other) {
    for (bool collide : { false, true }) {
        World w;
        w.gravity = vec2(0);
        w.solids = { makeBox({ 0, 0 }, { 0.5f, 0.5f }, 1), makeBox({ 0.9f, 0 }, { 0.5f, 0.5f }, 1) };
        w.addCord(0, 1, { 0, 0 }, { 0.9f, 0 }, 5).collide = collide;
        w.step(1.0f / 60);
        CHECK(w.touches.empty() != collide);
    }
}
