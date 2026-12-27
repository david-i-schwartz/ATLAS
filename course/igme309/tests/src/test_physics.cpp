#include "test.h"
#include "integrators.h"
#include "sat.h"
#include "quadtree.h"
#include "transform2d.h"   // for igme::nearly

static float orbitEnergy(const igme::Body2& b, float GM) { return 0.5f * glm::dot(b.v, b.v) - GM / glm::length(b.p); }

TEST_CASE(all_integrators_match_closed_form_for_constant_acceleration) {
    auto g = [](glm::vec2) { return glm::vec2(0, 9.8f); };
    for (igme::Integrator k : { igme::Integrator::Euler, igme::Integrator::SemiImplicit, igme::Integrator::Verlet, igme::Integrator::RK4 }) {
        igme::Body2 b; b.p = { 0, 0 }; b.v = { 3, -20 };
        float h = 1.f / 120, t = 0;
        for (int i = 0; i < 240; i++) { igme::step(k, b, h, g); t += h; }
        float yExact = -20 * t + 0.5f * 9.8f * t * t;
        float tol = (k == igme::Integrator::Euler || k == igme::Integrator::SemiImplicit) ? 0.2f : 1e-3f;   // Eulers: first order. Verlet and RK4: exact here, up to float roundoff
        CHECK_NEAR(b.p.y, yExact, tol); CHECK_NEAR(b.p.x, 3 * t, 1e-3f);
    }
}
TEST_CASE(verlet_and_rk4_stay_exact_when_the_step_changes) {
    auto g = [](glm::vec2) { return glm::vec2(0, -9.81f); };
    for (igme::Integrator k : { igme::Integrator::Verlet, igme::Integrator::RK4 }) {
        igme::Body2 b; b.p = { 0, 0 }; b.v = { 3, 2 }; float t = 0;
        for (float h : { 0.1f, 0.3f, 0.05f, 0.5f, 0.2f }) {
            igme::step(k, b, h, g); t += h;
            CHECK_NEAR(b.p.y, 2 * t - 0.5f * 9.81f * t * t, 1e-4f); CHECK_NEAR(b.v.y, 2 - 9.81f * t, 1e-4f);   // the velocity belongs to the same moment as the position
        }
    }
}
TEST_CASE(energy_drift_ranks_the_integrators_on_an_orbit) {
    const float GM = 1000;
    auto a = [&](glm::vec2 p) { return -glm::normalize(p) * (GM / glm::dot(p, p)); };
    float drift[4];
    igme::Integrator kinds[4] = { igme::Integrator::Euler, igme::Integrator::SemiImplicit, igme::Integrator::Verlet, igme::Integrator::RK4 };
    for (int k = 0; k < 4; k++) {
        igme::Body2 b; b.p = { 10, 0 }; b.v = { 0, sqrtf(GM / 10) };          // circular orbit
        float e0 = orbitEnergy(b, GM), h = 0.02f;
        for (int i = 0; i < 2000; i++) igme::step(kinds[k], b, h, a);
        drift[k] = fabs(orbitEnergy(b, GM) - e0) / fabs(e0);
    }
    CHECK(drift[0] > drift[1]);               // explicit Euler gains energy; semi-implicit is symplectic
    CHECK(drift[1] < 0.05f); CHECK(drift[2] < 0.05f); CHECK(drift[3] < 0.01f);
}
TEST_CASE(on_a_spring_explicit_euler_grows_and_semi_implicit_has_a_step_limit) {
    const float K = 16;
    auto a = [&](glm::vec2 p) { return glm::vec2(-K * p.x, 0); };
    auto biggest = [&](igme::Integrator which, float h, int n) {
        igme::Body2 b; b.p = { 2, 0 }; b.v = { 0, 0 }; float top = 0;
        for (int i = 0; i < n; i++) { igme::step(which, b, h, a); top = std::max(top, std::fabs(b.p.x)); }
        return top;
    };
    const float h = 0.05f;                                                    // w h = 0.2, for 6 seconds
    CHECK_NEAR(biggest(igme::Integrator::Euler, h, 120), 17.86, 0.05);        // energy grows by (1 + w^2 h^2) on every step
    CHECK(biggest(igme::Integrator::SemiImplicit, h, 120) < 2.05f);
    CHECK(biggest(igme::Integrator::Verlet, h, 120) < 2.001f); CHECK(biggest(igme::Integrator::RK4, h, 120) < 2.001f);
    CHECK(biggest(igme::Integrator::SemiImplicit, 1.9f / 4, 100) < 10);       // just inside w h < 2
    CHECK(biggest(igme::Integrator::SemiImplicit, 2.1f / 4, 100) > 1e6f);     // just outside
}
TEST_CASE(sat_agrees_with_the_geometric_reference) {
    for (int i = 0; i < 500; i++) {
        igme::Poly A = igme::makeBox({ ofRandom(-50, 50), ofRandom(-50, 50) }, { ofRandom(5, 40), ofRandom(5, 40) }, ofRandom(0, 180));
        igme::Poly B = igme::makeBox({ ofRandom(-50, 50), ofRandom(-50, 50) }, { ofRandom(5, 40), ofRandom(5, 40) }, ofRandom(0, 180));
        glm::vec2 mtv;
        bool sat = igme::satOverlap(A, B, mtv), ref = igme::overlapBruteForce(A, B);
        CHECK(sat == ref);
        if (sat) {                                                           // moving A out by the MTV must separate them (or leave them touching)
            igme::Poly A2 = A; for (auto& q : A2.pts) q -= mtv * 1.001f;
            glm::vec2 m2; CHECK(!igme::satOverlap(A2, B, m2));
        }
    }
}
TEST_CASE(sat_ignores_a_corner_listed_twice) {
    igme::Poly A = igme::makeBox({ 0, 0 }, { 10, 10 }, 0), B = igme::makeBox({ 15, 0 }, { 10, 10 }, 0), apart = igme::makeBox({ 25, 0 }, { 10, 10 }, 0);
    for (int i = 0; i < 4; i++) {
        igme::Poly A2 = A; A2.pts.insert(A2.pts.begin() + i, A2.pts[i]);
        glm::vec2 mtv(0);
        CHECK(igme::satOverlap(A2, B, mtv)); CHECK(igme::nearly(mtv, { 5, 0 })); CHECK(!igme::satOverlap(A2, apart, mtv));
    }
}
TEST_CASE(primitive_tests) {
    CHECK(igme::circleCircle({ 0, 0 }, 5, { 7, 0 }, 3)); CHECK(!igme::circleCircle({ 0, 0 }, 5, { 9, 0 }, 3));
    CHECK(igme::aabbAabb({ 0, 0 }, { 5, 5 }, { 8, 0 }, { 4, 4 })); CHECK(!igme::aabbAabb({ 0, 0 }, { 5, 5 }, { 10, 0 }, { 4, 4 }));
    glm::vec2 closest; CHECK(igme::circleAabb({ 12, 0 }, 3, { 0, 0 }, { 10, 10 }, &closest)); CHECK(igme::nearly(closest, { 10, 0 }));
    CHECK(igme::segmentsCross({ 0, 0 }, { 10, 10 }, { 0, 10 }, { 10, 0 })); CHECK(!igme::segmentsCross({ 0, 0 }, { 10, 0 }, { 0, 5 }, { 10, 5 }));
}
TEST_CASE(grid_and_quadtree_find_exactly_the_brute_force_pairs) {
    for (int trial = 0; trial < 20; trial++) {
        std::vector<igme::Circle> objs;
        for (int i = 0; i < 300; i++) objs.push_back({ { ofRandom(0, 800), ofRandom(0, 600) }, ofRandom(3, 12) });
        std::vector<igme::Pair> a, b, c; long ta, tb, tc;
        igme::bruteForcePairs(objs, a, &ta);
        igme::gridPairs(objs, 30, b, &tb);                                   // cell >= 2 * max radius
        igme::quadtreePairs(objs, ofRectangle(0, 0, 800, 600), 6, c, &tc);
        CHECK(a == b); CHECK(a == c);
        CHECK(tb < ta); CHECK(tc < ta);                                       // and they do less work
    }
}
TEST_CASE(quadtree_finds_pairs_that_leave_the_world) {
    std::vector<igme::Circle> objs = { { { 100, 100 }, 10 }, { { 105, 100 }, 10 }, { { -50, -50 }, 10 }, { { -45, -50 }, 10 }, { { 3, 300 }, 10 }, { { -14, 300 }, 10 } };
    std::vector<igme::Pair> found, want = { { 0, 1 }, { 2, 3 }, { 4, 5 } };    // both inside; both outside; one across the edge and one outside
    igme::quadtreePairs(objs, ofRectangle(0, 0, 800, 600), 1, found); CHECK(found == want);
    for (int trial = 0; trial < 20; trial++) {                                 // a third or so of these are partly or fully outside
        objs.clear();
        for (int i = 0; i < 300; i++) objs.push_back({ { ofRandom(-100, 900), ofRandom(-100, 700) }, ofRandom(3, 12) });
        std::vector<igme::Pair> a, b;
        igme::bruteForcePairs(objs, a); igme::quadtreePairs(objs, ofRectangle(0, 0, 800, 600), 6, b); CHECK(a == b);
    }
}
