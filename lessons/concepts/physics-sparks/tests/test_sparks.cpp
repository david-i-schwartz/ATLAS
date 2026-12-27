#include "../src/air.h"
#include "atlas/test.h"

namespace {
const float STEP = 1.0f / 120;
void run(Air& a, float seconds) { for (int i = 0; i < int(seconds / STEP + 0.5f); ++i) a.step(STEP); }
glm::vec2 averageSpeed(const Air& a) { glm::vec2 sum(0.0f); for (const auto& p : a.bits.all) sum += p.v; return sum / float(a.bits.all.size()); }
} // namespace

TEST_CASE(sparks_bounce_and_die) {
    Air a;
    a.start(Air::Sparks);
    run(a, 5);
    CHECK_NEAR(float(a.bits.all.size()), 500 * 1.8f, 60);       // the rate times the average life
    for (const auto& p : a.bits.all) CHECK(p.x.y >= -1e-4f);
    a.source.rate = 0;
    run(a, 3);
    CHECK(a.bits.all.empty());
}

TEST_CASE(smoke_and_snow_reach_the_speed_that_drag_allows) {
    Air a;
    a.start(Air::Smoke);
    a.gusty = 0;
    run(a, 6);
    CHECK_NEAR(averageSpeed(a).y, 2.5 / 2.5, 0.05);
    a.start(Air::Snow);
    a.gusty = 0;
    a.breeze = 2;
    run(a, 6);
    CHECK_NEAR(averageSpeed(a).y, -9.81 / 8, 0.05);
    CHECK_NEAR(averageSpeed(a).x, 2, 0.05);                     // the wind carries it along at its own speed
}

TEST_CASE(a_swirl_carries_smoke_around_and_not_away) {
    Air a;
    a.start(Air::Smoke);
    a.gusty = 0;
    a.source.rate = 0;
    a.bits.gravity = glm::vec2(0.0f);
    a.bits.drag = 2000;                                         // so light that it goes where the air goes
    a.swirling = true;
    {
        atlas::physics::Particle<glm::vec2> p;
        p.x = a.swirl.c + glm::vec2(1.2f, 0);
        p.v = a.wind(p.x);
        p.life = 100;
        a.bits.add(p);
    }
    float round = 6.2831853f * 1.2f / 4.0f;                     // once around, at 4 m/s
    run(a, round / 4);
    CHECK(a.bits.all[0].x.y > a.swirl.c.y + 1.1f);              // a quarter of the way: at the top
    run(a, 3 * round);
    CHECK_NEAR(glm::length(a.bits.all[0].x - a.swirl.c), 1.2, 0.1);
}
