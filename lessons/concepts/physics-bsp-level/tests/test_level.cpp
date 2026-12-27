#include "../src/level.h"
#include "atlas/test.h"
#include <random>

namespace {
// Without the tree: does the line from a to b cross any wall?
bool blocked(const Level& l, glm::vec2 a, glm::vec2 b) {
    auto side = [](glm::vec2 p, glm::vec2 q, glm::vec2 r) { return (q.x - p.x) * (r.y - p.y) - (q.y - p.y) * (r.x - p.x); };
    for (const auto& w : l.walls) if (side(a, b, w.a) * side(a, b, w.b) < 0 && side(w.a, w.b, a) * side(w.a, w.b, b) < 0) return true;
    return false;
}
} // namespace

TEST_CASE(solid_and_empty_are_where_they_should_be) {
    Level l;
    for (glm::vec2 p : { glm::vec2(1, 1), glm::vec2(7.2f, 6), glm::vec2(12, 3.5f), glm::vec2(15, 11) }) CHECK(!l.bsp.inside(p));
    for (glm::vec2 p : { glm::vec2(-1, 5), glm::vec2(7.2f, 2), glm::vec2(3.5f, 5.3f), glm::vec2(10.2f, 4), glm::vec2(12.4f, 9.8f), glm::vec2(13, 7.2f) }) CHECK(l.bsp.inside(p));
}

TEST_CASE(sight_agrees_with_asking_every_wall) {
    Level l;
    std::mt19937 r(3);
    auto spot = [&] { glm::vec2 p; do p = { 16 * float(r() % 10007) / 10007, 12 * float(r() % 10007) / 10007 }; while (l.bsp.inside(p)); return p; };
    int open = 0;
    for (int i = 0; i < 5000; ++i) {
        glm::vec2 a = spot(), b = spot();
        CHECK(l.bsp.sees(a, b) == !blocked(l, a, b));
        open += l.bsp.sees(a, b);
    }
    CHECK(open > 500 && open < 4500);
}

TEST_CASE(the_player_never_goes_into_a_wall) {
    Level l;
    std::mt19937 r(5);
    float gone = 0;
    for (int i = 0; i < 60 * 300; ++i) {                    // 5 minutes of walking around at random
        if (i % 40 == 0) l.heading += float(r() % 100) / 25 - 2;
        glm::vec2 before = l.me;
        l.walk(3, 1.0f / 60);
        gone += glm::length(l.me - before);
        CHECK(!l.bsp.inside(l.me));
        for (const auto& w : l.walls) CHECK(glm::length(l.me - atlas::physics::closest(l.me, w)) > Level::Radius - 0.02f);
    }
    CHECK(gone > 100);
}

TEST_CASE(shots_stop_at_the_first_wall) {
    Level l;
    l.me = { 2, 2 };
    l.heading = 0;
    l.shoot();
    CHECK(l.marks.size() == 1);
    CHECK(glm::length(l.marks[0].hit.p - glm::vec2(7, 2)) < 1e-4f);
    for (int k = 0; k < 100; ++k) { l.heading = 0.0628f * float(k); l.shoot(); CHECK(!blocked(l, l.me, l.me + (l.marks.back().hit.p - l.me) * 0.999f)); }
    CHECK(l.marks.size() == 30);
}

TEST_CASE(guards_walk_in_the_open_and_see_only_what_they_can) {
    Level l;
    int seen = 0, hidden = 0;
    for (int i = 0; i < 60 * 30; ++i) {
        l.moveGuards(1.0f / 60);
        for (const auto& g : l.guards) { CHECK(!l.bsp.inside(g.x)); CHECK(l.seen(g) == !blocked(l, g.x, l.me)); l.seen(g) ? ++seen : ++hidden; }
    }
    CHECK(seen > 0 && hidden > 0);
}
