#include "atlas/physics/contacts2d.h"
#include "atlas/physics/friction2d.h"
#include "atlas/test.h"
#include "random.h"
using namespace atlas::physics;
using glm::vec2;

namespace {
float mass(float inv) { return inv > 0 ? 1 / inv : 0; }
vec2 momentum(const Body& b) { return b.v * mass(b.invMass); }
float turning(const Body& b) { return cross(b.x, momentum(b)) + b.w * mass(b.invInertia); }     // angular momentum about the origin
float energy(const Body& b) { return 0.5f * (mass(b.invMass) * glm::dot(b.v, b.v) + mass(b.invInertia) * b.w * b.w); }

struct Hits { Body a, b; vec2 p, n; float e, mu; };
Hits random(Random& r) {
    float ma = r(0.5f, 10), mb = r(0.5f, 10), q = r(0, 6.28f);
    vec2 ha(r(0.2f, 1), r(0.2f, 1)), hb(r(0.2f, 1), r(0.2f, 1));
    Body a{ { { r(-1, 1), r(-1, 1) }, { r(-5, 5), r(-5, 5) }, 1 / ma }, 0, r(-5, 5), 1 / boxInertia(ma, ha) };
    Body b{ { { r(-1, 1), r(-1, 1) }, { r(-5, 5), r(-5, 5) }, 1 / mb }, 0, r(-5, 5), 1 / boxInertia(mb, hb) };
    return { a, b, { r(-1, 1), r(-1, 1) }, { std::cos(q), std::sin(q) }, r(0, 1), r(0, 1.5f) };
}
} // namespace

TEST_CASE(every_hit_keeps_the_laws) {
    Random r;
    int hits = 0, grips = 0;
    for (int i = 0; i < 20000; ++i) {
        Hits h = random(r);
        Body a = h.a, b = h.b;
        vec2 t(-h.n.y, h.n.x), before = velocityAt(b, h.p) - velocityAt(a, h.p);
        float un = glm::dot(before, h.n);
        Push push = collide(a, b, h.p, h.n, h.e, h.mu);
        if (un >= 0) { CHECK(push.jn == 0 && a.v == h.a.v && b.w == h.b.w); continue; }
        ++hits;
        grips += push.grips;
        vec2 after = velocityAt(b, h.p) - velocityAt(a, h.p);
        float slip = glm::dot(after, t);
        CHECK(push.jn > 0);
        CHECK_NEAR(glm::dot(after, h.n), -h.e * un, 2e-3);                          // the bounce is right, with friction too
        CHECK(std::abs(push.jt) <= h.mu * push.jn * 1.0001f);                       // inside the friction limit
        if (push.grips) CHECK_NEAR(slip, 0.0, 2e-3);                                // it grips: no sliding is left
        else {
            CHECK_NEAR(std::abs(push.jt), h.mu * push.jn, 1e-3 * push.jn + 1e-6);   // it slides: friction is at its limit,
            CHECK(slip * push.jt <= 1e-3f * push.jn);                               // and it points against the sliding
        }
        CHECK_NEAR(glm::length(momentum(a) + momentum(b) - momentum(h.a) - momentum(h.b)), 0.0, 1e-3);
        CHECK_NEAR(turning(a) + turning(b), turning(h.a) + turning(h.b), 2e-3);
    }
    CHECK(hits > 5000 && grips > 1000 && hits - grips > 1000);
}

