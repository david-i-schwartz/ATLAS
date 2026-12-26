#include "atlas/physics/world3d.h"
#include "atlas/test.h"
#include "random.h"
using namespace atlas::physics;
using glm::vec3;
using glm::quat;

namespace {
const float g = 9.81f, dt = 1.0f / 120;

World3 stack(int n, float shift = 0) {
    World3 w;
    w.solids.push_back(makeBox3({ 0, -5, 0 }, { 20, 5, 20 }, 0));
    for (int k = 0; k < n; ++k) w.solids.push_back(makeBox3({ k * shift, k + 0.5f, 0 }, vec3(0.5f), 10));
    return w;
}
void run(World3& w, float seconds) { for (int i = 0; i < int(seconds / dt + 0.5f); ++i) w.step(dt); }
float fastest(const World3& w) {
    float f = 0;
    for (const Solid3& s : w.solids) f = std::max(f, glm::length(s.v) + glm::length(s.w));
    return f;
}
float moved(const World3& w, const World3& start) {
    float d = 0;
    for (std::size_t i = 0; i < w.solids.size(); ++i) d = std::max(d, glm::length(w.solids[i].x - start.solids[i].x));
    return d;
}
} // namespace

TEST_CASE(a_stack3_rests_and_each_level_holds_the_weight_above_it) {
    World3 w = stack(4), start = w;
    run(w, 4);
    CHECK(moved(w, start) < 0.03f && fastest(w) < 0.01f);
    CHECK(w.touches.size() >= 16 && w.touches.size() <= 32);       // 4 corners a level, or more once a crate has turned a hair
    for (int level = 0; level < 4; ++level) {
        float force = 0;
        for (const Touch3& c : w.touches) if (c.a == level) force += c.jn / dt;
        CHECK_NEAR(force, (4 - level) * 10 * g, 1.0);
    }
    World3 in = stack(3, 0.9f / 3), out = stack(3, 1.1f / 3), in0 = in, out0 = out;     // see the same test in 2D
    in.passes = out.passes = 50;
    run(in, 4);
    run(out, 4);
    CHECK(moved(in, in0) < 0.05f && moved(out, out0) > 0.5f);
}

TEST_CASE(friction3_is_the_same_in_every_direction) {
    for (int k = 0; k < 8; ++k) {
        World3 w = stack(1);
        w.friction = 0.3f;
        float t = 0.8f * k;
        vec3 way(std::cos(t), 0, std::sin(t));
        w.solids[1] = makeBox3({ 0, 0.1f, 0 }, { 0.5f, 0.1f, 0.5f }, 5);
        w.solids[1].v = way * 4.0f;
        run(w, 0.5f);
        CHECK_NEAR(glm::length(w.solids[1].v - way * (4 - 0.3f * g * 0.5f)), 0.0, 0.05);      // slows down by mu g
        run(w, 2);
        CHECK(fastest(w) < 0.01f);
        CHECK_NEAR(glm::length(w.solids[1].x - vec3(0, 0.1f, 0) - way * (16 / (2 * 0.3f * g))), 0.0, 0.05);  // v^2 / (2 mu g)
    }
}

TEST_CASE(a_dropped_box3_bounces) {
    World3 w = stack(0);
    w.solids.push_back(makeBox3({ 0, 1.5f, 0 }, vec3(0.5f), 2));
    w.restitution = 0.5f;
    float down = 0, up = 0;
    for (int i = 0; i < 100 && up == 0; ++i) {
        down = g * dt - w.solids[1].v.y;
        w.step(dt);
        if (w.solids[1].v.y > 0) up = w.solids[1].v.y;
    }
    CHECK_NEAR(down, std::sqrt(2 * g), 2 * g * dt);
    CHECK_NEAR(up, 0.5f * down, 1e-2);
    CHECK(glm::length(w.solids[1].w) < 1e-3f);
    run(w, 4);
    CHECK(fastest(w) < 0.01f);
}

