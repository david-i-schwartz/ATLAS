// Runs the cases in tests/cases/, whose answers came from Game Physics Tutorial's own JavaScript.
// So the browser scenes and this library are held to the same numbers.
#include "atlas/physics/contacts2d.h"
#include "atlas/physics/convex2d.h"
#include "atlas/physics/friction2d.h"
#include "atlas/physics/pairs.h"
#include "atlas/physics/springs.h"
#include "atlas/physics/steps.h"
#include "atlas/physics/sweep2d.h"
#include "atlas/physics/world2d.h"
#include "atlas/physics/world3d.h"
#include "atlas/test.h"
#include <fstream>
#include <sstream>
using namespace atlas::physics;
using glm::vec2;

namespace {
// Each line that does not start with # is one case: numbers with spaces between them.
std::vector<std::vector<float>> load(const std::string& name) {
    std::ifstream in(std::string(ATLAS_CASES) + name);
    std::vector<std::vector<float>> all;
    for (std::string line; std::getline(in, line);) {
        if (line.empty() || line[0] == '#') continue;
        std::istringstream s(line);
        std::vector<float> row;
        for (float x; s >> x;) row.push_back(x);
        all.push_back(row);
    }
    return all;
}
// want: touches (0 or 1), n.x, n.y, depth
void compare(const std::optional<Hit>& got, const float* want) {
    CHECK(bool(got) == (want[0] == 1.0f));
    if (!got || want[0] != 1.0f) return;
    CHECK_NEAR(got->n.x, want[1], 1e-3);
    CHECK_NEAR(got->n.y, want[2], 1e-3);
    CHECK_NEAR(got->depth, want[3], 1e-4);
}
} // namespace

TEST_CASE(browser_overlap_cases) {
    auto circles = load("circle-circle.txt"), mixed = load("circle-box.txt"), boxes = load("box-box.txt");
    CHECK(circles.size() == 100 && mixed.size() == 100 && boxes.size() == 200);
    for (auto& c : circles) compare(overlap(Circle{ { c[0], c[1] }, c[2] }, Circle{ { c[3], c[4] }, c[5] }), &c[6]);
    for (auto& c : mixed) compare(overlap(Circle{ { c[0], c[1] }, c[2] }, Box{ { c[3], c[4] }, { c[5], c[6] } }), &c[7]);
    for (auto& c : boxes)
        compare(overlap(Box{ { c[0], c[1] }, { c[2], c[3] }, c[4] }, Box{ { c[5], c[6] }, { c[7], c[8] }, c[9] }), &c[10]);
}

TEST_CASE(browser_step_cases) {
    auto rows = load("steps.txt");
    CHECK(rows.size() == 36);
    for (auto& c : rows) {
        int system = int(c[0]), rule = int(c[1]), count = int(c[3]);
        float dt = 1.0f / c[2], GM = c[8];
        auto accel = [&](vec2 p) {
            if (system == 0) return p * -16.0f;                    // a block on a spring
            if (system == 1) return vec2(0.0f, -9.81f);            // a thrown ball
            float d = glm::length(p);
            return p * (-GM / (d * d * d));                        // a ship around a planet
        };
        vec2 x(c[4], c[5]), v(c[6], c[7]);
        for (int i = 0; i < count; ++i) {
            if (rule == 0) stepEuler(x, v, dt, accel);
            if (rule == 1) stepSemiImplicitEuler(x, v, dt, accel);
            if (rule == 2) stepVerlet(x, v, dt, accel);
            if (rule == 3) stepRK4(x, v, dt, accel);
        }
        float size = std::max(1.0f, std::max(std::abs(c[9]), std::abs(c[10])));
        CHECK_NEAR(x.x, c[9], 1e-3 * size);
        CHECK_NEAR(x.y, c[10], 1e-3 * size);
    }
}

TEST_CASE(browser_contact_cases) {
    auto rows = load("contacts.txt");
    CHECK(rows.size() == 200);
    for (auto& c : rows) {
        auto got = contacts(Box{ { c[0], c[1] }, { c[2], c[3] }, c[4] }, Box{ { c[5], c[6] }, { c[7], c[8] }, c[9] });
        int count = int(c[10]);
        CHECK(got && got->count == count);
        if (!got || got->count != count) continue;
        for (int i = 0; i < count; ++i) {                          // in any order
            const float* want = &c[11 + 3 * i];
            bool found = false;
            for (int k = 0; k < count; ++k)
                found = found || (glm::length(got->at[k].p - vec2(want[0], want[1])) < 1e-3f && std::abs(got->at[k].depth - want[2]) < 1e-3f);
            CHECK(found);
        }
    }
}

