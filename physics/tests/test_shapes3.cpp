// Capsules, balls, and hulls in World3, and where they touch.
#include "atlas/physics/world3d.h"
#include "atlas/test.h"
#include "random.h"
using namespace atlas::physics;
using glm::vec3;
using glm::quat;

namespace {
const float g = 9.81f, dt = 1.0f / 120, PI = 3.14159265f;

World3 onFloor(const std::vector<Solid3>& solids) {
    World3 w;
    w.solids.push_back(makeBox3({ 0, -5, 0 }, { 20, 5, 20 }, 0));
    for (const Solid3& s : solids) w.solids.push_back(s);
    return w;
}
void run(World3& w, float seconds) { for (int i = 0; i < int(seconds / dt + 0.5f); ++i) w.step(dt); }
float fastest(const World3& w) {
    float f = 0;
    for (const Solid3& s : w.solids) f = std::max(f, glm::length(s.v) + glm::length(s.w));
    return f;
}
std::vector<vec3> cornersOf(const Box3& b) {
    std::vector<vec3> pts;
    for (int k = 0; k < 8; ++k) pts.push_back(b.c + b.q * (b.half * vec3(k & 1 ? 1 : -1, k & 2 ? 1 : -1, k & 4 ? 1 : -1)));
    return pts;
}
std::vector<vec3> prism(int sides, float r, float h) {      // stands on y = 0
    std::vector<vec3> pts;
    for (int k = 0; k < sides; ++k) for (float y : { 0.0f, h }) pts.push_back({ r * std::cos(2 * PI * k / sides), y, r * std::sin(2 * PI * k / sides) });
    return pts;
}
template <class S> float gap(vec3 p, const S& s) {           // from p to the shape, 0 inside
    Closest<vec3> c = closestConvex(Segment<vec3>{ p, p }, s);
    return glm::length(c.a - c.b);
}
vec3 someWay(Random& r) { return glm::normalize(vec3(r(-1, 1), r(-1, 1), r(-1, 1)) + vec3(0.001f, 0, 0)); }
quat someTurn(Random& r) { return glm::angleAxis(r(-3, 3), someWay(r)); }
} // namespace

TEST_CASE(moments_of_capsules_and_hulls_match_known_ones) {
    vec3 ball = capsuleMoments(3, 0, 2);
    CHECK_NEAR(glm::length(ball - vec3(0.4f * 3 * 4)), 0.0, 1e-4);                  // a solid ball: 2/5 m r^2
    vec3 rod = capsuleMoments(3, 2, 0.001f);
    CHECK_NEAR(rod.x, 3 * 16 / 12.0, 0.01);                                         // a thin rod: m L^2 / 12
    // A capsule against a hull of many of its points.
    std::vector<vec3> pts;
    for (int i = 0; i <= 12; ++i) for (int k = 0; k < 40; ++k) for (float s : { -1.0f, 1.0f }) {
        float up = 0.5f * PI * i / 12, turn = 2 * PI * k / 40;
        pts.push_back({ 0.5f * std::cos(up) * std::cos(turn), s * (0.8f + 0.5f * std::sin(up)), 0.5f * std::cos(up) * std::sin(turn) });
    }
    HullMass m = massOf(hull(pts), 2);
    vec3 want = capsuleMoments(2, 0.8f, 0.5f);
    CHECK_NEAR(m.volume, PI * 0.25 * (1.6 + 4.0 / 3 * 0.5), 0.03);
    float lo = std::min(m.moments.x, std::min(m.moments.y, m.moments.z)), hi = std::max(m.moments.x, std::max(m.moments.y, m.moments.z));
    CHECK(std::abs(lo / want.y - 1) < 0.02f && std::abs(hi / want.x - 1) < 0.02f);

    Random r;
    for (int i = 0; i < 200; ++i) {                                                 // a hull of a turned box's corners
        Box3 b{ vec3(r(-5, 5), r(-5, 5), r(-5, 5)), vec3(r(0.2f, 1), r(0.2f, 1), r(0.2f, 1)), someTurn(r) };
        Solid3 s = makeHull3(cornersOf(b), 4), box = makeBox3(b.c, b.half, 4, b.q);
        CHECK_NEAR(glm::length(s.x - b.c), 0.0, 1e-4);
        glm::mat3 off = worldInvInertia(s) - worldInvInertia(box);
        float most = 0;
        for (int k = 0; k < 3; ++k) most = std::max(most, glm::length(off[k]));
        CHECK(most < 1e-3f * (box.invMoments.x + box.invMoments.y + box.invMoments.z));
        CHECK_NEAR(thinnest(s), thinnest(box), 1e-4);
        CHECK_NEAR(widest(s), widest(box), 1e-4);
    }
}

