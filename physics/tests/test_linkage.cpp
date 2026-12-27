#include "atlas/physics/linkage.h"
#include "atlas/physics/pid.h"
#include "atlas/physics/steps.h"
#include "atlas/physics/world3d.h"
#include "atlas/test.h"
#include "random.h"
using namespace atlas::physics;
using glm::vec2;
using glm::vec3;

namespace {
const float g = 9.81f;
Body3 brick(vec3 x, float mass, vec3 half, glm::quat q = { 1, 0, 0, 0 }) {
    Body3 b;
    b.x = x; b.q = q; b.invMass = 1 / mass; b.invMoments = 1.0f / boxMoments(mass, half);
    return b;
}
double energy(const Linkage& m) {
    double e = 0;
    for (const Link& l : m.links) {
        double mass = 1.0 / l.body.invMass;
        e += 0.5 * mass * glm::dot(l.body.v, l.body.v) + 0.5 * glm::dot(l.body.w, angularMomentum(l.body)) - mass * glm::dot(m.gravity, l.body.x);
    }
    return e;
}
vec3 someWay(Random& r) { return glm::normalize(vec3(r(-1, 1), r(-1, 1), r(-1, 1)) + vec3(0, 0, 0.01f)); }

// A tree with every kind of joint, turned and moving in every way.
Linkage tangle(Random& r, bool free) {
    Linkage m;
    auto next = [&](int parent) {
        vec3 from = parent < 0 ? vec3(0) : m.links[parent].body.x;
        return brick(from + someWay(r) * 0.5f, r(0.5f, 3), vec3(r(0.1f, 0.3f), r(0.1f, 0.3f), r(0.1f, 0.3f)), glm::angleAxis(r(0, 3), someWay(r)));
    };
    auto between = [&](int parent, const Body3& b) { return (parent < 0 ? vec3(0) : m.links[parent].body.x) * 0.5f + b.x * 0.5f + someWay(r) * 0.1f; };
    if (free) { Body3 b = next(-1); b.v = someWay(r); b.w = someWay(r) * 3.0f; m.addFree(b); }
    for (int n = 0; n < 7; ++n) {
        int parent = int(m.links.size()) - 1 - (n % 3 == 2 && m.links.size() > 1 ? 1 : 0);
        Body3 b = next(parent);
        vec3 p = between(parent, b);
        int i = n % 3 == 0 ? m.addHinge(parent, b, p, someWay(r)) : n % 3 == 1 ? m.addBall(parent, b, p) : m.addSlide(parent, b, someWay(r));
        m.links[i].speed = r(-2, 2);
        m.links[i].spin = someWay(r) * 2.0f;
        m.place();
    }
    return m;
}
} // namespace

// The equations of two rods that swing on each other, solved by RK4: see "double pendulum" in any mechanics book. Here they
// are written for point masses, with q = both angles from straight down.
TEST_CASE(linkage_matches_the_double_pendulum) {
    const float m1 = 2, m2 = 1, a = 0.8f, b = 0.6f;
    vec2 q(2.0f, 2.6f), u(0.0f);
    float t1 = q.x, t2 = q.y;
    Linkage m;
    Body3 p1, p2;
    p1.invMass = 1 / m1; p2.invMass = 1 / m2;               // no size, so no moments
    p1.x = { a * std::sin(t1), -a * std::cos(t1), 0 };
    p2.x = p1.x + vec3(b * std::sin(t2), -b * std::cos(t2), 0);
    m.addHinge(-1, p1, vec3(0), { 0, 0, 1 });
    m.addHinge(0, p2, p1.x, { 0, 0, 1 });
    auto accel = [&](glm::dvec2 at, glm::dvec2 w) {
        double d = at.x - at.y, c = std::cos(d), s = std::sin(d);
        glm::dmat2 M((m1 + m2) * a, a * c, m2 * b * c, b);
        return glm::inverse(M) * glm::dvec2(-m2 * b * s * w.y * w.y - (m1 + m2) * g * std::sin(at.x), a * s * w.x * w.x - g * std::sin(at.y));
    };
    glm::dvec2 x(q), w(u);
    float worst = 0;
    for (int n = 0; n < 240; ++n) {                         // 2 seconds
        for (int k = 0; k < 20; ++k) {
            double h = 1.0 / 2400;
            glm::dvec2 a1 = accel(x, w), w2 = w + a1 * (h / 2), a2 = accel(x + w * (h / 2), w2), w3 = w + a2 * (h / 2), a3 = accel(x + w2 * (h / 2), w3), w4 = w + a3 * h, a4 = accel(x + w3 * h, w4);
            x += (w + 2.0 * w2 + 2.0 * w3 + w4) * (h / 6);
            w += (a1 + 2.0 * a2 + 2.0 * a3 + a4) * (h / 6);
        }
        m.step(1.0f / 120);
        worst = std::max(worst, std::abs(m.links[0].angle + t1 - float(x.x)));
        worst = std::max(worst, std::abs(m.links[0].angle + m.links[1].angle + t2 - float(x.y)));
    }
    std::printf("       worst angle: off by %.6f\n", worst);
    CHECK(worst < 2e-3f);
    CHECK(std::abs(m.links[0].angle) > 1);
}

