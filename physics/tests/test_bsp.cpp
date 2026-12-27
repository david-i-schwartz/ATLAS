#include "atlas/physics/bsp.h"
#include "atlas/test.h"
#include "random.h"
using namespace atlas::physics;
using glm::vec2;
using glm::vec3;

namespace {
template <class V> void join(std::vector<V>& a, const std::vector<V>& b) { a.insert(a.end(), b.begin(), b.end()); }

Polygon star(Random& r, vec2 c, int corners) {                      // a shape full of dents, going clockwise or not
    Polygon s;
    bool other = r(0, 1) < 0.5f;
    for (int i = 0; i < corners; ++i) {
        float a = 6.2831853f * float(other ? corners - i : i) / float(corners);
        s.pts.push_back(c + vec2(std::cos(a), std::sin(a)) * r(0.6f, 2));
    }
    return s;
}
std::vector<Triangle<vec3>> ring(vec3 c, int around, int across) {  // a doughnut
    auto at = [&](int i, int j) {
        float a = 6.2831853f * float(i % around) / float(around), b = 6.2831853f * float(j % across) / float(across), wide = 2 + 0.8f * std::cos(b);
        return c + vec3(wide * std::cos(a), 0.8f * std::sin(b), wide * std::sin(a));
    };
    std::vector<Triangle<vec3>> all;
    for (int i = 0; i < around; ++i) for (int j = 0; j < across; ++j) {
        vec3 p = at(i, j), q = at(i + 1, j), s = at(i + 1, j + 1), t = at(i, j + 1);
        all.push_back({ p, s, q });
        all.push_back({ p, t, s });
    }
    return all;
}
std::vector<Triangle<vec3>> block(vec3 lo, vec3 hi) {
    std::vector<vec3> pts;
    for (int k = 0; k < 8; ++k) pts.push_back({ k & 1 ? hi.x : lo.x, k & 2 ? hi.y : lo.y, k & 4 ? hi.z : lo.z });
    return walls(hull(pts));
}

// The first wall that a ray hits, by asking them all. `wall(i)` says which way out of wall i is.
template <class V, class Wall> std::optional<RayHit<V>> first(const std::vector<Wall>& all, const Ray<V>& ray, int& crossings) {
    std::optional<RayHit<V>> best;
    crossings = 0;
    for (const Wall& w : all) if (auto hit = cast(ray, w)) { ++crossings; if (!best || hit->t < best->t) best = hit; }
    return best;
}

// Random points and rays. An odd number of walls between a point and far away means that it is inside.
template <class V, class Wall> void compare(Random& r, const std::vector<Wall>& all, float reach, int tries, V out) {
    Bsp<V> tree(all);
    auto pick = [&] { V p(0); for (int k = 0; k < V::length(); ++k) p[k] = r(-reach, reach); return p; };
    int in = 0, hits = 0, wrongSide = 0, wrongHit = 0;
    for (int n = 0; n < tries; ++n) {
        V p = pick(), q = pick();
        int count;
        first(all, Ray<V>{ p, out }, count);
        bool solid = count % 2 == 1;
        in += solid;
        if (tree.inside(p) != solid) ++wrongSide;
        Ray<V> ray{ p, q - p, 1 };
        std::optional<RayHit<V>> right = first(all, ray, count);
        auto found = tree.cast(ray);
        CHECK(tree.sees(p, q) == !found);
        if (solid) { CHECK(found && found->i == -1 && found->hit.t == 0); continue; }
        if (bool(found) != bool(right)) { ++wrongHit; continue; }
        if (!found) continue;
        ++hits;
        if (std::abs(found->hit.t - right->t) > 1e-4f) { ++wrongHit; continue; }
        if (glm::dot(found->hit.n, right->n) < 0.999f) ++wrongHit;
        auto own = cast(ray, all[found->i]);                            // the wall that it names is the one it hit
        if (!own || std::abs(own->t - right->t) > 1e-4f) ++wrongHit;
    }
    CHECK(in > tries / 100);
    CHECK(hits > tries / 20);
    // A point or a ray that is within rounding of a wall or a corner may go either way.
    if (wrongSide + wrongHit) std::printf("       %d of %d points and %d rays differ\n", wrongSide, tries, wrongHit);
    CHECK(wrongSide <= tries / 5000 && wrongHit <= tries / 1000);
}
} // namespace

TEST_CASE(bsp_matches_every_wall_in_2d) {
    Random r;
    for (int n = 0; n < 30; ++n) {
        std::vector<Segment<vec2>> all = walls(star(r, { -3, 0 }, 5 + n));
        join(all, walls(star(r, { 2, 2.5f }, 20)));
        join(all, walls(star(r, { 2, -2.5f }, 3)));
        compare<vec2>(r, all, 6, 2000, vec2(0.7321f, 0.4817f));
    }
}

TEST_CASE(bsp_matches_every_wall_in_3d) {
    Random r;
    std::vector<Triangle<vec3>> all = ring({ -1, 0, 0 }, 24, 12);
    compare<vec3>(r, all, 3.5f, 6000, vec3(0.7321f, 0.4817f, 0.3713f));
    std::vector<vec3> rock;
    for (int i = 0; i < 60; ++i) rock.push_back(vec3(-1, 0, 0) + glm::normalize(vec3(r(-1, 1), r(-1, 1), r(-1, 1))));
    join(all, walls(hull(rock)));                                   // in the hole
    compare<vec3>(r, all, 3.5f, 6000, vec3(0.7321f, 0.4817f, 0.3713f));
}