TEST_CASE(a_hull_of_a_boxs_corners_touches_as_the_box_does) {
    Random r;
    int hits = 0, whole = 0;
    for (int i = 0; i < 4000; ++i) {
        Box3 a{ vec3(0), vec3(r(0.3f, 1), r(0.3f, 1), r(0.3f, 1)), someTurn(r) };
        Box3 b{ someWay(r) * r(0.6f, 2), vec3(r(0.3f, 1), r(0.3f, 1), r(0.3f, 1)), i % 2 ? a.q : someTurn(r) };
        std::optional<Contacts3> box = contacts(a, b), hulls = contacts(hull(cornersOf(a)), hull(cornersOf(b))), mixed = contacts(a, hull(cornersOf(b)));
        if (box && box->hit.depth < 0.002f) continue;                               // too close to call
        CHECK(bool(box) == bool(hulls) && bool(box) == bool(mixed));
        if (!box || !hulls || !mixed) continue;
        ++hits;
        CHECK(std::abs(hulls->hit.depth - box->hit.depth) < 0.06f * box->hit.depth + 0.004f);
        CHECK(std::abs(mixed->hit.depth - box->hit.depth) < 0.06f * box->hit.depth + 0.004f);
        whole += glm::dot(hulls->hit.n, box->hit.n) > 0.999f && hulls->at.size() == box->at.size();
    }
    CHECK(hits > 1000 && whole > hits * 9 / 10);
}

TEST_CASE(contact_points_of_every_pair_are_in_both_shapes_and_the_way_out_works) {
    Random r;
    int hits = 0, light = 0, full = 0;
    auto check = [&](const auto& a, const auto& b) {
        std::optional<Contacts3> c = contacts(a, b);
        std::optional<Contacts3> back = contacts(b, a);
        CHECK(bool(c) == bool(back) || c.value_or(back.value_or(Contacts3{})).hit.depth < 1e-3f);
        if (!c || !back) return;
        ++hits;
        CHECK_NEAR(c->hit.depth, back->hit.depth, 0.004 + 0.06 * c->hit.depth);
        CHECK(!c->at.empty());
        float deepest = 0;
        for (const Contact3& p : c->at) {
            deepest = std::max(deepest, p.depth);
            CHECK(p.depth >= 0 && p.depth <= c->hit.depth + 0.002f);
            float slack = p.depth + 0.004f;
            CHECK(gap(p.p, a) < slack && gap(p.p, b) < slack);
        }
        auto apart = b;
        detail::shift(apart, c->hit.n * (c->hit.depth + 0.003f));
        CHECK(!overlap(a, apart));
        if (c->hit.depth > 0.05f) return;
        ++light;
        full += deepest > c->hit.depth - 0.002f;        // or else the deepest point is past the edge of the other's side
    };
    for (int i = 0; i < 1500; ++i) {
        vec3 c = someWay(r) * r(0.3f, 1.8f), u = someWay(r) * r(0, 0.8f), v = someWay(r) * r(0, 0.8f);
        Capsule3 ca{ -u, u, r(0.2f, 0.6f) }, cb{ c - v, c + v, r(0.2f, 0.6f) };
        Box3 box{ vec3(0), vec3(r(0.3f, 0.8f), r(0.3f, 0.8f), r(0.3f, 0.8f)), someTurn(r) };
        std::vector<vec3> pa, pb;
        for (int k = 0; k < 12; ++k) { pa.push_back(someWay(r) * 0.8f); pb.push_back(c + someWay(r) * 0.8f); }
        Hull ha = hull(pa), hb = hull(pb);
        check(ca, cb);
        check(box, cb);
        check(ha, cb);
        check(ha, hb);
        check(box, hb);
    }
    CHECK(hits > 2500 && full > light * 95 / 100);
}