TEST_CASE(browser_friction_cases) {
    auto rows = load("friction.txt");
    CHECK(rows.size() == 200);
    int grips = 0;
    for (auto& c : rows) {
        auto body = [&](int i) { return Body{ { { c[i], c[i + 1] }, { c[i + 2], c[i + 3] }, c[i + 5] }, 0, c[i + 4], c[i + 6] }; };
        Body a = body(0), b = body(7);
        Push got = collide(a, b, { c[14], c[15] }, { c[16], c[17] }, c[18], c[19]);
        CHECK(got.grips == (c[20] == 1.0f));
        grips += got.grips;
        const float have[] = { a.v.x, a.v.y, a.w, b.v.x, b.v.y, b.w };
        for (int i = 0; i < 6; ++i) CHECK_NEAR(have[i], c[21 + i], 2e-3 * std::max(1.0f, std::abs(c[21 + i])));
    }
    CHECK(grips > 50 && grips < 150);
}

// One step of a stack, from a moment in the middle of a run.
TEST_CASE(browser_stack_cases) {
    auto rows = load("stack.txt");
    CHECK(rows.size() == 60);
    for (auto& c : rows) {
        const float* q = c.data();
        auto next = [&] { return *q++; };
        World w;
        w.lookAhead = false;            // the app doesn't
        float dt = next();
        w.passes = int(next());
        w.friction = next();
        w.restitution = next();
        w.calm = next();
        w.share = next();
        w.allowed = next();
        w.solids.resize(std::size_t(next()));
        for (Solid& s : w.solids)
            for (float* f : { &s.x.x, &s.x.y, &s.v.x, &s.v.y, &s.half.x, &s.half.y, &s.angle, &s.w, &s.invMass, &s.invInertia }) *f = next();
        w.touches.resize(std::size_t(next()));
        for (Touch& t : w.touches) {
            t.a = int(next());
            t.b = int(next());
            for (float* f : { &t.p.x, &t.p.y, &t.jn, &t.jt }) *f = next();
        }
        w.step(dt);
        CHECK(w.touches.size() == std::size_t(next()));
        for (Solid& s : w.solids)
            for (float f : { s.x.x, s.x.y, s.v.x, s.v.y, s.w }) CHECK_NEAR(f, next(), 5e-3);
        CHECK(q == c.data() + c.size());
    }
}

TEST_CASE(browser_convex_cases) {
    auto rows = load("convex.txt");
    CHECK(rows.size() == 200);
    for (auto& c : rows) {
        const float* q = c.data();
        auto next = [&] { return *q++; };
        Ellipse e[2];
        Polygon p[2];
        for (int i = 0; i < 2; ++i) {
            for (float* f : { &e[i].c.x, &e[i].c.y, &e[i].half.x, &e[i].half.y, &e[i].angle }) *f = next();
            p[i].pts.resize(std::size_t(next()));
            for (vec2& v : p[i].pts) for (float* f : { &v.x, &v.y }) *f = next();
        }
        bool pa = !p[0].pts.empty(), pb = !p[1].pts.empty();
        compare(pa ? pb ? overlapConvex(p[0], p[1]) : overlapConvex(p[0], e[1]) : pb ? overlapConvex(e[0], p[1]) : overlapConvex(e[0], e[1]), q);
    }
}

// Ten steps of a box that nothing pushes on.
TEST_CASE(browser_turning_cases) {
    auto rows = load("turning.txt");
    CHECK(rows.size() == 60);
    for (auto& c : rows) {
        Body3 b;
        b.invMass = 1 / c[0];
        b.invMoments = 1.0f / boxMoments(c[0], { c[1], c[2], c[3] });
        b.q = glm::quat(c[4], c[5], c[6], c[7]);
        b.w = { c[8], c[9], c[10] };
        for (int i = 0; i < 10; ++i) turn(b, c[11]);
        for (int i = 0; i < 3; ++i) CHECK_NEAR(b.w[i], c[16 + i], 5e-3);
        const float q[] = { b.q.w, b.q.x, b.q.y, b.q.z };
        for (int i = 0; i < 4; ++i) CHECK_NEAR(q[i], c[12 + i], 1e-3);
    }
}

