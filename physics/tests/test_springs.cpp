#include "atlas/physics/springs.h"
#include "atlas/test.h"
#include "random.h"
using namespace atlas::physics;
using glm::vec2;
using glm::vec3;

namespace {
template <class V> double energy(const Net<V>& net) {
    double e = 0;
    for (const auto& p : net.points)
        if (p.im > 0) e += (0.5 * glm::dot(p.v, p.v) - glm::dot(net.gravity, p.x)) / p.im;
    for (const Spring& s : net.springs) {
        SpringState<V> now = springState(net, s);
        if (now.on) e += 0.5 * s.k * (now.length - s.rest) * (now.length - s.rest);
    }
    return e;
}
template <class V> float biggest(const Net<V>& net) {
    float most = 0;
    for (const auto& p : net.points) most = std::max(most, glm::length(p.x));
    return most == most ? most : 1e30f;         // not a number counts as blown up
}
template <class V> float apart(const Net<V>& a, const Net<V>& b) {
    float most = 0;
    for (std::size_t i = 0; i < a.points.size(); ++i) most = std::max(most, glm::length(a.points[i].x - b.points[i].x));
    return most;
}
// One weight under one spring.
Net<vec2> hanger(float mass, float k, float c) {
    Net<vec2> net;
    net.points = { { { 0, 0 }, {}, 0 }, { { 0, -1 }, {}, 1 / mass } };
    net.springs = { { 0, 1, 1, k, c, true } };
    return net;
}
Net<vec2> swinging() {
    Net<vec2> net = makeRope(vec2(0, 0), vec2(1.2f, -1.6f), 2.0f, 8, 1.0f, 400.0f, 1.0f);
    net.points[0].im = 0;
    return net;
}
} // namespace

TEST_CASE(a_weight_on_a_spring) {
    // It bobs around m g / k below, with a period of 2 pi sqrt(m / k), so it is back at the top after each period.
    Net<vec2> net = hanger(2, 200, 0);
    float period = 6.2831853f * std::sqrt(2.0f / 200), dt = period / 2000;
    for (int i = 0; i < 1000; ++i) stepSprings(net, dt);
    CHECK_NEAR(net.points[1].x.y, -1 - 2 * 2 * 9.81 / 200, 1e-3);
    for (int i = 0; i < 1000; ++i) stepSprings(net, dt);
    CHECK_NEAR(net.points[1].x.y, -1, 1e-3);

    // Damped, it dies down by exp(-c t / 2 m).
    net = hanger(2, 200, 2);
    float w = std::sqrt(200.0f / 2 - 0.25f), full = 6.2831853f / w;
    for (int i = 0; i < 4000; ++i) stepSprings(net, full / 4000);
    CHECK_NEAR(net.points[1].x.y, -1 - 0.0981 * (1 + 1) + 0.0981 * (1 + std::exp(-0.5 * full)), 5e-4);
}

TEST_CASE(a_hanging_rope_stretches_by_the_weight_below) {
    for (int pieces : { 1, 5, 12 }) {
        Net<vec2> net = makeRope(vec2(0, 0), vec2(0, -2), 2.0f, pieces, 1.0f, 500.0f, 20.0f);
        net.points[0].im = 0;
        net.points.back().im = 1 / 3.0f;
        for (int i = 0; i < 2000; ++i) stepSpringsImplicit(net, 0.02f);
        for (int i = 0; i < pieces; ++i) {
            double below = 3 + double(pieces - 1 - i) / (pieces + 1);       // kg
            CHECK_NEAR(springState(net, net.springs[i]).length - 2.0 / pieces, below * 9.81 / (500 * pieces), 2e-5);
        }
    }
}

