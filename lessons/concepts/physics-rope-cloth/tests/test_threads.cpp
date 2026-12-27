#include "../src/threads.h"
#include "atlas/test.h"

TEST_CASE(the_flag_blows_with_the_wind_and_hangs_without_it) {
    Threads t;
    t.flag();
    for (int i = 0; i < 240; ++i) t.frame(1.0f / 60);
    glm::vec3 corner = t.net.points[std::size_t(t.at(t.nx, 0))].x;
    CHECK(corner.x > 1.2f);
    CHECK(t.stretch() < 0.1f);
    t.net.wind = glm::vec3(0.0f);
    for (int i = 0; i < 600; ++i) t.frame(1.0f / 60);
    corner = t.net.points[std::size_t(t.at(t.nx, 0))].x;
    CHECK(corner.x < 0.8f);
    CHECK(corner.y < 1.6f);
}

TEST_CASE(the_cloth_lands_on_the_ball_and_never_goes_in) {
    for (int way : { Threads::Springs, Threads::Implicit, Threads::FixedLengths }) {
        Threads t;
        t.way = way;
        t.drop();
        for (int i = 0; i < 150; ++i) {
            t.frame(1.0f / 60);
            for (const auto& p : t.net.points) {
                CHECK(glm::length(p.x - t.ball.c) > t.ball.r + Threads::Skin - 1e-4f);
                CHECK(p.x.y > Threads::Skin - 1e-4f);
            }
        }
        glm::vec3 middle = t.net.points[std::size_t(t.at(12, 12))].x;
        CHECK(middle.y > 1.9f);                                 // it hangs over the ball
        CHECK(t.net.points[0].x.y < 1.6f);                      // and its corners hang down
    }
}

TEST_CASE(the_rope_swings_and_keeps_its_length) {
    for (int way : { Threads::Springs, Threads::Implicit, Threads::FixedLengths }) {
        Threads t;
        t.way = way;
        t.passes = 60;
        t.rope();
        float lowest = 9, most = 0;
        for (int i = 0; i < 180; ++i) {
            t.frame(1.0f / 60);
            lowest = std::min(lowest, t.net.points.back().x.y);
            most = std::max(most, t.stretch());
        }
        CHECK_NEAR(lowest, 3.2f - 2.0f, 0.05);
        CHECK(most < 0.04f);
    }
}

TEST_CASE(springs_take_far_more_steps_when_they_are_stiff) {
    Threads t;
    t.way = Threads::Springs;
    t.flag();
    t.frame(1.0f / 60);
    int before = t.steps;
    t.stiffness *= 4;
    t.frame(1.0f / 60);
    CHECK(before > 2);
    CHECK_NEAR(float(t.steps) / float(before), 2, 0.35);        // 4 times as stiff: half the step
}
