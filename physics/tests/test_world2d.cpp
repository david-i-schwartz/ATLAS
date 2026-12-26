#include "atlas/physics/world2d.h"
#include "atlas/test.h"
#include "random.h"
using namespace atlas::physics;
using glm::vec2;

namespace {
const float g = 9.81f, dt = 1.0f / 60;

// A floor whose top is at y = 0, and n crates in a stack, each one shifted a little farther.
World stack(int n, float shift = 0, float top = 10) {
    World w;
    w.solids.push_back(makeBox({ 0, -20 }, { 50, 20 }, 0));
    for (int k = 0; k < n; ++k) w.solids.push_back(makeBox({ k * shift, k + 0.5f }, { 0.5f, 0.5f }, k == n - 1 ? top : 10));
    return w;
}
void run(World& w, float seconds) { for (int i = 0; i < int(seconds / dt + 0.5f); ++i) w.step(dt); }
bool stands(const World& w, const World& start) {
    for (std::size_t i = 1; i < w.solids.size(); ++i)
        if (std::abs(w.solids[i].angle) > 0.35f || glm::length(w.solids[i].x - start.solids[i].x) > 0.5f) return false;
    return true;
}
float fastest(const World& w) {
    float f = 0;
    for (const Solid& s : w.solids) f = std::max(f, glm::length(s.v) + std::abs(s.w));
    return f;
}
float deepest(const World& w) {
    float d = 0;
    for (const Touch& c : w.touches) d = std::max(d, c.depth);
    return d;
}
} // namespace

TEST_CASE(five_crates_rest_and_each_level_holds_the_weight_above_it) {
    World w = stack(5), start = w;
    run(w, 4);
    CHECK(stands(w, start));
    CHECK(fastest(w) < 0.01f && deepest(w) < 0.01f);
    CHECK(w.touches.size() == 10);
    for (int level = 0; level < 5; ++level) {
        float force = 0;
        for (const Touch& c : w.touches) if (c.a == level) force += c.jn / dt;      // push / time = force
        CHECK_NEAR(force, (5 - level) * 10 * g, 1.0);
    }
}

TEST_CASE(a_leaning_stack_falls_when_its_weight_passes_the_edge) {
    // The crates above the lowest one have their center n * shift / 2 past it, and its edge is 0.5 away.
    for (int n : { 2, 3, 5 }) {
        World in = stack(n, 0.9f / n), out = stack(n, 1.1f / n), in0 = in, out0 = out;
        in.passes = out.passes = 50;
        // This close to the edge, five crates need the shorter step. At 60 steps a second they fall, and they do in the browser app too.
        for (int i = 0; i < 600; ++i) {
            in.step(1.0f / 120);
            out.step(1.0f / 120);
        }
        CHECK(stands(in, in0));
        CHECK(!stands(out, out0));
    }
}

TEST_CASE(remembered_pushes_and_more_passes_hold_heavier_stacks) {
    World warm = stack(5), cold = warm, start = warm;
    warm.passes = cold.passes = 6;
    for (int i = 0; i < 240; ++i) {
        warm.step(dt);
        for (Touch& c : cold.touches) c.jn = c.jt = 0;      // forget them
        cold.step(dt);
    }
    CHECK(fastest(warm) < 0.01f);
    CHECK(!stands(cold, start) || fastest(cold) > 0.05f);

    World few = stack(5, 0, 300), many = few, heavy = few;
    many.passes = 50;
    run(few, 4);
    run(many, 4);
    CHECK(!stands(few, heavy) && stands(many, heavy));
}

TEST_CASE(a_crate_on_a_slope_holds_or_slides) {
    float tilt = 0.4f;                                      // tan 0.4 = 0.423
    vec2 along(-std::cos(tilt), -std::sin(tilt)), up(-std::sin(tilt), std::cos(tilt));      // down the slope, and out of it
    auto slope = [&](float friction) {
        World w;
        w.friction = friction;
        w.solids = { makeBox(up * -1.0f, { 50, 1 }, 0, tilt), makeBox(up * 0.5f, { 0.5f, 0.5f }, 3, tilt) };
        return w;
    };
    World holds = slope(0.5f), slides = slope(0.2f);
    run(holds, 2);
    run(slides, 2);
    CHECK(glm::length(holds.solids[1].x - up * 0.5f) < 0.02f);
    float a = g * (std::sin(tilt) - 0.2f * std::cos(tilt));
    CHECK_NEAR(glm::dot(slides.solids[1].v, along), a * 2, 0.01 * a * 2);

    // A solid disc that rolls without sliding speeds up at 2/3 of g sin(tilt).
    World rolls = slope(0.5f);
    rolls.solids[1] = makeCircle(up * 0.5f, 0.5f, 3);
    run(rolls, 2);
    float roll = g * std::sin(tilt) * 2 / 3;
    CHECK_NEAR(glm::dot(rolls.solids[1].v, along), roll * 2, 0.01 * roll * 2);
    CHECK_NEAR(rolls.solids[1].w * 0.5f, roll * 2, 0.01 * roll * 2);
}