// A long fine chain hangs in a catenary, y = a cosh(x / a), where the length is 2 a sinh(span / 2 a).
TEST_CASE(a_held_chain_hangs_in_a_catenary) {
    double lo = 0.1, hi = 10;
    for (int i = 0; i < 60; ++i) { double a = (lo + hi) / 2; (2 * a * std::sinh(0.5 / a) > 1.5 ? lo : hi) = a; }
    double sag = lo * (std::cosh(0.5 / lo) - 1);

    Net<vec2> start = makeRope(vec2(-0.5f, 0), vec2(0.5f, 0), 1.5f, 40, 1.0f, 1e4f, 1.0f);
    start.points[0].im = start.points[40].im = 0;
    start.air = 0.2f;
    Net<vec2> springs = start, lengths = start;
    for (int i = 0; i < 1500; ++i) { stepSpringsImplicit(springs, 0.01f); stepFixedLengths(lengths, 0.01f, 60); }
    for (const Net<vec2>* net : { &springs, &lengths }) {
        CHECK_NEAR(net->points[20].x.y, -sag, 0.01);
        CHECK_NEAR(net->points[20].x.x, 0, 0.01);
        double x = net->points[8].x.x;
        CHECK_NEAR(net->points[8].x.y, lo * std::cosh(x / lo) - lo - sag, 0.01);
    }
}

// Halving dt halves the error of both steps, so both go to the same motion.
TEST_CASE(both_spring_steps_go_to_the_same_motion) {
    auto run = [](bool implicit, int steps) {
        Net<vec2> net = swinging();
        for (int i = 0; i < steps; ++i) implicit ? stepSpringsImplicit(net, 0.25f / steps) : stepSprings(net, 0.25f / steps);
        return net;
    };
    Net<vec2> best = run(false, 16000);
    float a = apart(run(false, 250), best), b = apart(run(false, 500), best);
    float c = apart(run(true, 250), best), d = apart(run(true, 500), best);
    CHECK(a < 0.01f && a / b > 1.6f && a / b < 2.6f);
    CHECK(c < 0.02f && c / d > 1.6f && c / d < 2.6f);
}

// On a line the springs are exactly linear, so the guess is exact, and the answer must obey backward Euler itself:
// new velocity = old velocity + dt * (the forces at the new place and velocity) / mass.
TEST_CASE(implicit_step_solves_backward_euler) {
    Random r;
    for (int trial = 0; trial < 200; ++trial) {
        Net<vec2> net;
        int n = 2 + trial % 9;
        for (int i = 0; i < n; ++i) net.points.push_back({ { i + r(-0.2f, 0.2f), 0 }, { r(-1, 1), 0 }, i ? r(0.2f, 5) : 0 });
        for (int i = 1; i < n; ++i) net.springs.push_back({ i - 1, i, 1, r(10, 2000), r(0, 20), true });
        net.gravity = { r(-5, 5), 0 };
        net.wind = { r(-5, 5), 0 };
        net.air = r(0, 1);
        Net<vec2> next = net;
        float dt = r(0.001f, 0.03f);
        stepSpringsImplicit(next, dt);
        bool crossed = false;
        for (int i = 1; i < n; ++i) crossed = crossed || next.points[i].x.x <= next.points[i - 1].x.x;
        CHECK(!crossed);
        std::vector<vec2> f = detail::netForces(next);
        for (int i = 1; i < n; ++i)
            CHECK_NEAR(next.points[i].v.x - net.points[i].v.x, dt * f[i].x * net.points[i].im, 4e-3 * (1 + std::abs(next.points[i].v.x)));
    }
}

TEST_CASE(stiff_nets) {
    // Just under longestStep a rope is steady, and well over it the rope blows up.
    for (int pieces : { 4, 10, 25 })
        for (float c : { 0.0f, 0.5f, 10.0f }) {
            Net<vec2> net = makeRope(vec2(0, 0), vec2(1, -1), 1.41421356f, pieces, 1.0f, 3000.0f, c);
            for (Spring& s : net.springs) s.push = true;
            net.points[0].im = 0;
            float dt = longestStep(net);
            Net<vec2> under = net, over = net;
            for (int i = 0; i < 4000; ++i) stepSprings(under, 0.95f * dt);
            for (int i = 0; i < 4000 && biggest(over) < 1e6f; ++i) stepSprings(over, 1.6f * dt);
            CHECK(biggest(under) < 2.0f);
            CHECK(biggest(over) > 1e6f);

            // The implicit step takes far longer ones, and still ends at rest at the same place.
            Net<vec2> longer = net;
            for (int i = 0; i < 4000; ++i) stepSpringsImplicit(longer, 1.0f / 60);
            CHECK(1.0f / 60 > 3 * dt);
            CHECK(biggest(longer) < 1.5f);
        }
    Net<vec2> loose;
    loose.points.push_back({ { 0, 0 }, {}, 1 });
    CHECK(longestStep(loose) > 1e30f);
}

