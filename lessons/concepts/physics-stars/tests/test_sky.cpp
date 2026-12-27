#include "../src/sky.h"
#include "atlas/test.h"

namespace {
const float STEP = 1.0f / 120;
glm::vec3 momentum(const Sky& s) {
    glm::vec3 p(0.0f);
    for (std::size_t i = 0; i < s.stars.x.size(); ++i) p += s.stars.v[i] * s.stars.mass[i];
    return p;
}
} // namespace

// Kepler's third law: the time for one circle is 2 pi sqrt(r^3 / (G M)).
TEST_CASE(planets_keep_keplers_time) {
    Sky s;
    s.start(Sky::Planets);
    const float r = 2.5f, period = 6.2831853f * std::sqrt(r * r * r / 100);
    glm::vec3 from = s.stars.x[2] - s.stars.x[0];
    const int steps = 2000;
    for (int i = 0; i < steps; ++i) s.step(period / steps);
    CHECK(glm::length(s.stars.x[2] - s.stars.x[0] - from) < 0.05f);
}

TEST_CASE(planets_and_the_moon_stay) {
    Sky s;
    s.start(Sky::Planets);
    const float far[] = { 1.5f, 2.5f, 4, 7 };
    for (int i = 0; i < 60 * 120; ++i) {
        s.step(STEP);
        for (int k = 0; k < 4; ++k) CHECK_NEAR(glm::length(s.stars.x[k + 1] - s.stars.x[0]) / far[k], 1, 0.05);
        CHECK(glm::length(s.stars.x[5] - s.stars.x[4]) < 0.7f);
    }
}

TEST_CASE(a_galaxy_alone_keeps_its_shape_and_two_do_not) {
    Sky s;
    s.count = 600;
    s.start(Sky::Galaxies);
    // The stars of each galaxy that are far from both of the middles.
    auto lost = [&] {
        int n = 0;
        for (const glm::vec3& x : s.stars.x) n += std::min(glm::length(x - s.stars.x[0]), glm::length(x - s.stars.x[300])) > 6.5f;
        return n;
    };
    for (int i = 0; i < 120; ++i) s.step(STEP);             // they are still far apart
    CHECK(lost() == 0);
    float closest = 100;
    for (int i = 0; i < 1200; ++i) { s.step(STEP); closest = std::min(closest, glm::length(s.stars.x[0] - s.stars.x[300])); }
    std::printf("       the middles passed at %.2f, and %d stars were thrown out\n", closest, lost());
    CHECK(closest < 5);
    CHECK(lost() > 30);
    CHECK(glm::length(momentum(s)) < 0.02f * 210);
}

TEST_CASE(the_cloud_falls_in) {
    Sky s;
    s.count = 500;
    s.start(Sky::Cloud);
    auto size = [&] { float r = 0; for (const glm::vec3& x : s.stars.x) r += glm::length(x) / float(s.stars.x.size()); return r; };
    float before = size(), least = before;
    for (int i = 0; i < 600; ++i) { s.step(STEP); least = std::min(least, size()); }
    CHECK(least < 0.6f * before);
}

TEST_CASE(the_tree_saves_most_of_the_work) {
    Sky s;
    s.count = 3000;
    s.start(Sky::Cloud);
    Sky::Cost c = s.cost();
    std::printf("       %.0f pulls for each star, off by %.2f percent\n", c.pulls, 100 * c.off);
    CHECK(c.pulls < 600);
    CHECK(c.off < 0.02f);
    s.stars.gravity.wide = 0;
    CHECK_NEAR(s.cost().pulls, 2999, 1);
}