// One step with two boxes, from a moment in the middle of a run. In the app, z is up.
TEST_CASE(browser_boxes3_cases) {
    auto rows = load("boxes3d.txt");
    CHECK(rows.size() == 60);
    for (auto& c : rows) {
        const float* p = c.data();
        auto next = [&] { return *p++; };
        auto vec = [&] { float x = next(), y = next(); return glm::vec3(x, y, next()); };
        World3 w;
        w.lookAhead = false;
        float dt = next();
        w.gravity = { 0, 0, -next() };
        w.passes = int(next());
        w.friction = next();
        w.restitution = next();
        for (int i = 0; i < 2; ++i) {
            Solid3 s;
            s.x = vec();
            s.v = vec();
            for (float* f : { &s.q.w, &s.q.x, &s.q.y, &s.q.z }) *f = next();
            s.w = vec();
            s.half = vec();
            s.invMass = next();
            s.invMoments = vec();
            w.solids.push_back(s);
        }
        w.touches.resize(std::size_t(next()));
        for (Touch3& t : w.touches) {
            t.b = 1;
            t.p = vec();
            t.n = vec();
            t.t = vec();
            t.u = vec();
            t.jn = next();
            t.jt.x = next();
            t.jt.y = next();
        }
        w.step(dt);
        CHECK(w.touches.size() == std::size_t(next()));
        for (Solid3& s : w.solids)
            for (float f : { s.x.x, s.x.y, s.x.z, s.v.x, s.v.y, s.v.z, s.w.x, s.w.y, s.w.z, s.q.w, s.q.x, s.q.y, s.q.z }) CHECK_NEAR(f, next(), 5e-3);
        CHECK(p == c.data() + c.size());
    }
}

TEST_CASE(browser_sweep_cases) {
    auto rows = load("sweep.txt");
    CHECK(rows.size() == 80);
    for (auto& c : rows) {
        auto h = sweep(Box{ { c[0], c[1] }, { c[2], c[3] } }, { c[4], c[5] }, Box{ { c[6], c[7] }, { c[8], c[9] } }, 1000);
        CHECK(bool(h) == (c[10] == 1.0f));
        if (h) CHECK_NEAR(h->time, c[11], 1e-4 * (1 + c[11]));
    }
}

TEST_CASE(browser_pair_cases) {
    auto rows = load("pairs.txt");
    CHECK(rows.size() == 8);
    for (auto& c : rows) {
        int n = int(c[1]);
        std::vector<Circle> discs;
        std::vector<Bounds> all;
        for (int i = 0; i < n; ++i) {
            discs.push_back({ { c[2 + 2 * i], c[3 + 2 * i] }, c[0] });
            all.push_back(bounds(discs.back()));
        }
        std::vector<Pair> want;
        for (std::size_t i = 2 + 2 * std::size_t(n); i < c.size(); i += 2) want.push_back({ int(c[i]), int(c[i + 1]) });
        for (const std::vector<Pair>& close : { everyPair(all), gridPairs(all, 1.0f), quadtreePairs(all) }) {
            std::vector<Pair> got;
            for (Pair p : close) if (overlap(discs[p.first], discs[p.second])) got.push_back(p);
            CHECK(got == want);
        }
    }
}

TEST_CASE(browser_rope_and_cloth_cases) {
    auto rows = load("ropes.txt");
    CHECK(rows.size() == 24);
    for (auto& c : rows) {
        std::size_t at = 0;
        auto next = [&] { return c[at++]; };
        bool lengths = next() == 2.0f;
        float dt = next();
        int passes = int(next()), steps = int(next());
        float k = next(), damp = next();
        Net<vec2> net;
        net.air = next();
        net.wind.x = next();
        for (int n = int(next()); n > 0; --n) {
            NetPoint<vec2> p;
            p.x.x = next(); p.x.y = next(); p.v.x = next(); p.v.y = next(); p.im = next();
            net.points.push_back(p);
        }
        for (int n = int(next()); n > 0; --n) {
            Spring s;
            s.a = int(next()); s.b = int(next()); s.rest = next(); s.push = next() == 1.0f; s.k = k; s.c = damp;
            net.springs.push_back(s);
        }
        for (int i = 0; i < steps; ++i) lengths ? stepFixedLengths(net, dt, passes) : stepSprings(net, dt);
        for (const NetPoint<vec2>& p : net.points) { CHECK_NEAR(p.x.x, next(), 1e-3); CHECK_NEAR(p.x.y, next(), 1e-3); }
    }
}