// A second method for the push: raise the friction little by little from 0, always keeping the bounce right,
// until the point stops sliding or the friction reaches its limit.
TEST_CASE(push_agrees_with_a_search) {
    Random r;
    for (int i = 0; i < 2000; ++i) {
        Hits h = random(r);
        vec2 t(-h.n.y, h.n.x), u = velocityAt(h.b, h.p) - velocityAt(h.a, h.p);
        float un = glm::dot(u, h.n);
        if (un >= -0.1f) continue;
        auto slipAfter = [&](float jt, float& jn) {                // finds jn by trying two pushes, not from a formula
            auto gap = [&](float j, float& slip) {
                Body a = h.a, b = h.b;
                vec2 J = h.n * j + t * jt;
                pushAt(a, -J, h.p);
                pushAt(b, J, h.p);
                vec2 w = velocityAt(b, h.p) - velocityAt(a, h.p);
                slip = glm::dot(w, t);
                return glm::dot(w, h.n) + h.e * un;
            };
            float s, g0 = gap(0, s), g1 = gap(1, s);
            jn = g0 / (g0 - g1);
            gap(jn, s);
            return s;
        };
        float jn, start = slipAfter(0, jn), way = start > 0 ? -1.0f : 1.0f, lo = 0, hi = 100;
        for (int k = 0; k < 40; ++k) {
            float mid = 0.5f * (lo + hi), s = slipAfter(way * mid, jn);
            (s * start > 0 && mid < h.mu * jn ? lo : hi) = mid;
        }
        slipAfter(way * lo, jn);
        Push push = collide(h.a, h.b, h.p, h.n, h.e, h.mu);
        CHECK_NEAR(push.jt, way * lo, 1e-2 * (1 + std::abs(push.jt)));
        CHECK_NEAR(push.jn, jn, 1e-2 * (1 + push.jn));
    }
}

TEST_CASE(without_friction_no_hit_adds_energy) {
    Random r;
    for (int i = 0; i < 5000; ++i) {
        Hits h = random(r);
        float before = energy(h.a) + energy(h.b);
        Push push = collide(h.a, h.b, h.p, h.n, h.e, 0);
        CHECK(push.jt == 0);
        CHECK(energy(h.a) + energy(h.b) <= before * 1.0001f);
    }
}

TEST_CASE(friction_known_answers) {
    // A solid disc slides along the floor without spinning. If it grips, it ends up rolling at 2/3 of its speed.
    float m = 2, R = 0.5f;
    Body ground, disc{ { { 0, R }, { 3, -4 }, 1 / m }, 0, 0, 1 / discInertia(m, R) };
    Push p = collide(ground, disc, { 0, 0 }, { 0, 1 }, 0.5f, 1);
    CHECK(p.grips);
    CHECK_NEAR(disc.v.x, 2.0, 1e-5);
    CHECK_NEAR(disc.v.y, 2.0, 1e-5);
    CHECK_NEAR(disc.w, -4.0, 1e-5);                                 // rolling: v = -w R
    CHECK(ground.v == vec2(0) && ground.w == 0);

    // The same disc on a slick floor: jn = m (4 + 2) = 12, so friction takes 0.1 * 12 / m = 0.6 from its speed.
    disc = Body{ { { 0, R }, { 3, -4 }, 1 / m }, 0, 0, 1 / discInertia(m, R) };
    p = collide(ground, disc, { 0, 0 }, { 0, 1 }, 0.5f, 0.1f);
    CHECK(!p.grips);
    CHECK_NEAR(p.jn, 12.0, 1e-4);
    CHECK_NEAR(disc.v.x, 2.4, 1e-5);

    // A box dropped flat must not start to spin.
    Box ledge{ { 0, -1 }, { 5, 1 } }, crate{ { 1, 0.45f }, { 0.5f, 0.5f } };
    Body box{ { crate.c, { 0, -3 }, 1 }, 0, 0, 1 / boxInertia(1, crate.half) };
    auto c = contacts(ledge, crate);
    CHECK(c);
    if (!c) return;
    Body still{ { ledge.c, {}, 0 } };
    collide(still, box, meetingPoint(*c), c->hit.n, 0.5f, 0.5f);
    pushApart(still, box, c->hit);                                  // a Body is also a Mover
    CHECK_NEAR(box.w, 0.0, 1e-6);
    CHECK_NEAR(box.v.y, 1.5, 1e-5);
    CHECK_NEAR(box.x.y, 0.5, 1e-6);
}

TEST_CASE(bodies_that_can_only_turn_or_not_move_at_all) {
    Body wall, other;
    wall.w = 1;
    Push p = collide(wall, other, { 1, 0 }, { 0, 1 }, 1, 1);
    CHECK(p.jn == 0 && wall.w == 1);                                // two walls: nothing to do, and no 0 / 0

    Body door;                                                      // on a hinge: it turns, but its center stays
    door.invInertia = 2;
    door.w = -3;
    p = collide(other, door, { 0.6f, 0.8f }, { 0, 1 }, 0.5f, 0.3f);
    CHECK(p.jn > 0 && std::isfinite(door.w));
    CHECK_NEAR(door.w, 1.5, 1e-4);
}
