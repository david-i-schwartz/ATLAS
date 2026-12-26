#include "atlas/physics/trees.h"
#include "atlas/test.h"
#include "shapes3d.h"

namespace {
template <class V> void tryTouching(Random& r) {
    for (int trial = 0; trial < 60; ++trial) {
        std::vector<Range<V>> all;
        for (int i = 0; i < trial * 5; ++i) all.push_back(bounds(Capsule<V>{ anywhere<V>(r, 5), anywhere<V>(r, 5) * 0.2f, r(0.01f, 0.3f) }));
        Tree<V> tree(all);
        for (int pass = 0; pass < 2; ++pass) {
            for (int i = 0; i < 20; ++i) {
                Range<V> area = bounds(Segment<V>{ anywhere<V>(r, 6), anywhere<V>(r, 6) });
                std::vector<int> want;
                for (int k = 0; k < int(all.size()); ++k) if (overlaps(all[k], area)) want.push_back(k);
                CHECK(tree.touching(area) == want);
            }
            for (Range<V>& b : all) { V by = anywhere<V>(r, 2); b.lo += by; b.hi += by; }      // move, and ask again
            tree.refit(all);
        }
    }
}
template <class V> void tryClosest(Random& r) {
    for (int trial = 0; trial < 60; ++trial) {
        std::vector<V> pts;
        for (int i = 0; i < trial * 5; ++i) pts.push_back(trial % 4 ? anywhere<V>(r, 5) : glm::round(anywhere<V>(r, 2)));       // some in the same places
        KdTree<V> tree(pts);
        for (int i = 0; i < 20; ++i) {
            V p = i % 5 || pts.empty() ? anywhere<V>(r, 6) : pts[i % pts.size()];
            std::vector<std::pair<float, int>> want;
            for (int k = 0; k < int(pts.size()); ++k) want.push_back({ glm::length(pts[k] - p), k });
            std::sort(want.begin(), want.end());
            float reach = r(0.5f, 4);
            auto same = [&](const std::vector<int>& got, std::size_t count, float most) {
                std::vector<int> ids;
                for (auto& w : want) if (ids.size() < count && w.first <= most) ids.push_back(w.second);
                return got == ids;
            };
            CHECK(same(tree.closest(p, 7), 7, 99));
            CHECK(same(tree.within(p, reach), pts.size(), reach));
            CHECK(same(tree.closest(p, 3, reach), 3, reach));
            CHECK(tree.closest(p) == (pts.empty() ? -1 : want[0].second));
        }
    }
}
} // namespace

TEST_CASE(bounds_hold_3d_shapes_and_no_more) {
    Random r;
    for (int i = 0; i < 1000; ++i) {
        Box3 b = anyBox(r);
        Bounds3 got = bounds(b);
        vec3 lo(99), hi(-99);
        for (vec3 p : corners(b)) { lo = glm::min(lo, p); hi = glm::max(hi, p); }
        CHECK(glm::length(got.lo - lo) < 1e-5f && glm::length(got.hi - hi) < 1e-5f);
    }
    Bounds3 pill = bounds(Capsule3{ { 0, 3, 1 }, { 2, 0, 1 }, 0.5f });
    CHECK(pill.lo == vec3(-0.5f, -0.5f, 0.5f) && pill.hi == vec3(2.5f, 3.5f, 1.5f));
    Bounds3 flat = bounds(Triangle3{ { 0, 3, 1 }, { 2, 0, 1 }, { 1, 1, -4 } });
    CHECK(flat.lo == vec3(0, 0, -4) && flat.hi == vec3(2, 3, 1));
}

TEST_CASE(tree_finds_what_is_in_an_area) {
    Random r;
    tryTouching<vec2>(r);
    tryTouching<vec3>(r);
}

TEST_CASE(tree_finds_what_a_ray_hits_first) {
    Random r;
    int hits = 0, tests = 0, rays = 0;
    for (int trial = 0; trial < 20; ++trial) {
        std::vector<Triangle3> all;
        std::vector<Bounds3> boxes;
        for (int i = 0; i < 1000; ++i) {
            vec3 c = anywhere<vec3>(r, 10);
            Triangle3 t = anyTriangle(r);
            t = { c + t.a, c + t.b, c + t.c };
            if (i % 5 == 0) t.a.y = t.b.y = t.c.y = c.y;            // level, so its bounds are flat
            all.push_back(t);
            boxes.push_back(bounds(t));
        }
        Tree<vec3> tree(boxes);
        for (int k = 0; k < 100; ++k, ++rays) {
            Ray<vec3> ray{ anywhere<vec3>(r, 11), anywhere<vec3>(r, 1) };
            if (k % 4 == 0) ray.dir = vec3(0, r(-1, 1) > 0 ? 1 : -1, 0);
            if (k % 3 == 0) ray.most = r(1, 20);
            std::optional<Tree<vec3>::Found> want, got = tree.cast(ray, [&](int i, const Ray<vec3>& q) { ++tests; return cast(q, all[i]); });
            for (int i = 0; i < 1000; ++i) if (auto h = cast(ray, all[i])) if (!want || h->t < want->hit.t) want = { i, *h };
            CHECK(bool(got) == bool(want));
            if (got && want) { ++hits; CHECK(got->i == want->i && got->hit.t == want->hit.t); }
        }
    }
    CHECK(hits > 200 && hits < rays - 200);
    CHECK(tests < 20 * rays);                       // out of 1,000 triangles, it really tests only a few
    CHECK(!Tree<vec3>().cast(Ray<vec3>{ vec3(0), vec3(1) }, [](int, const Ray<vec3>&) { return std::optional<RayHit<vec3>>(); }));
}

TEST_CASE(kd_tree_finds_the_closest) {
    Random r;
    tryClosest<vec2>(r);
    tryClosest<vec3>(r);
}

TEST_CASE(trees_hold_many_in_one_place) {
    std::vector<vec2> pts(20000, vec2(3, 4));
    KdTree<vec2> kd(pts);
    CHECK(kd.closest(vec2(0), 5) == std::vector<int>({ 0, 1, 2, 3, 4 }));
    CHECK(kd.within(vec2(0), 4.9f).empty() && kd.within(vec2(0), 5.1f).size() == 20000);
    std::vector<Bounds> all(20000, bounds(Circle{ { 3, 4 }, 1 }));
    Tree<vec2> tree(all);
    CHECK(tree.touching(all[0]).size() == 20000 && tree.touching({ { 5, 5 }, { 6, 6 } }).empty());
    CHECK(Tree<vec2>().touching(all[0]).empty() && Tree<vec2>().pairs().empty());
}