TEST_CASE(implicit_step_never_adds_energy) {
    Net<vec3> net = makeCloth(vec3(-0.5f, 0, 0), vec3(1, 0, 0), vec3(0, 0, 1), 8, 8, 0.3f, 2000.0f, 0.0f);
    net.points[0].im = net.points[8].im = 0;
    double start = energy(net), last = start, worst = 0;
    for (int i = 0; i < 600; ++i) {
        stepSpringsImplicit(net, 1.0f / 60);
        worst = std::max(worst, energy(net) - last);
        last = energy(net);
    }
    CHECK(worst < 0.01 * std::abs(start - last) && last < start);
}

TEST_CASE(springs_keep_momentum) {
    Random r;
    for (int way = 0; way < 3; ++way) {
        Net<vec3> net;
        net.gravity = vec3(0);
        for (int i = 0; i < 12; ++i)
            net.points.push_back({ { r(-1, 1), r(-1, 1), r(-1, 1) }, { r(-1, 1), r(-1, 1), r(-1, 1) }, r(0.3f, 3) });
        for (int i = 0; i < 30; ++i) {
            int a = i % 12, b = (a + 1 + i / 12) % 12;
            net.springs.push_back({ a, b, r(0.2f, 1), r(10, 100), r(0, 1), i % 2 == 0 });
        }
        auto sums = [&] {
            std::pair<vec3, vec3> s{ vec3(0), vec3(0) };
            for (const auto& p : net.points) { s.first += p.v / p.im; s.second += glm::cross(p.x, p.v) / p.im; }
            return s;
        };
        auto before = sums();
        for (int i = 0; i < 200; ++i) {
            if (way == 0) stepSprings(net, 0.002f);
            else if (way == 1) stepSpringsImplicit(net, 0.002f);
            else stepFixedLengths(net, 0.02f, 5);         // it divides by dt, so a tiny dt adds rounding error
        }
        auto after = sums();
        CHECK(glm::length(after.first - before.first) < 2e-3f);
        if (way == 0) CHECK(glm::length(after.second - before.second) < 2e-3f);     // the other two only come close to keeping spin
    }
}

// One stick of fixed length is a pendulum, and a small swing takes 2 pi sqrt(L / g).
TEST_CASE(fixed_lengths_make_a_pendulum) {
    Net<vec2> net;
    net.points = { { { 0, 0 }, {}, 0 }, { { std::sin(0.05f), -std::cos(0.05f) }, {}, 2 } };
    net.springs = { { 0, 1, 1, 0, 0, true } };
    float dt = 1.0f / 1000, t = 0, last = net.points[1].x.x, zero = 0;
    int crossings = 0;
    while (crossings < 3 && t < 10) {
        stepFixedLengths(net, dt, 1);
        t += dt;
        float x = net.points[1].x.x;
        CHECK_NEAR(glm::length(net.points[1].x), 1.0, 1e-5);
        if (x * last < 0) { if (++crossings == 1) zero = t; }
        last = x;
    }
    CHECK_NEAR(t - zero, 6.2831853 * std::sqrt(1 / 9.81), 0.01);
}

TEST_CASE(slack_and_push) {
    for (bool push : { false, true }) {
        Net<vec2> net;
        net.gravity = vec2(0);
        net.points = { { { 0, 0 }, {}, 1 }, { { 0.5f, 0 }, {}, 1 } };
        net.springs = { { 0, 1, 1, 100, 0, push } };
        CHECK(springState(net, net.springs[0]).on == push);
        CHECK_NEAR(springState(net, net.springs[0]).pull, push ? -50 : 0, 1e-4);
        Net<vec2> b = net, c = net;
        stepSprings(net, 0.01f);
        stepSpringsImplicit(b, 0.01f);
        stepFixedLengths(c, 0.01f, 3);
        for (const Net<vec2>* n : { &net, &b, &c }) CHECK((n->points[1].x.x > 0.5f) == push);
    }
    Net<vec2> same;                                 // two ends in one place: no direction to push in, but no harm either
    same.points = { { { 1, 1 }, {}, 1 }, { { 1, 1 }, {}, 1 } };
    same.springs = { { 0, 1, 1, 100, 1, true } };
    stepSprings(same, 0.01f);
    stepSpringsImplicit(same, 0.01f);
    stepFixedLengths(same, 0.01f, 3);
    CHECK(biggest(same) < 2);
}

