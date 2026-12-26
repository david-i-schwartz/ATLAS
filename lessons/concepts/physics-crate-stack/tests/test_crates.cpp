#include "../src/crates.h"
#include "atlas/test.h"

namespace {
const float STEP = 1.0f / 120;
void run(Crates& c, float seconds) { for (int i = 0; i < int(seconds / STEP); ++i) c.world.step(STEP); }
float highest(const Crates& c) { float y = 0; for (std::size_t i = 1; i < c.world.solids.size(); ++i) y = std::max(y, c.world.solids[i].x.y); return y; }
} // namespace

TEST_CASE(each_stack_stands_still_and_the_ground_carries_its_weight) {
    for (int which = 0; which < 3; ++which) {
        Crates c;
        if (which == 0) c.tower(8);
        if (which == 1) c.wall(7, 6);
        if (which == 2) c.pyramid(6);
        float before = highest(c);
        run(c, 4);
        CHECK(c.fastest() < 0.02f);
        CHECK_NEAR(highest(c), before, 0.05);
        float weight = 10 * 9.81f * float(c.world.solids.size() - 1);
        CHECK_NEAR(c.weightOnGround(STEP), weight, 0.02 * weight);
    }
}

TEST_CASE(a_ball_knocks_the_tower_down) {
    Crates c;
    c.tower(8);
    c.throwBall({ 0, 2, 5 }, { 0, 1, -15 });
    run(c, 4);
    CHECK(highest(c) < 3.0f);
    for (const auto& s : c.world.solids) CHECK(s.invMass == 0.0f || bounds(s).lo.y > -0.05f);
}

TEST_CASE(a_fast_ball_goes_through_a_crate_only_without_look_ahead) {
    for (bool ahead : { true, false }) {
        Crates c;
        c.tower(1);
        c.world.gravity = glm::vec3(0);
        c.world.lookAhead = ahead;
        c.throwBall({ 0, 0.25f, 5.0f }, { 0, 0, -100 }, 1);
        run(c, 0.2f);
        CHECK((c.world.solids[2].x.z > c.world.solids[1].x.z) == ahead);
    }
}
