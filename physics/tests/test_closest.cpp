#include "atlas/physics/closest.h"
#include "atlas/test.h"
#include "shapes3d.h"

namespace {
// q is the closest point of a convex shape to p exactly when no corner lies on p's side of the line through q that is
// square to p - q. So this is a full proof for each answer, not a sample. Rounding can leave a corner of a thin shape
// a hair past that line. Then going toward that corner must not get closer by more than 0.01 mm.
template <class V, class S> bool proven(V p, V q, const S& shape) {
    for (V corner : corners(shape)) {
        if (glm::dot(p - q, corner - q) <= 2e-5f) continue;
        for (float t = 1.0f; t > 1e-6f; t *= 0.8f)
            if (glm::length(p - q) - glm::length(p - q - (corner - q) * t) > 1e-5f) return false;
    }
    return true;
}
template <class V, class S> void tryPoints(Random& r, S (*make)(Random&)) {
    int bad = 0;
    for (int i = 0; i < 4000; ++i) {
        S s = make(r);
        V p = anywhere<V>(r, 3), q = closest(p, s);
        if (!proven(p, q, s) || glm::length(closest(q, s) - q) > 1e-5f) ++bad;       // q must also be on the shape
    }
    CHECK(bad == 0);
}
template <class V, class S> void tryPairs(Random& r, S (*make)(Random&)) {
    int bad = 0, met = 0;
    for (int i = 0; i < 6000; ++i) {
        S s = make(r);
        Segment<V> g{ anywhere<V>(r, 2), anywhere<V>(r, 2) };
        if (i % 50 == 0) g.b = g.a;
        Closest<V> c = closest(g, s);
        if (c.distance < 1e-5f) ++met;
        if (!proven(c.b, c.a, g) || !proven(c.a, c.b, s) || std::abs(glm::length(c.b - c.a) - c.distance) > 1e-5f) ++bad;
        if (glm::length(closest(c.a, g) - c.a) > 1e-5f || glm::length(closest(c.b, s) - c.b) > 1e-5f) ++bad;
    }
    CHECK(bad == 0);
    CHECK(met > 100 || (V::length() == 3 && std::is_same<S, Segment<V>>::value));    // in 3D two random segments never meet
}
template <class V> Segment<V> anySegment(Random& r) { return { anywhere<V>(r, 2), anywhere<V>(r, 2) }; }
template <class V> Triangle<V> anyTri(Random& r) { return { anywhere<V>(r, 2), anywhere<V>(r, 2), anywhere<V>(r, 2) }; }
Box anyBox2(Random& r) { return { anywhere<vec2>(r, 1), { r(0.2f, 1), r(0.2f, 1) }, r(-3, 3) }; }
} // namespace

TEST_CASE(closest_point_is_proven) {
    Random r;
    tryPoints<vec2>(r, anySegment<vec2>);
    tryPoints<vec3>(r, anySegment<vec3>);
    tryPoints<vec2>(r, anyTri<vec2>);
    tryPoints<vec3>(r, anyTri<vec3>);
    tryPoints<vec2>(r, anyBox2);
    tryPoints<vec3>(r, anyBox);
}

TEST_CASE(closest_pair_is_proven) {
    Random r;
    tryPairs<vec2>(r, anySegment<vec2>);
    tryPairs<vec3>(r, anySegment<vec3>);
    tryPairs<vec2>(r, anyBox2);
    tryPairs<vec3>(r, anyBox);
    tryPairs<vec3>(r, anyTri<vec3>);
}

TEST_CASE(closest_known_answers) {
    Triangle3 t{ { 0, 0, 0 }, { 2, 0, 0 }, { 0, 2, 0 } };
    CHECK(glm::length(closest(vec3(0.5f, 0.5f, 3), t) - vec3(0.5f, 0.5f, 0)) < 1e-6f);      // straight below
    CHECK(glm::length(closest(vec3(1, -1, 1), t) - vec3(1, 0, 0)) < 1e-6f);                 // on a side
    CHECK(glm::length(closest(vec3(2, 2, 0), t) - vec3(1, 1, 0)) < 1e-6f);
    CHECK(closest(vec3(5, -1, 2), t) == vec3(2, 0, 0));                                     // at a corner
    CHECK(closest(vec3(3, 4, 5), Plane<vec3>{ { 0, 1, 0 }, 1 }) == vec3(3, 1, 5));

    // Crossed sticks, one 2 above the other. Then side by side, in line, and with no length at all.
    using S = Segment<vec3>;
    S x{ { -1, 0, 0 }, { 1, 0, 0 } };
    CHECK_NEAR(closest(x, S{ { 0, 2, -1 }, { 0, 2, 1 } }).distance, 2, 1e-6);
    CHECK_NEAR(closest(x, S{ { 0, 3, 0 }, { 5, 3, 0 } }).distance, 3, 1e-6);
    CHECK_NEAR(closest(x, S{ { 2, 0, 0 }, { 5, 0, 0 } }).distance, 1, 1e-6);
    CHECK_NEAR(closest(x, S{ { 0.5f, 0, 0 }, { 5, 0, 0 } }).distance, 0, 1e-6);
    CHECK_NEAR(closest(S{ { 0, 0, 0 }, { 0, 0, 0 } }, S{ { 0, 3, 4 }, { 0, 3, 4 } }).distance, 5, 1e-6);

    // A triangle squashed onto a line still works, as its sides.
    CHECK(glm::length(closest(vec3(1, 1, 0), Triangle3{ { 0, 0, 0 }, { 1, 0, 0 }, { 3, 0, 0 } }) - vec3(1, 0, 0)) < 1e-6f);
}
