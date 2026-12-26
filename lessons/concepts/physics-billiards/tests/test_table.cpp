#include "../src/table.h"
#include "atlas/test.h"

namespace {
const float STEP = 1.0f / 1000;
glm::vec2 momentum(const Table& t) { glm::vec2 p(0.0f); for (const auto& b : t.balls) p += b.v / b.invMass; return p; }
} // namespace

TEST_CASE(a_ball_rolls_v_squared_over_2a) {
    Table t;
    t.one();
    t.slowing = 0.5f;
    t.balls[0].v = { 1, 0 };
    for (int i = 0; i < 3000; ++i) t.step(STEP);
    CHECK(t.still());
    CHECK_NEAR(t.balls[0].x.x, -0.8 + 1 / (2 * 0.5), 2e-3);
}

TEST_CASE(head_on_the_cue_ball_stops_and_the_other_goes) {
    Table t;
    t.two();
    t.restitution = 1;
    t.slowing = 0;
    t.balls[0].v = { 2, 0 };
    for (int i = 0; i < 600; ++i) t.step(STEP);
    CHECK_NEAR(glm::length(t.balls[0].v), 0, 1e-4);
    CHECK_NEAR(t.balls[1].v.x, 2, 1e-4);
}

TEST_CASE(off_center_the_two_balls_part_at_90_degrees_as_the_aim_says) {
    for (float off : { -0.04f, -0.01f, 0.02f, 0.05f }) {
        Table t;
        t.two();
        t.restitution = 1;
        t.slowing = 0;
        t.balls[1].x.y = off;
        t.balls[0].v = { 2, 0 };
        Aim aim = t.aim({ 1, 0 });
        CHECK(aim.ball == 1);
        CHECK_NEAR(glm::length(aim.ghost - t.balls[1].x), 2 * BALL, 1e-5);
        while (t.hits == 0) t.step(STEP / 10);
        CHECK(glm::length(t.balls[0].x - aim.ghost) < 1e-3f);
        CHECK(glm::dot(glm::normalize(t.balls[1].v), aim.push) > 0.999f);
        CHECK_NEAR(glm::dot(t.balls[0].v, t.balls[1].v), 0, 1e-3);
    }
}

TEST_CASE(a_break_keeps_momentum_and_never_gains_energy) {
    Table t;
    t.rack();
    t.slowing = 0;
    t.balls[0].v = { 7, 0.05f };
    glm::vec2 before = momentum(t);
    while (t.hits < 20) t.step(STEP);
    CHECK_NEAR(glm::length(momentum(t) - before), 0, 1e-4);
    float energy = t.energy();
    for (int i = 0; i < 8000; ++i) {
        t.step(STEP);
        CHECK(t.energy() <= energy * 1.00001f);
        energy = t.energy();
        for (const auto& b : t.balls) CHECK(std::abs(b.x.x) < t.half.x && std::abs(b.x.y) < t.half.y);
    }
}

TEST_CASE(the_grid_finds_the_same_hits_with_far_fewer_tests) {
    Table every, grid;
    every.many(25, 12);
    grid.many(25, 12);
    grid.grid = true;
    for (int i = 0; i < 300; ++i) {
        every.step(STEP);
        grid.step(STEP);
        CHECK(every.hits == grid.hits);
        CHECK(every.looked == 300 * 299 / 2 && grid.looked < 600);
    }
    CHECK(every.hits > 50);
}
