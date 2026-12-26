// Fast solids and big worlds: World and World3 must miss nothing, however fast or many the solids are.
#include "atlas/physics/world3d.h"
#include "atlas/test.h"
#include "random.h"
using namespace atlas::physics;
using glm::vec2;
using glm::vec3;

namespace {
const float dt = 1.0f / 60;
glm::quat turnedAny(Random& r) { return glm::normalize(glm::quat(r(-1, 1), r(-1, 1), r(-1, 1), r(0.1f, 1))); }

// Which pairs touch? The slow way, for the comparison.
template <class W> std::vector<Pair> allTouching(const W& w) {
    std::vector<Pair> pairs;
    for (int i = 0; i < int(w.solids.size()); ++i)
        for (int j = i + 1; j < int(w.solids.size()); ++j) {
            const auto &a = w.solids[i], &b = w.solids[j];
            if (a.invMass + b.invMass == 0.0f) continue;
            if constexpr (std::is_same<W, World>::value) { if (contacts(a, b)) pairs.push_back({ i, j }); }
            else if (contacts(Box3{ a.x, a.half, a.q }, Box3{ b.x, b.half, b.q })) pairs.push_back({ i, j });
        }
    return pairs;
}
template <class W> std::vector<Pair> found(const W& w) {
    std::vector<Pair> pairs;
    for (const auto& c : w.touches) if (pairs.empty() || pairs.back() != Pair(c.a, c.b)) pairs.push_back({ c.a, c.b });
    return pairs;
}
} // namespace

TEST_CASE(bullets_stop_at_a_thin_wall) {
    Random r;
    int through = 0;
    for (int i = 0; i < 300; ++i) {
        for (bool look : { true, false }) {
            World w;
            w.gravity = {};
            w.friction = 0;
            w.lookAhead = look;
            w.restitution = 0.5f;
            float speed = std::pow(10.0f, r(1, 3.3f)), size = r(0.01f, 0.2f);
            w.solids = { makeBox({ 0, 0 }, { 0.02f, 3 }, 0), i % 2 ? makeCircle({ r(-8, -4), r(-1, 1) }, size, 1) : makeBox({ r(-8, -4), r(-1, 1) }, { size, r(0.01f, 0.2f) }, 1, r(-3, 3)) };
            w.solids[1].v = { speed, 0 };
            if (i % 4 == 0) w.solids[1].w = r(-20, 20);
            float farthest = -9;
            for (int k = 0; k < int(9 / speed / dt) + 30; ++k) {
                w.step(dt);
                if (std::abs(w.solids[1].x.y) < 3) farthest = std::max(farthest, w.solids[1].x.x);      // it may go around the end
            }
            if (!look) { through += farthest > 0; continue; }
            CHECK(farthest < 0);
            if (i % 2) CHECK_NEAR(w.solids[1].v.x / speed, -0.5, 1e-3);     // and the bounce is the whole bounce
            CHECK(w.solids[1].v.x < 0.3f * speed);
        }
    }
    CHECK(through > 100);                           // without the second look, many get through
}

TEST_CASE(bullets3_stop_at_a_thin_wall) {
    Random r;
    int through = 0;
    for (int i = 0; i < 200; ++i) {
        for (bool look : { true, false }) {
            World3 w;
            w.gravity = vec3(0);
            w.lookAhead = look;
            float speed = std::pow(10.0f, r(1, 3.3f));
            w.solids = { makeBox3(vec3(0), { 0.02f, 3, 3 }, 0), makeBox3({ r(-8, -4), r(-1, 1), r(-1, 1) }, { r(0.01f, 0.2f), r(0.01f, 0.2f), r(0.01f, 0.2f) }, 1, turnedAny(r)) };
            w.solids[1].v = { speed, 0, 0 };
            w.solids[1].w = { r(-9, 9), r(-9, 9), r(-9, 9) };
            float farthest = -9;
            for (int k = 0; k < int(9 / speed / dt) + 30; ++k) {
                w.step(dt);
                vec3 x = w.solids[1].x;
                if (std::abs(x.y) < 3 && std::abs(x.z) < 3) farthest = std::max(farthest, x.x);
            }
            if (look) CHECK(farthest < 0); else through += farthest > 0;
        }
    }
    CHECK(through > 80);
}

