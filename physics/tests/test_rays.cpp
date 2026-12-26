#include "atlas/physics/overlap2d.h"
#include "atlas/physics/rays.h"
#include "atlas/test.h"
#include "shapes3d.h"

namespace {
// How far p is from a solid shape (0 inside).
float away(vec2 p, const Circle& s) { return std::max(0.0f, glm::length(p - s.c) - s.r); }
float away(vec3 p, const Sphere& s) { return std::max(0.0f, glm::length(p - s.c) - s.r); }
template <class V> float away(V p, const Capsule<V>& s) { return std::max(0.0f, glm::length(p - closest(p, Segment<V>{ s.a, s.b })) - s.r); }
template <class V, class S> float away(V p, const S& s) { return glm::length(p - closest(p, s)); }
float away(vec2 p, const Polygon& s) {                      // a fan of triangles
    float best = 1e9f;
    for (std::size_t i = 2; i < s.pts.size(); ++i) best = std::min(best, away(p, Triangle<vec2>{ s.pts[0], s.pts[i - 1], s.pts[i] }));
    return best;
}

// March along the ray, each time by the distance to the shape, which can never jump past it. The first place at
// distance 0 is the hit. This shares nothing with cast but the shapes.
template <class V, class S> std::optional<float> march(const Ray<V>& ray, const S& s) {
    float len = glm::length(ray.dir), t = 0;
    for (int i = 0; i < 4000 && t <= ray.most; ++i) {
        float d = away(ray.from + ray.dir * t, s);
        if (d < 2e-5f) return t;
        t += d / len;
        if (t * len > 30) break;
    }
    return std::nullopt;
}
template <class V, class S> void tryShape(Random& r, S (*make)(Random&), int needInside, bool solid) {
    int hits = 0, misses = 0, inside = 0, wrong = 0, wrongN = 0;
    for (int i = 0; i < 3000; ++i) {
        S s = make(r);
        Ray<V> ray{ anywhere<V>(r, 3), anywhere<V>(r, 1) + V(1e-3f) };
        if (i % 2) ray.dir = anywhere<V>(r, 1) - ray.from;                          // half of them aim near the middle
        if (i % 3 == 0) ray.most = r(0.2f, 3);
        std::optional<RayHit<V>> h = cast(ray, s);
        std::optional<float> t = march(ray, s);
        float len = glm::length(ray.dir);
        if (bool(h) != bool(t)) {                                                   // only a graze, or an end just at the surface, may differ
            float t1 = h ? h->t : *t;
            Ray<V> longer = ray;
            longer.most += 1e-3f / len;
            V p = ray.from + ray.dir * t1;
            if (away(p, s) > 1e-3f || (t && !cast(longer, s) && away(V(p + ray.dir * (0.05f / len)), s) == 0 )) ++wrong;
            continue;
        }
        if (!h) { ++misses; continue; }
        ++hits;
        // Marching stops 0.02 mm early, which is a long way along a ray that only grazes the shape.
        float slant = std::max(0.02f, -glm::dot(h->n, ray.dir) / len);
        if (std::abs(h->t - *t) * len > 1e-4f / slant || away(h->p, s) > 1e-4f) ++wrong;
        if (std::abs(glm::length(h->n) - 1) > 1e-4f || glm::dot(h->n, ray.dir) > 1e-4f) ++wrongN;
        if (h->t == 0) { ++inside; continue; }
        // n points out: along it the distance goes up at full speed.
        if (std::abs(away(V(h->p + h->n * 0.05f), s) - 0.05f) > 2e-4f) ++wrongN;
        if (solid && away(V(h->p - h->n * 1e-3f), s) > 2e-4f) ++wrongN;
    }
    CHECK(wrong == 0);
    CHECK(wrongN == 0);
    CHECK(hits > 150 && misses > 300 && inside >= needInside);
}
Circle anyCircle(Random& r) { return { anywhere<vec2>(r, 1), r(0.2f, 1) }; }
Sphere anySphere(Random& r) { return { anywhere<vec3>(r, 1), r(0.2f, 1) }; }
Box anyBox2(Random& r) { return { anywhere<vec2>(r, 1), { r(0.2f, 1), r(0.2f, 1) }, r(-3, 3) }; }
template <class V> Capsule<V> anyPill(Random& r) { return { anywhere<V>(r, 1.5f), anywhere<V>(r, 1.5f), r(0.1f, 0.6f) }; }
Segment<vec2> anyWall(Random& r) { return { anywhere<vec2>(r, 1.5f), anywhere<vec2>(r, 1.5f) }; }
Polygon anyPolygon(Random& r) {
    Polygon s;
    vec2 c = anywhere<vec2>(r, 1);
    float size = r(0.3f, 1), way = r(-1, 1) > 0 ? 1.0f : -1.0f;
    for (int i = 0; i < 6; ++i) { float a = way * (i + r(0, 0.8f)) * 1.0471976f; s.pts.push_back(c + size * vec2(std::cos(a), 0.7f * std::sin(a))); }
    s.pts.push_back(s.pts.back());                          // a repeated corner must not matter
    return s;
}
} // namespace