// The principle of virtual work: for every way that a joint can move, the pushes on all of the solids, less what it takes to
// speed them up, must add up to the push in that joint. The speeding up is measured from two tiny steps.
TEST_CASE(linkage_obeys_virtual_work) {
    Random r;
    double worst = 0;
    for (int n = 0; n < 20; ++n) {
        Linkage m = tangle(r, n % 2 == 1);
        for (Link& l : m.links) { l.push = r(-5, 5); l.twist = someWay(r) * 4.0f; l.force = someWay(r) * 5.0f; l.torque = someWay(r); l.drag = 0.5f; }
        const float h = 1.0f / 512;
        Linkage before = m, after = m;
        before.step(-h);
        after.step(h);
        int count = int(m.links.size());
        std::vector<vec3> dv(count), dL(count);
        for (int i = 0; i < count; ++i) {
            dv[i] = (after.links[i].body.v - before.links[i].body.v) / (2 * h);
            dL[i] = (angularMomentum(after.links[i].body) - angularMomentum(before.links[i].body)) / (2 * h);
        }
        for (int j = 0; j < count; ++j) for (int way = 0; way < (m.links[j].kind == Link::Free ? 6 : m.links[j].kind == Link::Ball ? 3 : 1); ++way) {
            Linkage one = m;                                // only this joint moves, at a speed of 1
            for (Link& l : one.links) { l.speed = 0; l.spin = vec3(0); if (l.kind == Link::Free) l.body.v = l.body.w = vec3(0); }
            Link& l = one.links[j];
            const Link& real = m.links[j];
            double sum = 0;
            if (l.kind == Link::Free) { if (way < 3) l.body.w[way] = 1; else l.body.v[way - 3] = 1; }
            else if (l.kind == Link::Ball) { l.spin[way] = 1; sum = real.twist[way] - real.drag * real.spin[way]; }
            else { l.speed = 1; sum = real.push - real.drag * real.speed; }
            one.place();
            for (int i = 0; i < count; ++i) {
                const Body3& b = one.links[i].body;
                float mass = 1 / b.invMass;
                sum += glm::dot(b.v, m.links[i].force + m.gravity * mass - dv[i] * mass) + glm::dot(b.w, m.links[i].torque - dL[i]);
            }
            worst = std::max(worst, std::abs(sum));
        }
    }
    std::printf("       the most that was left over: %.4f\n", worst);
    CHECK(worst < 0.05);
}