TEST_CASE(a_capsule_rests_on_two_points_and_a_barrel_on_its_whole_end) {
    std::optional<Contacts3> lying = contacts(Box3{ { 0, -1, 0 }, { 5, 1, 5 } }, Capsule3{ { -1, 0.49f, 0 }, { 1, 0.49f, 0 }, 0.5f });
    CHECK(lying && lying->at.size() == 2);
    std::optional<Contacts3> side = contacts(Capsule3{ { -1, 0, 0 }, { 1, 0, 0 }, 0.5f }, Capsule3{ { 0, 0.99f, 0 }, { 3, 0.99f, 0 }, 0.5f });
    CHECK(side && side->at.size() == 2);
    if (side) for (const Contact3& p : side->at) CHECK(p.p.x > -1e-4f && p.p.x < 1.0001f);
    std::optional<Contacts3> crossed = contacts(Capsule3{ { -1, 0, 0 }, { 1, 0, 0 }, 0.5f }, Capsule3{ { 0.3f, 0.99f, -1 }, { 0.3f, 0.99f, 1 }, 0.5f });
    CHECK(crossed && crossed->at.size() == 1);
    if (crossed) CHECK_NEAR(glm::length(crossed->at[0].p - vec3(0.3f, 0.495f, 0)), 0.0, 1e-3);
    std::optional<Contacts3> barrel = contacts(Box3{ { 0, -0.999f, 0 }, { 5, 1, 5 } }, hull(prism(8, 0.5f, 1)));
    CHECK(barrel && barrel->at.size() == 8);
}

TEST_CASE(capsules_and_hulls_rest_and_stack) {
    std::vector<vec3> can = prism(8, 0.5f, 1);
    std::vector<Solid3> solids;
    for (int k = 0; k < 4; ++k) {                                                   // four cans in a tower
        std::vector<vec3> pts = can;
        for (vec3& p : pts) p.y += float(k);
        solids.push_back(makeHull3(pts, 10));
    }
    solids.push_back(makeCapsule3({ 3, 0.4f, -0.8f }, { 3, 0.4f, 0.8f }, 0.4f, 10));  // a log
    solids.push_back(makeBall3({ -3, 0.5f, 0 }, 0.5f, 10));
    solids.push_back(makeHull3({ { 6, 0, 0 }, { 7, 0, 0 }, { 6, 0, 1 }, { 6.2f, 1, 0.2f } }, 10));
    solids.push_back(makeBox3({ 0, 4.25f, 0 }, { 0.4f, 0.25f, 0.4f }, 10));           // a box on top of the cans
    World3 w = onFloor(solids), start = w;
    run(w, 4);
    CHECK(fastest(w) < 0.02f);
    for (std::size_t i = 0; i < w.solids.size(); ++i) CHECK(glm::length(w.solids[i].x - start.solids[i].x) < 0.03f);
    float force = 0;
    for (const Touch3& c : w.touches) if (c.a == 0) force += c.jn / dt;
    CHECK_NEAR(force, 80 * g, 5.0);
}

TEST_CASE(a_ball_that_slides_starts_to_roll) {
    World3 w = onFloor({ makeBall3({ -10, 0.5f, 0 }, 0.5f, 3) });
    w.friction = 0.3f;
    w.solids[1].v = { 7, 0, 0 };
    run(w, 1.5f);
    // Friction takes 2/7 of the speed, whatever its strength, and then the ball rolls: v = w r.
    CHECK_NEAR(w.solids[1].v.x, 5.0, 0.05);
    CHECK_NEAR(w.solids[1].w.z, -10.0, 0.1);

    // Down a slope, a ball that rolls speeds up at 5/7 of g sin(angle).
    float angle = 0.3f;
    World3 hill;
    hill.friction = 0.8f;
    quat tilt = glm::angleAxis(-angle, vec3(0, 0, 1));
    hill.solids.push_back(makeBox3(tilt * vec3(0, -1, 0), { 30, 1, 5 }, 0, tilt));
    hill.solids.push_back(makeBall3(tilt * vec3(-10, 0.5f, 0), 0.5f, 3));
    run(hill, 1.5f);
    CHECK_NEAR(glm::length(hill.solids[1].v), 5.0 / 7 * g * std::sin(angle) * 1.5, 0.06);
}