TEST_CASE(two_bullets_meet) {
    // Equal balls that bounce fully trade their velocities. At 1,000 m/s each, they pass 33 m of each other in a step.
    World w;
    w.gravity = {};
    w.friction = 0;
    w.restitution = 1;
    w.solids = { makeCircle({ -7, 0 }, 0.05f, 2), makeCircle({ 5, 0 }, 0.05f, 2) };
    w.solids[0].v = { 1000, 0 };
    w.solids[1].v = { -800, 0 };
    for (int i = 0; i < 5; ++i) w.step(dt);
    CHECK(w.solids[0].x.x < w.solids[1].x.x);
    CHECK_NEAR(w.solids[0].v.x, -800, 0.1);
    CHECK_NEAR(w.solids[1].v.x, 1000, 0.1);

    World3 w3;                                      // a dart hits a heavy crate that floats, off center, and momentum is kept
    w3.gravity = vec3(0);
    w3.solids = { makeBox3({ -6, 0.3f, 0.2f }, { 0.1f, 0.01f, 0.01f }, 0.1f), makeBox3(vec3(0), vec3(0.5f), 20) };
    w3.solids[0].v = { 500, 0, 0 };
    for (int i = 0; i < 5; ++i) w3.step(dt);
    vec3 P(0);
    for (const Solid3& s : w3.solids) P += s.v / s.invMass;
    CHECK(glm::length(P - vec3(50, 0, 0)) < 1e-2f);
    CHECK(w3.solids[1].v.x > 1 && w3.solids[0].x.x < w3.solids[1].x.x);
}

TEST_CASE(a_fast_crate_slides_over_tiles) {
    // Looking ahead must not catch on the seams between tiles, and it must not slow anything that hits nothing.
    World w;
    w.friction = 0;
    for (int i = 0; i < 60; ++i) w.solids.push_back(makeBox({ i, -0.5f }, { 0.5f, 0.5f }, 0));
    w.solids.push_back(makeBox({ 1, 0.2f }, { 0.2f, 0.2f }, 5));
    for (int i = 0; i < 60; ++i) w.step(dt);        // settle
    w.solids[60].v.x = 40;
    for (int i = 0; i < 60; ++i) w.step(dt);
    CHECK_NEAR(w.solids[60].x.x, 41, 0.1);
    CHECK(std::abs(w.solids[60].angle) < 0.02f);

    World3 w3;
    w3.friction = 0;
    for (int i = 0; i < 60; ++i) w3.solids.push_back(makeBox3({ i, -0.5f, 0 }, vec3(0.5f), 0));
    w3.solids.push_back(makeBox3({ 1, 0.2f, 0 }, vec3(0.2f), 5));
    for (int i = 0; i < 60; ++i) w3.step(dt);
    w3.solids[60].v.x = 40;
    for (int i = 0; i < 60; ++i) w3.step(dt);
    CHECK_NEAR(w3.solids[60].x.x, 41, 0.1);
}

TEST_CASE(a_big_pile_finds_every_touch) {
    Random r;
    World w;
    w.solids.push_back(makeBox({ 0, -5 }, { 50, 5 }, 0));
    for (int i = 0; i < 300; ++i) {
        vec2 at(r(-8, 8), r(0.5f, 12));
        w.solids.push_back(i % 2 ? makeCircle(at, r(0.1f, 0.5f), 1) : makeBox(at, { r(0.1f, 0.5f), r(0.1f, 0.5f) }, 1, r(-3, 3)));
    }
    World3 w3;
    w3.solids.push_back(makeBox3({ 0, -5, 0 }, { 50, 5, 50 }, 0));
    for (int i = 0; i < 150; ++i) w3.solids.push_back(makeBox3({ r(-2, 2), r(0.5f, 6), r(-2, 2) }, { r(0.1f, 0.5f), r(0.1f, 0.5f), r(0.1f, 0.5f) }, 1, turnedAny(r)));
    std::size_t seen = 0;
    for (int i = 0; i < 60; ++i) {
        std::vector<Pair> want = i % 6 ? std::vector<Pair>() : allTouching(w), want3 = i % 6 ? std::vector<Pair>() : allTouching(w3);
        w.step(dt);
        w3.step(dt);
        if (i % 6) continue;
        CHECK(found(w) == want);
        CHECK(found(w3) == want3);
        seen += want.size() + want3.size();
    }
    CHECK(seen > 3000);
}