TEST_CASE(linkage_keeps_energy_and_momentum) {
    Random r;
    for (int n = 0; n < 6; ++n) {
        Linkage m = tangle(r, n % 2 == 1);
        bool floating = n % 2 == 1;
        if (floating) m.gravity = vec3(0);
        auto momenta = [&] {
            vec3 P(0), L(0);
            for (const Link& l : m.links) { vec3 p = l.body.v / l.body.invMass; P += p; L += glm::cross(l.body.x, p) + angularMomentum(l.body); }
            return std::pair<vec3, vec3>(P, L);
        };
        double before = energy(m), most = std::abs(before);
        auto start = momenta();
        for (int i = 0; i < 480; ++i) { m.step(1.0f / 240); most = std::max(most, std::abs(energy(m) + 0.0)); }
        CHECK(std::abs(energy(m) - before) < 0.01 * (1 + most));
        if (!floating) continue;
        CHECK(glm::length(momenta().first - start.first) < 0.01f);
        CHECK(glm::length(momenta().second - start.second) < 0.02f * (1 + glm::length(start.second)));
    }
}

// The same crane in World3, which pulls the joints together, with very short steps.
TEST_CASE(linkage_matches_world3) {
    World3 w;
    Linkage m;
    vec3 half(0.4f, 0.1f, 0.15f);
    w.solids = { makePin3(vec3(0)), makeBox3({ 0.5f, 0, 0 }, half, 2), makeBox3({ 1.5f, 0, 0 }, half, 1), makeBox3({ 2, -0.5f, 0 }, vec3(0.1f, 0.4f, 0.1f), 1) };
    w.addHinge(0, 1, vec3(0), { 0, 0, 1 });
    w.addHinge(1, 2, { 1, 0, 0 }, { 0, 1, 1 });
    w.addBall(2, 3, { 2, 0, 0 });
    m.addHinge(-1, brick({ 0.5f, 0, 0 }, 2, half), vec3(0), { 0, 0, 1 });
    m.addHinge(0, brick({ 1.5f, 0, 0 }, 1, half), { 1, 0, 0 }, { 0, 1, 1 });
    m.addBall(1, brick({ 2, -0.5f, 0 }, 1, { 0.1f, 0.4f, 0.1f }), { 2, 0, 0 });
    for (int i = 0; i < 60; ++i) {
        for (int k = 0; k < 50; ++k) w.step(1.0f / 3000);
        m.step(1.0f / 60);
    }
    float worst = 0;
    for (int i = 0; i < 3; ++i) worst = std::max(worst, glm::length(w.solids[i + 1].x - m.links[i].body.x));
    std::printf("       after 1 second: %.4f m apart\n", worst);
    CHECK(worst < 0.03f);
    CHECK(glm::length(m.links[2].body.x - vec3(2, -0.5f, 0)) > 1);
}

// A light chain with a weight 5000 times heavier at its end. World3 can't hold this at 60 steps a second.
TEST_CASE(linkage_chain_holds_a_heavy_weight) {
    Linkage m;
    for (int i = 0; i < 10; ++i) m.addBall(i - 1, brick({ 0.2f * float(i) + 0.1f, 0, 0 }, 0.02f, { 0.1f, 0.01f, 0.01f }), { 0.2f * float(i), 0, 0 });
    m.addBall(9, brick({ 2.2f, 0, 0 }, 100, vec3(0.2f)), { 2, 0, 0 });
    double before = energy(m);
    float farthest = 0;
    int most = 0;
    for (int i = 0; i < 120; ++i) {
        m.step(1.0f / 60);
        most = std::max(most, m.steps);
        for (int k = 1; k < 11; ++k) {
            const Link &l = m.links[k], &up = m.links[k - 1];
            farthest = std::max(farthest, glm::length(up.body.x + up.body.q * l.at + l.body.q * l.arm - l.body.x));
        }
    }
    std::printf("       joints apart: %.7f m, energy %.3f to %.3f J, at most %d steps for each 1/60 s\n", farthest, before, energy(m), most);
    CHECK(farthest < 1e-5f);
    CHECK(std::abs(energy(m) - before) < 0.002 * 100 * g * 2);
    CHECK(most > 4 && most < 1000);
    CHECK(m.links[10].body.x.y < -1 || m.links[10].body.x.x < 0);
}