TEST_CASE(rays_in_2d_agree_with_marching) {
    Random r;
    tryShape<vec2>(r, anyCircle, 20, true);
    tryShape<vec2>(r, anyBox2, 20, true);
    tryShape<vec2>(r, anyPolygon, 20, true);
    tryShape<vec2>(r, anyPill<vec2>, 20, true);
    tryShape<vec2>(r, anyWall, 0, false);
}
TEST_CASE(rays_in_3d_agree_with_marching) {
    Random r;
    tryShape<vec3>(r, anySphere, 5, true);
    tryShape<vec3>(r, anyBox, 5, true);
    tryShape<vec3>(r, anyPill<vec3>, 5, true);
    tryShape<vec3>(r, anyTriangle, 0, false);
}

TEST_CASE(ray_known_answers) {
    auto h = cast(Ray<vec3>{ { 0, 5, 0 }, { 0, -2, 0 } }, Sphere{ { 0, 0, 0 }, 1 });
    CHECK(h && h->t == 2 && h->p == vec3(0, 1, 0) && h->n == vec3(0, 1, 0));                // t counts lengths of dir
    CHECK(!cast(Ray<vec3>{ { 0, 5, 0 }, { 0, -2, 0 }, 1.9f }, Sphere{ { 0, 0, 0 }, 1 }));    // it stops short
    CHECK(!cast(Ray<vec3>{ { 0, 5, 0 }, { 0, 2, 0 } }, Sphere{ { 0, 0, 0 }, 1 }));           // it goes the other way
    h = cast(Ray<vec3>{ { 0, 0.5f, 0 }, { 0, 2, 0 } }, Sphere{ { 0, 0, 0 }, 1 });            // it starts inside
    CHECK(h && h->t == 0 && h->n == vec3(0, -1, 0));

    Plane<vec3> ground{ { 0, 1, 0 }, 1 };
    h = cast(Ray<vec3>{ { 0, 4, 0 }, { 1, -1, 0 } }, ground);
    CHECK(h && h->t == 3 && h->p == vec3(3, 1, 0) && h->n == vec3(0, 1, 0));
    h = cast(Ray<vec3>{ { 0, 0, 0 }, { 0, 1, 0 } }, ground);                                // from below, n points down
    CHECK(h && h->t == 1 && h->n == vec3(0, -1, 0));
    CHECK(!cast(Ray<vec3>{ { 0, 4, 0 }, { 1, 0, 0 } }, ground));

    // Straight along a box's side, and straight down a capsule.
    Box3 box{ { 0, 0, 0 }, { 1, 1, 1 } };
    h = cast(Ray<vec3>{ { -5, 0.5f, 0 }, { 1, 0, 0 } }, box);
    CHECK(h && h->t == 4 && h->n == vec3(-1, 0, 0));
    CHECK(!cast(Ray<vec3>{ { -5, 1.5f, 0 }, { 1, 0, 0 } }, box));
    h = cast(Ray<vec3>{ { 0, 9, 0 }, { 0, -1, 0 } }, Capsule3{ { 0, 0, 0 }, { 0, 2, 0 }, 0.5f });
    CHECK(h && std::abs(h->t - 6.5f) < 1e-5f);

    // Two triangles that share a side: a ray at that side must not slip between them.
    Triangle3 one{ { 0, 0, 0 }, { 1, 0, 0 }, { 0, 0, 1 } }, two{ { 1, 0, 0 }, { 1, 0, 1 }, { 0, 0, 1 } };
    for (float x : { 0.125f, 0.25f, 0.5f, 0.75f }) {
        Ray<vec3> down{ { x, 1, 1 - x }, { 0, -1, 0 } };
        CHECK(cast(down, one) || cast(down, two));
    }
}
