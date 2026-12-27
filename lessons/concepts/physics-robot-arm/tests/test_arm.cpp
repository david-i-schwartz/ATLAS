#include "../src/arm.h"
#include "atlas/test.h"

namespace {
const float STEP = 1.0f / 240;
void run(Arm& a, float seconds) { for (int i = 0; i < int(seconds / STEP); ++i) a.step(STEP); }
} // namespace

TEST_CASE(the_hand_goes_where_it_should) {
    Arm a;
    a.robot();
    CHECK(glm::length(a.hand() - a.goal) < 1e-3f);          // the pose from the law of cosines is right
    for (glm::vec3 goal : { glm::vec3(-1.2f, 1.0f, 1.0f), glm::vec3(0.5f, 2.6f, -1.2f), glm::vec3(1.6f, 0.7f, 0) }) {
        a.goal = goal;
        run(a, 6);
        CHECK(glm::length(a.hand() - goal) < 0.01f);
    }
    // At rest, the motor in the shoulder holds up just the weights of the arm, each with its own distance.
    float hold = 0;
    for (int i = 1; i < 4; ++i) { glm::vec3 x = a.linkage.links[i].body.x; hold += 9.81f / a.linkage.links[i].body.invMass * std::sqrt(x.x * x.x + x.z * x.z); }
    CHECK_NEAR(a.linkage.links[1].push / hold, 1, 0.02);
}

TEST_CASE(a_weak_arm_cannot_lift) {
    Arm a;
    a.robot();
    a.goal = { 2.0f, 1.6f, 0 };
    a.weight = 60;
    run(a, 6);
    CHECK(a.hand().y < 1.4f);
    a.strongest = 2500;
    run(a, 6);
    CHECK(glm::length(a.hand() - a.goal) < 0.01f);
}

TEST_CASE(the_crane_calms_its_load) {
    float swing[2];
    for (int calm = 0; calm < 2; ++calm) {
        Arm a;
        a.crane();
        a.calm = calm == 1;
        a.goal.x = 3;
        run(a, 20);
        swing[calm] = 0;
        for (int i = 0; i < 1200; ++i) { a.step(STEP); swing[calm] = std::max(swing[calm], a.swing()); }
        if (calm) CHECK_NEAR(a.hand().x, 3, 0.05);
    }
    std::printf("       swing: %.3f m, and %.3f m when calmed\n", swing[0], swing[1]);
    CHECK(swing[0] > 0.3f);
    CHECK(swing[1] < 0.05f);
}
