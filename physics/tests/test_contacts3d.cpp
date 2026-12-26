#include "atlas/physics/contacts3d.h"
#include "atlas/test.h"
#include "random.h"
using namespace atlas::physics;
using glm::vec3;
using glm::quat;

namespace {
quat randomTurn(Random& r) {
    quat q(r(-1, 1), r(-1, 1), r(-1, 1), r(-1, 1));
    return glm::length(q) > 0.1f ? glm::normalize(q) : quat(1, 0, 0, 0);
}
Box3 randomBox(Random& r, float spread) {
    return { { r(-spread, spread), r(-spread, spread), r(-spread, spread) }, { r(0.2f, 1), r(0.2f, 1), r(0.2f, 1) }, randomTurn(r) };
}
vec3 inside(const Box3& b, vec3 p) { return glm::transpose(glm::mat3_cast(b.q)) * (p - b.c); }     // p in the box's own axes

// A second method: two solid boxes overlap exactly when an edge of one passes through the other, or lies in it.
bool edgeMeets(const Box3& a, const Box3& b) {
    for (int k = 0; k < 3; ++k)
        for (float s : { -1.0f, 1.0f })
            for (float t : { -1.0f, 1.0f }) {
                vec3 p(0);
                p[k] = -a.half[k];
                p[(k + 1) % 3] = s * a.half[(k + 1) % 3];
                p[(k + 2) % 3] = t * a.half[(k + 2) % 3];
                vec3 q = p;
                q[k] = a.half[k];
                p = inside(b, a.c + a.q * p);
                q = inside(b, a.c + a.q * q);
                float from = 0, to = 1;                         // the part of the edge between each pair of sides
                for (int i = 0; i < 3; ++i) {
                    float d = q[i] - p[i];
                    if (std::abs(d) < 1e-7f) { if (std::abs(p[i]) > b.half[i]) to = -1; continue; }
                    float x = (-b.half[i] - p[i]) / d, y = (b.half[i] - p[i]) / d;
                    from = std::max(from, std::min(x, y));
                    to = std::min(to, std::max(x, y));
                }
                if (from <= to) return true;
            }
    return false;
}
bool meet(const Box3& a, const Box3& b) { return edgeMeets(a, b) || edgeMeets(b, a); }
} // namespace

TEST_CASE(boxes3_agree_with_their_edges_and_the_way_out_works) {
    Random r;
    int hits = 0, close = 0;
    for (int i = 0; i < 8000; ++i) {
        Box3 a = randomBox(r, 0.8f), b = randomBox(r, 0.8f);
        std::optional<Hit3> h = overlap(a, b);
        if (bool(h) != meet(a, b)) { ++close; continue; }       // allowed only when they nearly touch: see below
        if (!h) continue;
        ++hits;
        CHECK_NEAR(glm::length(h->n), 1.0, 1e-5);
        Box3 out = b, less = b;
        out.c += h->n * (h->depth + 1e-4f);
        less.c += h->n * (0.95f * h->depth - 0.0021f);         // a side may win over a slightly shorter edge direction (5% and 2 mm)
        CHECK(!meet(a, out));
        CHECK(h->depth < 0.003f || meet(a, less));
        for (int k = 0; k < 5; ++k) {                           // and no other direction is shorter than that
            vec3 u(r(-1, 1), r(-1, 1), r(-1, 1));
            if (glm::length(u) < 0.1f) continue;
            Box3 other = b;
            other.c += glm::normalize(u) * (0.95f * h->depth - 0.0021f);
            CHECK(h->depth < 0.003f || meet(a, other));
        }
    }
    CHECK(hits > 2500 && close <= 2);
}

TEST_CASE(contacts3_lie_in_both_boxes) {
    Random r;
    int hits = 0, crossed = 0, many = 0;
    for (int i = 0; i < 8000; ++i) {
        Box3 a = randomBox(r, 0.9f), b = randomBox(r, 0.9f);
        std::optional<Contacts3> c = contacts(a, b);
        CHECK(bool(c) == bool(overlap(a, b)));
        if (!c) continue;
        ++hits;
        many += c->at.size() >= 3;
        CHECK(c->at.size() >= 1 && c->at.size() <= 8);
        if (c->hit.depth > 0.1f) continue;                      // deeper than this, a point can come out of the far side
        crossed += c->at.size() == 1;
        for (const Contact3& q : c->at) {
            CHECK(q.depth >= 0 && q.depth <= c->hit.depth + 1e-4f);
            for (const Box3* box : { &a, &b }) {
                vec3 out = glm::abs(inside(*box, q.p)) - box->half;
                CHECK(std::max(out.x, std::max(out.y, out.z)) < 1e-3f);
            }
        }
    }
    CHECK(hits > 2500 && crossed > 30 && many > 300);
}

TEST_CASE(contacts3_known_answers) {
    Box3 ledge{ { 0, -1, 0 }, { 2, 1, 2 } };                    // its top is at y = 0
    auto flat = contacts(ledge, Box3{ { 0, 0.9f, 0 }, { 1, 1, 0.5f } });
    CHECK(flat && flat->at.size() == 4);
    if (flat) {
        CHECK_NEAR(glm::length(flat->hit.n - vec3(0, 1, 0)), 0.0, 1e-6);
        for (const Contact3& c : flat->at) {
            CHECK_NEAR(c.depth, 0.1, 1e-6);
            CHECK_NEAR(glm::length(glm::abs(c.p) - vec3(1, 0.1f, 0.5f)), 0.0, 1e-6);
        }
    }

    // A square turned by 45 degrees on a square: the shared part has 8 corners.
    quat eighth = glm::angleAxis(glm::radians(45.0f), vec3(0, 1, 0));
    auto star = contacts(Box3{ { 0, -1, 0 }, { 1, 1, 1 } }, Box3{ { 0, 0.95f, 0 }, { 1, 1, 1 }, eighth });
    CHECK(star && star->at.size() == 8);

    // Two bars whose edges cross: one is tipped onto its edge along x, and the other along z.
    float s = std::sqrt(2.0f);
    Box3 low{ { 0, 0, 0 }, { 5, 1, 1 }, glm::angleAxis(glm::radians(45.0f), vec3(1, 0, 0)) };
    Box3 high{ { 0.3f, 2 * s - 0.1f, 0.2f }, { 1, 1, 5 }, glm::angleAxis(glm::radians(45.0f), vec3(0, 0, 1)) };
    auto edges = contacts(low, high);
    CHECK(edges && edges->at.size() == 1);
    if (edges) {
        CHECK_NEAR(edges->hit.depth, 0.1, 1e-5);
        CHECK_NEAR(glm::length(edges->hit.n - vec3(0, 1, 0)), 0.0, 1e-5);
        CHECK_NEAR(glm::length(edges->at[0].p - vec3(0.3f, s - 0.05f, 0)), 0.0, 1e-5);
    }
    high.c.y = 2 * s + 0.01f;                                   // here only an edge direction can show the gap
    CHECK(!contacts(low, high));
}
