#include "../src/crowd.h"
#include "atlas/test.h"

namespace {
const float STEP = 1.0f / 60;
// How far into a post or a wall did anybody get?
float deepest(const Crowd& c) {
    float most = 0;
    for (const auto& b : c.birds) {
        for (const auto& o : c.posts) most = std::max(most, o.radius + b.radius - glm::length(b.x - o.x));
        most = std::max(most, std::max(std::abs(b.x.x) + b.radius - c.half.x, std::abs(b.x.y) + b.radius - c.half.y));
    }
    return most;
}
} // namespace

TEST_CASE(the_flock_forms_and_stays_clear_of_posts_and_walls) {
    Crowd c;
    c.flock();
    float before = c.together(), after = 0, deep = 0;
    for (int i = 0; i < 1800; ++i) {
        c.step(STEP);
        deep = std::max(deep, deepest(c));
        if (i >= 600) after += c.together() / 1200;
    }
    CHECK(before < 0.2f);
    CHECK(after > 0.3f);
    CHECK(deep < 0.25f);
}

TEST_CASE(without_align_they_do_not_go_the_same_way) {
    Crowd c;
    c.rules.align = 0;
    c.flock();
    float after = 0;
    for (int i = 0; i < 1800; ++i) { c.step(STEP); if (i >= 600) after += c.together() / 1200; }
    CHECK(after < 0.4f);
}

TEST_CASE(birds_fly_away_from_the_hawk) {
    Crowd c;
    c.flock();
    for (int i = 0; i < 300; ++i) c.step(STEP);
    c.hawk = true;
    c.mouse = c.birds[0].x;
    for (int i = 0; i < 120; ++i) c.step(STEP);
    int close = 0;
    for (const auto& b : c.birds) close += glm::length(b.x - c.mouse) < 3;
    CHECK(close <= 5);
}

TEST_CASE(aiming_ahead_catches_more) {
    Crowd c;
    c.chase();
    for (int i = 0; i < 60 * 60; ++i) c.step(STEP);
    CHECK(c.caught[2] > c.caught[1]);
}

TEST_CASE(the_crowd_gathers_and_stops) {
    Crowd c;
    c.gather();
    c.mouse = { 0, 0 };
    float deep = 0, widest = 0, speed = 0;
    for (int i = 0; i < 1500; ++i) { c.step(STEP); deep = std::max(deep, deepest(c)); }
    for (const auto& b : c.birds) { widest = std::max(widest, glm::length(b.x)); speed += glm::length(b.v) / 60; }
    CHECK(widest < 6);
    CHECK(speed < 0.1f);
}