// A sudden push must give the momentum that it has, and the energy that the push puts in: J times the average speed there.
TEST_CASE(linkage_hit) {
    Random r;
    for (int n = 0; n < 10; ++n) {
        Linkage m = tangle(r, true);
        int i = n % int(m.links.size());
        vec3 p = m.links[i].body.x + someWay(r) * 0.2f, J = someWay(r) * 2.0f, P(0);
        for (const Link& l : m.links) P -= l.body.v / l.body.invMass;
        vec3 v = velocityAt(m.links[i].body, p);
        double before = energy(m);
        m.hit(i, p, J);
        for (const Link& l : m.links) P += l.body.v / l.body.invMass;
        CHECK(glm::length(P - J) < 1e-3f);
        CHECK_NEAR(energy(m) - before, 0.5 * glm::dot(J, v + velocityAt(m.links[i].body, p)), 5e-3);
    }
}

TEST_CASE(linkage_stops_at_its_limits) {
    Linkage m;                                              // an arm of three parts that falls and folds
    for (int i = 0; i < 3; ++i) m.addHinge(i - 1, brick({ float(i) + 0.5f, 0, 0 }, 1, { 0.5f, 0.05f, 0.05f }), { float(i), 0, 0 }, { 0, 0, 1 });
    m.links[0].least = -0.5f; m.links[1].least = -0.4f; m.links[2].least = -0.3f;
    double last = energy(m), rise = 0;
    for (int i = 0; i < 600; ++i) {
        m.step(1.0f / 60);
        for (const Link& l : m.links) CHECK(l.angle >= l.least);
        rise = std::max(rise, energy(m) - last);            // a stop takes energy away, and never adds any
        last = energy(m);
    }
    std::printf("       the most energy that a step added: %.5f J\n", rise);
    CHECK(rise < 0.05);
    const float limits[] = { -0.5f, -0.4f, -0.3f };
    for (int i = 0; i < 3; ++i) { CHECK_NEAR(m.links[i].angle, limits[i], 1e-3); CHECK_NEAR(m.links[i].speed, 0, 1e-2); }
    CHECK_NEAR(m.links[2].body.x.y, -std::sin(0.5) - std::sin(0.9) - 0.5 * std::sin(1.2), 1e-2);
}

// A PID motor in each hinge lifts the arm, with a weight on it, to a pose, and holds it there.
TEST_CASE(linkage_with_pid_motors) {
    Linkage m;
    for (int i = 0; i < 2; ++i) m.addHinge(i - 1, brick({ 0, -float(i) - 0.5f, 0 }, 2, { 0.05f, 0.5f, 0.05f }), { 0, -float(i), 0 }, { 0, 0, 1 });
    Pid<float> motors[] = { springDamperAndSum<float>(8, 6), springDamperAndSum<float>(1.5f, 10) };
    const float pose[] = { 1.8f, -0.7f };
    for (int n = 0; n < 1200; ++n) {
        for (int i = 0; i < 2; ++i) m.links[i].push = motors[i].push(pose[i] - m.links[i].angle, m.links[i].speed, 1.0f / 240);
        m.step(1.0f / 240);
    }
    for (int i = 0; i < 2; ++i) { CHECK_NEAR(m.links[i].angle, pose[i], 2e-3); CHECK_NEAR(m.links[i].speed, 0, 1e-2); }
    CHECK_NEAR(m.links[1].push, 2 * g * 0.5 * std::sin(1.1), 0.05);     // just what it takes to hold the lower part
}

TEST_CASE(linkage_with_odd_input) {
    Linkage none;
    none.step(0.1f);
    Linkage m;                                              // a sliding cart on a rail, pushed by a force
    m.addSlide(-1, brick({ 1, 2, 3 }, 4, vec3(0.5f)), { 2, 0, 0 });
    m.links[0].push = 8;
    for (int i = 0; i < 60; ++i) m.step(1.0f / 60);
    CHECK(glm::length(m.links[0].body.x - vec3(2, 2, 3)) < 1e-4f);      // half of 2 m/s^2 for 1 s, and no fall
    Linkage point;                                          // a hinge through the very center of a part with no size
    Body3 b;
    b.invMass = 1;
    point.addHinge(-1, b, vec3(0), { 0, 0, 1 });
    point.links[0].push = 5;
    point.step(0.1f);
    CHECK(point.links[0].speed == 0);                       // nothing resists, so it is left alone
}