// A second method: after many passes, the pushes must obey the rules of contact, whatever way they were found.
TEST_CASE(many_passes3_obey_the_rules_of_contact) {
    Random r;
    int points = 0, sliding = 0;
    for (int trial = 0; trial < 15; ++trial) {
        World3 w = stack(0);
        w.friction = r(0.05f, 0.8f);
        for (int k = 0; k < 4; ++k) {
            quat q = glm::normalize(quat(r(0.2f, 1), r(-1, 1), r(-1, 1), r(-1, 1)));
            w.solids.push_back(makeBox3({ r(-0.6f, 0.6f), 0.8f + 0.9f * k, r(-0.6f, 0.6f) }, { r(0.2f, 0.6f), r(0.2f, 0.6f), r(0.2f, 0.6f) }, r(1, 5), q));
        }
        run(w, r(0.5f, 1.2f));
        w.passes = 800;
        World3 before = w;
        w.step(dt);

        // The speeds just after the pushes, worked out again from the pushes alone.
        std::vector<Solid3> now = before.solids;
        for (std::size_t i = 1; i < now.size(); ++i) now[i].v += w.gravity * dt;
        for (const Touch3& c : w.touches) {
            vec3 J = c.n * c.jn + c.t * c.jt.x + c.u * c.jt.y;
            now[c.a].v -= J * now[c.a].invMass;
            now[c.b].v += J * now[c.b].invMass;
            now[c.a].w -= worldInvInertia(now[c.a]) * glm::cross(c.p - now[c.a].x, J);
            now[c.b].w += worldInvInertia(now[c.b]) * glm::cross(c.p - now[c.b].x, J);
        }
        for (std::size_t i = 1; i < now.size(); ++i) CHECK_NEAR(glm::length(now[i].v - w.solids[i].v), 0.0, 2e-3);
        for (const Touch3& c : w.touches) {
            ++points;
            vec3 v = velocityAt(now[c.b], c.p) - velocityAt(now[c.a], c.p);
            float vn = glm::dot(v, c.n), limit = w.friction * c.jn, size = glm::length(c.jt);
            glm::vec2 slip(glm::dot(v, c.t), glm::dot(v, c.u));
            CHECK(c.jn >= 0);                                               // it pushes and never pulls
            CHECK(vn >= c.want - 1e-2f);                                    // nothing sinks in
            CHECK(c.jn < 1e-3f || vn <= c.want + 1e-2f);                    // it pushes no more than it needs to
            CHECK(size <= limit * 1.001f + 1e-5f);                          // friction has a limit,
            if (glm::length(slip) > 2e-2f && c.jn > 1e-2f) {                // and where a point slides,
                ++sliding;
                CHECK(size >= 0.99f * limit - 1e-4f);                       // it is at the limit,
                CHECK(glm::dot(slip, c.jt) < -0.98f * glm::length(slip) * size);    // straight against the sliding
            }
        }
    }
    CHECK(points > 100 && sliding > 10);
}

// With no floor and no gravity, a hit must keep the total momentum and the total angular momentum.
TEST_CASE(free_boxes3_keep_their_momentum) {
    Random r;
    int hits = 0;
    for (int trial = 0; trial < 60; ++trial) {
        World3 w;
        w.gravity = vec3(0);
        w.restitution = r(0, 1);
        for (float side : { -1.0f, 1.0f }) {
            Solid3 s = makeBox3({ side * 1.2f, r(-0.4f, 0.4f), r(-0.4f, 0.4f) }, { r(0.2f, 0.6f), r(0.2f, 0.6f), r(0.2f, 0.6f) }, r(1, 9),
                                glm::normalize(quat(r(0.2f, 1), r(-1, 1), r(-1, 1), r(-1, 1))));
            s.v = { -side * r(1, 4), 0, 0 };
            s.w = { r(-3, 3), r(-3, 3), r(-3, 3) };
            w.solids.push_back(s);
        }
        auto total = [&](vec3& P, vec3& L) {
            P = L = vec3(0);
            for (const Solid3& s : w.solids) {
                P += s.v / s.invMass;
                L += glm::cross(s.x, s.v / s.invMass) + angularMomentum(s);
            }
        };
        vec3 P0, L0, P, L;
        total(P0, L0);
        bool hit = false;
        for (int i = 0; i < 120; ++i) { w.step(dt); hit = hit || !w.touches.empty(); }
        total(P, L);
        hits += hit;
        CHECK_NEAR(glm::length(P - P0), 0.0, 1e-3);
        CHECK_NEAR(glm::length(L - L0), 0.0, 5e-3);
    }
    CHECK(hits > 30);
}