// Blocks that sit side by side share planes, and some of their walls face opposite ways in one plane.
TEST_CASE(bsp_with_walls_in_one_plane) {
    std::vector<Triangle<vec3>> all = block({ 0, 0, 0 }, { 1, 1, 1 });
    join(all, block({ 1, 2, 0 }, { 2, 3, 1 }));                     // x = 1 is a right side below, and a left side here
    join(all, block({ 0, 1.5f, 0 }, { 0.5f, 2, 1 }));               // y = 2 is a top here, and a bottom there
    join(all, block({ 2, 0, 0 }, { 3, 2, 1 }));
    Random r;
    compare<vec3>(r, all, 3.2f, 6000, vec3(0.7321f, 0.4817f, 0.3713f));
    Bsp<vec3> tree(all);
    CHECK(tree.inside({ 0.5f, 0.5f, 0.5f }) && tree.inside({ 1.5f, 2.5f, 0.5f }) && tree.inside({ 0.2f, 1.7f, 0.5f }) && tree.inside({ 2.5f, 1.9f, 0.5f }));
    CHECK(!tree.inside({ 1.5f, 0.5f, 0.5f }) && !tree.inside({ 0.5f, 2.5f, 0.5f }) && !tree.inside({ 0.5f, 1.2f, 0.5f }));
    CHECK(tree.sees({ 1.5f, 0.5f, -1 }, { 1.5f, 0.5f, 2 }) && !tree.sees({ 0.5f, 0.5f, -1 }, { 0.5f, 0.5f, 2 }));
}

// Walls turned the other way: a room in solid ground, with a pillar in it.
TEST_CASE(bsp_room_in_solid_ground) {
    std::vector<Segment<vec2>> all = walls(Polygon{ { { 0, 0 }, { 8, 0 }, { 8, 3 }, { 4, 3 }, { 4, 6 }, { 0, 6 } } });
    for (Segment<vec2>& s : all) std::swap(s.a, s.b);
    join(all, walls(Polygon{ { { 1, 1 }, { 2, 1 }, { 2, 2 }, { 1, 2 } } }));
    Bsp<vec2> tree(all);
    CHECK(tree.inside({ -5, 1 }) && tree.inside({ 6, 5 }) && tree.inside({ 1.5f, 1.5f }));
    CHECK(!tree.inside({ 0.5f, 0.5f }) && !tree.inside({ 7, 2 }) && !tree.inside({ 1, 5 }));
    CHECK(!tree.sees({ 0.5f, 1.5f }, { 3, 1.5f }) && tree.sees({ 0.5f, 0.5f }, { 7, 0.5f }) && !tree.sees({ 7, 2 }, { 1, 5.9f }));
    auto hit = tree.cast({ { 0.5f, 1.5f }, { 1, 0 } });
    CHECK(hit && glm::length(hit->hit.n - vec2(-1, 0)) < 1e-6f);
    if (hit) { CHECK_NEAR(hit->hit.t, 0.5, 1e-6); CHECK(all[hit->i].a.x == 1 && all[hit->i].b.x == 1); }
}

// Along any line of sight, the pieces must be drawn from the farthest to the nearest. No piece may be lost either.
TEST_CASE(bsp_draws_from_back_to_front) {
    Random r;
    std::vector<Triangle<vec3>> all = ring({ 0, 0, 0 }, 16, 8);
    join(all, ring({ 0, 3, 0 }, 9, 7));
    Bsp<vec3> tree(all);
    float area = 0, drawn = 0;
    for (const auto& t : all) area += 0.5f * glm::length(glm::cross(t.b - t.a, t.c - t.a));
    for (const vec3 eye : { vec3(0, 0, 0), vec3(9, 1, -2), vec3(1, 1.5f, 5), vec3(2, 0, 0) }) {
        std::vector<Triangle<vec3>> order;
        drawn = 0;
        tree.backToFront(eye, [&](const Piece<vec3>& p) {
            for (std::size_t k = 2; k < p.pts.size(); ++k) order.push_back({ p.pts[0], p.pts[k - 1], p.pts[k] });
        });
        for (const auto& t : order) drawn += 0.5f * glm::length(glm::cross(t.b - t.a, t.c - t.a));
        CHECK_NEAR(drawn / area, 1, 1e-4);
        int seen = 0, wrong = 0;
        for (int n = 0; n < 300; ++n) {
            Ray<vec3> ray{ eye, vec3(r(-2.5f, 2.5f), r(-1, 4), r(-2.5f, 2.5f)) - eye };      // through the middle of things
            float last = std::numeric_limits<float>::infinity();
            for (const auto& t : order) if (auto hit = cast(ray, t)) { ++seen; if (hit->t > last + 1e-3f) ++wrong; last = hit->t; }
        }
        CHECK(seen > 100);
        CHECK(wrong == 0);
    }
    std::printf("       %d walls became %d pieces\n", int(all.size()), tree.size());
}

TEST_CASE(bsp_with_odd_input) {
    Bsp<vec2> nothing;
    CHECK(!nothing.inside({ 0, 0 }) && !nothing.cast({ { 0, 0 }, { 1, 0 } }) && nothing.size() == 0);
    std::vector<Segment<vec2>> all = walls(Polygon{ { { 0, 0 }, { 1, 0 }, { 1, 0 }, { 1, 1 }, { 0, 1 } } });    // one corner twice
    Bsp<vec2> tree(all);
    CHECK(tree.inside({ 0.5f, 0.5f }) && !tree.inside({ 1.5f, 0.5f }));
    auto hit = tree.cast({ { -1, 0.5f }, { 2, 0 } });
    CHECK(hit && std::abs(hit->hit.t - 0.5f) < 1e-6f);
    CHECK(!tree.cast({ { -1, 0.5f }, { 2, 0 }, 0.4f }));            // too short to get there
}
