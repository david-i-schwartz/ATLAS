#include "test.h"
#include "curves.h"
#include "astar.h"

TEST_CASE(de_casteljau_equals_bernstein) {
    for (int i = 0; i < 100; i++) {
        std::vector<glm::vec2> p; for (int k = 0; k < 4; k++) p.push_back({ ofRandom(-100, 100), ofRandom(-100, 100) });
        float t = ofRandom(0, 1);
        CHECK(glm::distance(igme::deCasteljau(p, t), igme::bezierBernstein(p[0], p[1], p[2], p[3], t)) < 1e-3f);
        CHECK(glm::distance(igme::deCasteljau(p, 0), p[0]) < 1e-5f); CHECK(glm::distance(igme::deCasteljau(p, 1), p[3]) < 1e-4f);
    }
}
TEST_CASE(catmull_rom_passes_through_and_bspline_is_continuous) {
    glm::vec2 p[6] = { { 0, 0 }, { 10, 30 }, { 40, 30 }, { 60, -10 }, { 90, 20 }, { 120, 0 } };
    CHECK(glm::distance(igme::catmullRom(p[0], p[1], p[2], p[3], 0), p[1]) < 1e-5f);
    CHECK(glm::distance(igme::catmullRom(p[0], p[1], p[2], p[3], 1), p[2]) < 1e-5f);
    glm::vec2 endOfFirst = igme::bspline(p[0], p[1], p[2], p[3], 1), startOfSecond = igme::bspline(p[1], p[2], p[3], p[4], 0);
    CHECK(glm::distance(endOfFirst, startOfSecond) < 1e-4f);               // C0 across the join ...
    float e = 1e-3f;
    glm::vec2 d1 = (igme::bspline(p[0], p[1], p[2], p[3], 1) - igme::bspline(p[0], p[1], p[2], p[3], 1 - e)) / e;
    glm::vec2 d2 = (igme::bspline(p[1], p[2], p[3], p[4], e) - igme::bspline(p[1], p[2], p[3], p[4], 0)) / e;
    CHECK(glm::distance(d1, d2) < 0.5f);                                     // ... and C1 (numerically)
}
TEST_CASE(bezier_patch_corners_are_the_control_corners) {
    glm::vec3 c[4][4];
    for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) c[i][j] = { i * 10.f, ofRandom(-5, 5), j * 10.f };
    CHECK(glm::distance(igme::bezierPatch(c, 0, 0), c[0][0]) < 1e-5f);
    CHECK(glm::distance(igme::bezierPatch(c, 1, 1), c[3][3]) < 1e-4f);
    CHECK(glm::distance(igme::bezierPatch(c, 0, 1), c[3][0]) < 1e-4f);   // u runs along a row (j), v down the rows (i)
    CHECK(glm::distance(igme::bezierPatch(c, 1, 0), c[0][3]) < 1e-4f);
}
TEST_CASE(astar_finds_the_shortest_path_and_dijkstra_agrees) {
    igme::GridSearch s; s.init(24, 18);
    s.run();
    CHECK(s.found); CHECK((int)s.path.size() - 1 == (23 - 2) + (17 - 2) - 0 + 0 - 0);   // open grid: Manhattan distance from (1,1) to (22,16)
    int aStarExpansions = s.expansions;
    s.useHeuristic = false; s.reset(); s.run();
    CHECK(s.found); CHECK((int)s.path.size() - 1 == 36);
    CHECK(s.expansions >= aStarExpansions);                                 // Dijkstra never expands fewer nodes than A*
    for (size_t i = 1; i < s.path.size(); i++) {                             // every step is a 4-neighbor move
        int a = s.path[i - 1], b = s.path[i];
        CHECK(std::abs(a % s.cols - b % s.cols) + std::abs(a / s.cols - b / s.cols) == 1);
    }
}
TEST_CASE(astar_goes_around_a_wall_and_reports_no_path_when_sealed) {
    igme::GridSearch s; s.init(24, 18);
    for (int y = 1; y < 17; y++) s.nodes[s.idx(12, y)].wall = true;      // only rows 0 and 17 stay open: every path must step away from the goal once
    s.reset(); s.run();
    CHECK(s.found); CHECK((int)s.path.size() - 1 == 38);
    for (int y = 0; y < 18; y++) s.nodes[s.idx(12, y)].wall = true;       // seal it
    s.reset(); s.run();
    CHECK(!s.found);
}