TEST_CASE(a_dropped_ball_bounces_once_and_then_rests) {
    World w = stack(0);
    w.solids.push_back(makeCircle({ 0, 1.5f }, 0.5f, 2));   // falls 1 m, so it lands at 4.43 m/s
    w.restitution = 0.5f;
    float down = 0, up = 0;
    for (int i = 0; i < 60; ++i) {
        float before = w.solids[1].v.y;
        w.step(dt);
        if (up == 0 && w.solids[1].v.y > 0) { up = w.solids[1].v.y; down = g * dt - before; }
    }
    CHECK_NEAR(down, std::sqrt(2 * g), g * dt);
    CHECK_NEAR(up, 0.5f * down, 1e-3);
    run(w, 4);
    CHECK(fastest(w) < 0.01f);
    CHECK_NEAR(w.solids[1].x.y, 0.5, 0.01);
}

// A second method: after many passes, the pushes must obey the rules of contact, whatever way they were found.
TEST_CASE(many_passes_obey_the_rules_of_contact) {
    Random r;
    int points = 0, sliding = 0;
    for (int trial = 0; trial < 60; ++trial) {
        World w = stack(0);
        w.friction = r(0.05f, 0.8f);
        for (int k = 0; k < 6; ++k) {
            vec2 x(r(-1.2f, 1.2f), 0.6f + 0.8f * k);
            if (k % 3 == 2) w.solids.push_back(makeCircle(x, r(0.2f, 0.5f), r(1, 5)));
            else w.solids.push_back(makeBox(x, { r(0.2f, 0.6f), r(0.2f, 0.6f) }, r(1, 5), r(-3, 3)));
        }
        run(w, r(0.5f, 1.5f));
        w.passes = 1000;
        World before = w;
        w.step(dt);
        std::vector<vec2> change(w.solids.size(), vec2(0));
        for (const Touch& c : w.touches) {
            ++points;
            auto at = [&](int i) {                          // positions have moved since, but the point has not
                Solid s = w.solids[i];
                s.x -= s.v * dt;
                return velocityAt(s, c.p);
            };
            vec2 u = at(c.b) - at(c.a);
            float vn = glm::dot(u, c.n), vt = glm::dot(u, c.t()), limit = w.friction * c.jn;
            CHECK(c.jn >= 0);                                                   // it pushes and never pulls
            CHECK(vn >= c.want - 5e-3f);                                        // nothing sinks in
            CHECK(c.jn < 1e-3f || vn <= c.want + 5e-3f);                        // it pushes no more than it needs to
            CHECK(std::abs(c.jt) <= limit * 1.001f + 1e-5f);                    // friction has a limit,
            if (std::abs(vt) > 5e-3f && c.jn > 1e-3f) {                         // and where a point slides,
                ++sliding;
                CHECK(vt * c.jt < 0 && std::abs(c.jt) >= limit * 0.99f - 1e-4f);    // it is at the limit, against the sliding
            }
            change[c.a] -= c.n * c.jn + c.t() * c.jt;
            change[c.b] += c.n * c.jn + c.t() * c.jt;
        }
        for (std::size_t i = 1; i < w.solids.size(); ++i) {                     // and Newton's second law holds for each solid
            const Solid &s = w.solids[i], &s0 = before.solids[i];
            CHECK_NEAR(glm::length(s.v - s0.v - w.gravity * dt - change[i] * s.invMass), 0.0, 2e-3);
        }
    }
    CHECK(points > 300 && sliding > 10);
}

TEST_CASE(world_edge_cases) {
    World empty;
    empty.step(dt);
    World w;
    w.solids = { makeBox({ 0, 0 }, { 1, 1 }, 0), makeBox({ 0.5f, 0 }, { 1, 1 }, 0) };      // two walls that overlap
    w.step(dt);
    CHECK(w.touches.empty() && w.solids[1].x == vec2(0.5f, 0));

    w.solids = { makeCircle({ 0, 0 }, 1, 1), makeCircle({ 0, 0 }, 1, 1) };                  // one center: they still come apart
    w.gravity = {};
    run(w, 3);
    CHECK(glm::length(w.solids[1].x - w.solids[0].x) > 1.9f);
    CHECK_NEAR(glm::length(w.solids[1].x + w.solids[0].x), 0.0, 1e-4);
}
