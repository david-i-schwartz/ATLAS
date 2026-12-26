#include "atlas/physics/convex2d.h"
#include "atlas/test.h"
#include "random.h"
using namespace atlas::physics;
using glm::vec2;

namespace {
Polygon around(const Ellipse& e, int n, float turn = 0) {     // n corners on the ellipse
    Polygon p;
    vec2 r(std::cos(e.angle), std::sin(e.angle)), u(-r.y, r.x);
    for (int i = 0; i < n; ++i) {
        float t = turn + 6.2831853f * i / n;
        p.pts.push_back(e.c + r * (e.half.x * std::cos(t)) + u * (e.half.y * std::sin(t)));
    }
    return p;
}
Ellipse randomEllipse(Random& r) { return { { r(-1.5f, 1.5f), r(-1.5f, 1.5f) }, { r(0.15f, 1.5f), r(0.15f, 1.5f) }, r(-3, 3) }; }

// The gap test and GJK must agree. n may differ in a near tie, so check that n is a true way out of that depth.
template <class A, class B> bool agree(const std::optional<Hit>& want, const A& a, const B& b, float slack) {
    std::optional<Hit> got = overlapConvex(a, b);
    if (!want || !got) return bool(want) == bool(got) || (want ? want->depth : got->depth) < slack;
    float way = glm::dot(farthest(a, got->n) - farthest(b, -got->n), got->n);
    return std::abs(got->depth - want->depth) < slack && std::abs(way - got->depth) < slack && std::abs(glm::length(got->n) - 1) < 1e-4f;
}
} // namespace

TEST_CASE(gjk_and_epa_agree_with_the_gap_test) {
    Random r;
    int hits = 0;
    for (int i = 0; i < 20000; ++i) {
        Polygon a = around(randomEllipse(r), 3 + i % 6, r(0, 6)), b = around(randomEllipse(r), 3 + i / 6 % 6, r(0, 6));
        std::optional<Hit> want = overlap(a, b);
        hits += bool(want);
        CHECK(agree(want, a, b, 3e-4f));

        Box p{ { r(-2, 2), r(-2, 2) }, { r(0.1f, 1.5f), r(0.1f, 1.5f) }, i % 4 ? r(-3, 3) : 0 }, q{ { r(-2, 2), r(-2, 2) }, { r(0.1f, 1.5f), r(0.1f, 1.5f) }, i % 4 ? r(-3, 3) : 0 };
        CHECK(agree(overlap(p, q), p, q, 3e-4f));
        Circle c{ { r(-2, 2), r(-2, 2) }, r(0.1f, 1) }, d{ { r(-2, 2), r(-2, 2) }, r(0.1f, 1) };
        CHECK(agree(overlap(c, d), c, d, 3e-4f));
        CHECK(agree(overlap(c, p), c, p, 3e-4f));
    }
    CHECK(hits > 5000 && hits < 19000);
}

TEST_CASE(ellipses_agree_with_many_sided_polygons) {
    Random r;
    int hits = 0;
    for (int i = 0; i < 1000; ++i) {
        Ellipse a = randomEllipse(r), b = randomEllipse(r);
        std::optional<Hit> want = overlap(around(a, 200), around(b, 200));
        hits += bool(want);
        CHECK(agree(want, a, b, 2e-3f));
    }
    CHECK(hits > 200);
}

TEST_CASE(convex_known_answers) {
    Ellipse wide{ { 0, 0 }, { 2, 1 } };
    std::optional<Hit> h = overlapConvex(wide, Circle{ { 2.8f, 0 }, 1 });
    CHECK(h);
    if (h) { CHECK_NEAR(h->depth, 0.2, 2e-4); CHECK_NEAR(h->n.x, 1.0, 1e-3); }
    CHECK(!overlapConvex(wide, Circle{ { 3.01f, 0 }, 1 }));
    CHECK(!overlapConvex(wide, Circle{ { 1.8f, 1.8f }, 1 }));       // their upright boxes overlap, but they don't

    h = overlapConvex(Circle{ { 1, 1 }, 1 }, Circle{ { 1, 1 }, 0.5f });        // one center
    CHECK(h);
    if (h) CHECK_NEAR(h->depth, 1.5, 2e-4);
}

// A bounce uses n even when the depth is 0, so n has to point the right way.
TEST_CASE(shapes_that_just_touch_get_a_real_direction) {
    Box a{ { 0, 0 }, { 1, 1 } };
    for (vec2 way : { vec2(1, 0), vec2(-1, 0), vec2(0, 1), vec2(0, -1) })
        for (float slide : { 0.0f, 0.5f, -0.75f }) {
            std::optional<Hit> h = overlapConvex(a, Box{ way * 2.0f + vec2(way.y, way.x) * slide, { 1, 1 } });
            CHECK(h);
            if (!h) continue;
            CHECK_NEAR(h->depth, 0.0, 1e-5);
            CHECK_NEAR(glm::dot(h->n, way), 1.0, 1e-4);
        }
}
