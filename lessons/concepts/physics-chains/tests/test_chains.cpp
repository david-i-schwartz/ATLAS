#include "../src/chains.h"
#include "atlas/test.h"

namespace {
const float STEP = 1.0f / 240;
float runGap(Chains& c, float dt, float seconds) {
    float worst = 0;
    for (float t = 0; t < seconds; t += dt) { c.step(dt); worst = std::max(worst, c.gap()); }
    return worst;
}
} // namespace

TEST_CASE(the_heavy_ball_knocks_the_wall_down) {
    Chains c;
    c.wrecker();
    int crates = int(c.world.solids.size()) - c.firstCrate;
    float gap = runGap(c, STEP, 5);
    int high = 0;
    for (std::size_t i = std::size_t(c.firstCrate); i < c.world.solids.size(); ++i) high += c.world.solids[i].x.y > 2.0f;
    CHECK(gap < 0.02f);
    CHECK(crates == 18);
    CHECK(high <= 2);                                   // it was 9
}

TEST_CASE(shorter_steps_hold_a_heavy_ball_better) {
    float gap[2];
    for (int fine = 0; fine < 2; ++fine) {
        Chains c;
        c.world.passes = 10;
        c.wrecker();
        gap[fine] = runGap(c, fine ? 1.0f / 960 : 1.0f / 60, 3);
    }
    CHECK(gap[1] < 0.2f * gap[0]);
}

TEST_CASE(the_bridge_carries_its_crates) {
    Chains c;
    c.bridge();
    CHECK(runGap(c, STEP, 15) < 0.03f);
    for (std::size_t i = std::size_t(c.firstCrate); i < c.world.solids.size(); ++i) CHECK(c.world.solids[i].x.y > 1.0f);
    // The two ends carry all of the weight. The pushes shake a little, so this takes the average over 4 seconds.
    float weight = 0, up = 0;
    for (const auto& s : c.world.solids) if (s.invMass > 0) weight += 9.81f / s.invMass;
    for (int i = 0; i < 960; ++i) {
        c.step(STEP);
        const auto &first = c.world.joints.front(), &last = c.world.joints.back();
        glm::vec2 way = glm::normalize(c.place(last.b, last.atB) - c.place(last.a, last.atA));
        up += (first.push.y - last.along.total() * way.y) / STEP / 960;
    }
    CHECK_NEAR(up / weight, 1, 0.02);
}

TEST_CASE(the_bridge_comes_to_rest_with_enough_passes) {
    float moving[2];
    for (int many = 0; many < 2; ++many) {
        Chains c;
        c.bridge();
        c.world.passes = many ? 30 : 3;
        runGap(c, STEP, 20);
        moving[many] = 0;
        for (const auto& s : c.world.solids) moving[many] = std::max(moving[many], glm::length(s.v));
    }
    CHECK(moving[0] > 0.3f);
    CHECK(moving[1] < 0.1f);
}

TEST_CASE(the_motor_brings_the_windmill_to_its_speed) {
    Chains c;
    c.windmill();
    CHECK(runGap(c, STEP, 6) < 0.05f);
    float turned = c.world.solids[2].angle;
    runGap(c, STEP, 2);
    CHECK_NEAR((c.world.solids[2].angle - turned) / 2, -2.5, 0.15);
}