TEST_CASE(a_pile_of_mixed_shapes_keeps_its_momentum_and_settles) {
    Random r;
    std::vector<Solid3> solids;
    for (int i = 0; i < 24; ++i) {
        vec3 c(r(-1, 1), 1 + 0.9f * i, r(-1, 1)), u = someWay(r) * 0.4f;
        if (i % 4 == 0) solids.push_back(makeCapsule3(c - u, c + u, 0.3f, 2));
        if (i % 4 == 1) solids.push_back(makeBox3(c, vec3(0.4f, 0.3f, 0.35f), 2, someTurn(r)));
        if (i % 4 == 2) solids.push_back(makeBall3(c, 0.4f, 2));
        if (i % 4 == 3) {
            std::vector<vec3> pts;
            for (int k = 0; k < 14; ++k) pts.push_back(c + someWay(r) * 0.5f);
            solids.push_back(makeHull3(pts, 2));
        }
    }
    World3 pile = onFloor(solids);
    run(pile, 6);
    for (std::size_t i = 1; i < pile.solids.size(); ++i) {
        const Solid3& s = pile.solids[i];
        if (std::max(std::abs(s.x.x), std::abs(s.x.z)) > 19) continue;              // a ball can roll off the floor
        CHECK(bounds(s).lo.y > -0.05f && std::abs(s.v.y) < 0.5f);
    }

    // With no gravity and no floor, what one gets the other loses.
    World3 space;
    space.gravity = vec3(0);
    for (Solid3 s : solids) { s.x *= vec3(1, 0.3f, 1); s.v = -s.x; space.solids.push_back(s); }
    auto totals = [&] {
        vec3 p(0), L(0);
        for (const Solid3& s : space.solids) { vec3 mv = s.v / s.invMass; p += mv; L += glm::cross(s.x, mv) + s.q * (glm::conjugate(s.q) * s.w / s.invMoments); }
        return std::pair<vec3, vec3>(p, L);
    };
    std::pair<vec3, vec3> before = totals();
    std::size_t most = 0;
    for (int i = 0; i < 120; ++i) { space.step(dt); most = std::max(most, space.touches.size()); }
    std::pair<vec3, vec3> after = totals();
    CHECK(most > 10);
    CHECK(glm::length(after.first - before.first) < 0.05f);
    CHECK(glm::length(after.second - before.second) < 0.02f * (1 + glm::length(before.first) * 5));
}

TEST_CASE(a_fast_capsule_or_hull_does_not_pass_through_a_thin_wall) {
    Random r;
    int through = 0;
    for (int i = 0; i < 300; ++i) {
        World3 w;
        w.gravity = vec3(0);
        w.solids.push_back(makeBox3(vec3(0), { 0.02f, 4, 4 }, 0));
        vec3 c(-3, r(-1, 1), r(-1, 1)), u = someWay(r) * 0.2f;
        std::vector<vec3> pts;
        for (int k = 0; k < 10; ++k) pts.push_back(c + someWay(r) * 0.2f);
        w.solids.push_back(i % 3 == 0 ? makeCapsule3(c - u, c + u, 0.05f, 1) : i % 3 == 1 ? makeBall3(c, 0.05f, 1) : makeHull3(pts, 1));
        w.solids[1].v = { r(50, 300), 0, 0 };
        w.solids[1].w = someWay(r) * r(0, 20);
        run(w, 0.1f);
        through += w.solids[1].x.x > 0;
    }
    CHECK(through == 0);
}