TEST_CASE(cloth) {
    Net<vec3> net = makeCloth(vec3(0, 0, 0), vec3(2, 0, 0), vec3(0, 0, 1), 4, 3, 2.0f, 100.0f, 0.1f);
    CHECK(net.points.size() == 20);
    CHECK(net.springs.size() == 16 + 15 + 24 + 12 + 10);        // across, down, diagonal, and two ways to skip a point
    float mass = 0;
    for (const auto& p : net.points) mass += 1 / p.im;
    CHECK_NEAR(mass, 2, 1e-5);
    CHECK(net.points[3 * 5 + 4].x == vec3(2, 0, 1));
    for (const Spring& s : net.springs) CHECK_NEAR(springState(net, s).pull, 0, 1e-4);

    // It falls from flat, swings, and settles. Then the two held corners carry all the weight, half each.
    net = makeCloth(vec3(-0.5f, 0, 0), vec3(1, 0, 0), vec3(0, 0, 1), 8, 8, 0.5f, 500.0f, 0.5f);
    net.points[0].im = net.points[8].im = 0;
    net.air = 0.01f;
    for (int i = 0; i < 1500; ++i) stepSpringsImplicit(net, 1.0f / 60);
    vec3 hold[2] = { vec3(0), vec3(0) };
    for (const Spring& s : net.springs)
        for (int side = 0; side < 2; ++side) {
            SpringState<vec3> now = springState(net, s);
            if (s.a == side * 8) hold[side] += now.pull * now.n;
            if (s.b == side * 8) hold[side] -= now.pull * now.n;
        }
    float moving = 0.5f * 79 / 81;                              // the held corners' own mass hangs on nothing
    for (vec3 f : hold) { CHECK_NEAR(f.y, -moving * 9.81 / 2, 0.02); CHECK_NEAR(f.z, 0, 0.02); }
    CHECK_NEAR(hold[0].x, -hold[1].x, 0.02);

    // A strip that sticks out from a clamp droops less with bending springs.
    float droop[2];
    for (int bend = 0; bend < 2; ++bend) {
        Net<vec3> strip = makeCloth(vec3(0), vec3(1, 0, 0), vec3(0, 0, 0.2f), 10, 2, 0.02f, 2000.0f, 1.0f, bend == 1);
        for (int j = 0; j < 3; ++j) strip.points[j * 11].im = strip.points[j * 11 + 1].im = 0;
        strip.air = 0.01f;
        for (int i = 0; i < 600; ++i) stepSpringsImplicit(strip, 1.0f / 60);
        droop[bend] = -strip.points[10].x.y;
    }
    CHECK(droop[1] < 0.9f * droop[0] && droop[0] > 0.7f);
}

TEST_CASE(flat_3d_net_matches_2d) {
    Net<vec2> a = swinging();
    Net<vec3> b = makeRope(vec3(0, 0, 0), vec3(1.2f, -1.6f, 0), 2.0f, 8, 1.0f, 400.0f, 1.0f);
    b.points[0].im = 0;
    for (int i = 0; i < 300; ++i) {
        if (i % 3 == 0) { stepSprings(a, 0.001f); stepSprings(b, 0.001f); }
        if (i % 3 == 1) { stepSpringsImplicit(a, 0.001f); stepSpringsImplicit(b, 0.001f); }
        if (i % 3 == 2) { stepFixedLengths(a, 0.001f, 4); stepFixedLengths(b, 0.001f, 4); }
    }
    for (std::size_t i = 0; i < a.points.size(); ++i) CHECK(glm::length(vec3(a.points[i].x, 0) - b.points[i].x) < 1e-4f);
}
