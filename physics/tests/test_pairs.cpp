#include "atlas/physics/overlap2d.h"
#include "atlas/physics/trees.h"
#include "atlas/test.h"
#include "random.h"
using namespace atlas::physics;
using glm::vec2;

TEST_CASE(all_ways_find_the_same_pairs) {
    Random r;
    std::size_t found = 0;
    for (int trial = 0; trial < 60; ++trial) {
        std::vector<Bounds> all;
        int n = trial * 5;                                      // from none to about 300
        float big = trial % 3 == 0 ? 3.0f : 0.5f;               // some trials mix very different sizes
        for (int i = 0; i < n; ++i) {
            vec2 c(r(-10, 10), r(-8, 8));                       // on both sides of 0
            if (i % 2) all.push_back(bounds(Circle{ c, r(0.05f, big) }));
            else all.push_back(bounds(Box{ c, { r(0.05f, big), r(0.05f, big) }, r(-3, 3) }));
        }
        std::vector<Pair> want = everyPair(all);
        found += want.size();
        CHECK(gridPairs(all, 1.0f) == want);
        CHECK(gridPairs(all, 0.3f) == want);                    // a cell smaller than the shapes is slow, but still right
        CHECK(quadtreePairs(all) == want);
        CHECK(sweepPairs(all) == want);
    }
    CHECK(found > 5000);
}

TEST_CASE(all_ways_find_the_same_pairs_in_3d) {
    Random r;
    std::size_t found = 0;
    for (int trial = 0; trial < 40; ++trial) {
        std::vector<Bounds3> all;
        float big = trial % 3 == 0 ? 3.0f : 0.7f;
        for (int i = 0; i < trial * 7; ++i) all.push_back(bounds(Sphere{ { r(-5, 5), r(-4, 4), r(-6, 6) }, r(0.05f, big) }));
        std::vector<Pair> want = everyPair(all);
        found += want.size();
        CHECK(octreePairs(all) == want && sweepPairs(all) == want && Tree<glm::vec3>(all).pairs() == want);
    }
    CHECK(found > 5000);
}

TEST_CASE(pairs_edge_cases) {
    std::vector<Bounds> same(20, bounds(Circle{ { 1, 1 }, 0.5f }));     // all in one place: the quadtree must stop cutting
    CHECK(everyPair(same).size() == 190 && gridPairs(same, 1) == everyPair(same) && quadtreePairs(same) == everyPair(same));
    CHECK(sweepPairs(same) == everyPair(same));

    std::vector<Bounds> touching{ { { 0, 0 }, { 1, 1 } }, { { 1, 0 }, { 2, 1 } }, { { 2.01f, 0 }, { 3, 1 } } };
    std::vector<Pair> want{ { 0, 1 } };                         // sides that only touch count
    CHECK(everyPair(touching) == want && gridPairs(touching, 1) == want && quadtreePairs(touching) == want && sweepPairs(touching) == want);
}

TEST_CASE(bounds_hold_the_shape_and_no_more) {
    Random r;
    for (int i = 0; i < 1000; ++i) {
        Box b{ { r(-5, 5), r(-5, 5) }, { r(0.1f, 2), r(0.1f, 2) }, r(-3, 3) };
        Bounds x = bounds(b), y = bounds(toPolygon(b));
        CHECK(glm::length(x.lo - y.lo) < 1e-5f && glm::length(x.hi - y.hi) < 1e-5f);
    }
}

// If the bounds are apart, the shapes are too, so no real overlap is lost.
TEST_CASE(no_real_overlap_is_skipped) {
    Random r;
    std::vector<Box> boxes;
    std::vector<Bounds> all;
    for (int i = 0; i < 300; ++i) {
        boxes.push_back({ { r(-8, 8), r(-8, 8) }, { r(0.1f, 0.8f), r(0.1f, 0.8f) }, r(-3, 3) });
        all.push_back(bounds(boxes.back()));
    }
    std::vector<Pair> direct, few;
    for (Pair p : everyPair(all)) if (overlap(boxes[p.first], boxes[p.second])) few.push_back(p);
    for (int i = 0; i < 300; ++i) for (int j = i + 1; j < 300; ++j) if (overlap(boxes[i], boxes[j])) direct.push_back({ i, j });
    CHECK(few == direct && direct.size() > 100);
}
