#include "atlas/physics/contacts2d.h"
#include "atlas/test.h"
#include "random.h"
using namespace atlas::physics;
using glm::vec2;

namespace {
// A second method: the exact shape that two boxes share, made by trimming one with each side of the other.
std::vector<vec2> shared(const Box& a, const Box& b) {
    std::vector<vec2> shape = toPolygon(a).pts;
    for (int i = 0; i < 4; ++i) {
        vec2 n = i == 0 ? b.right() : i == 1 ? b.up() : i == 2 ? -b.right() : -b.up();
        float edge = glm::dot(b.c, n) + (i % 2 == 0 ? b.half.x : b.half.y);
        std::vector<vec2> kept;
        for (std::size_t k = 0; k < shape.size(); ++k) {
            vec2 p = shape[k], q = shape[(k + 1) % shape.size()];
            float x = glm::dot(p, n) - edge, y = glm::dot(q, n) - edge;
            if (x <= 0) kept.push_back(p);
            if ((x < 0 && y > 0) || (x > 0 && y < 0)) kept.push_back(p + (q - p) * (x / (x - y)));
        }
        shape = kept;
    }
    return shape;
}
float outside(const Box& b, vec2 p) {       // how far p is outside of b, or 0
    vec2 d = p - b.c, q(std::abs(glm::dot(d, b.right())), std::abs(glm::dot(d, b.up())));
    return std::max(0.0f, std::max(q.x - b.half.x, q.y - b.half.y));
}
} // namespace

TEST_CASE(contacts_are_corners_of_the_shape_that_the_boxes_share) {
    Random r;
    int hits = 0, corners = 0, pairs = 0;
    for (int i = 0; i < 20000; ++i) {
        Box a{ {}, { r(0.3f, 2), r(0.3f, 2) }, r(-3, 3) }, b{ { r(-3, 3), r(-3, 3) }, { r(0.3f, 2), r(0.3f, 2) }, r(-3, 3) };
        std::optional<Contacts> c = contacts(a, b);
        CHECK(bool(c) == bool(overlap(a, b)));
        if (!c) continue;
        ++hits;
        pairs += c->count == 2;
        CHECK(c->count == 1 || c->count == 2);
        std::vector<vec2> shape = shared(a, b);
        for (int k = 0; k < c->count; ++k) {
            Contact q = c->at[k];
            CHECK(q.depth >= 0 && q.depth <= c->hit.depth + 1e-4f);
            // Each point is on one box. It is a corner of the shared shape, unless it came out of the far side of the other box.
            CHECK(std::min(outside(a, q.p), outside(b, q.p)) < 1e-4f);
            if (std::max(outside(a, q.p), outside(b, q.p)) > 1e-4f) continue;
            float nearest = 1e9f;
            for (vec2 s : shape) nearest = std::min(nearest, glm::length(s - q.p));
            CHECK(nearest < 1e-3f);
            ++corners;
        }
    }
    CHECK(hits > 5000 && corners > 5000 && pairs > 1000);
}

TEST_CASE(contacts_known_answers) {
    Box ledge{ { 0, -1 }, { 2, 1 } };                               // its top is at y = 0

    auto flat = contacts(ledge, Box{ { 0.5f, 0.9f }, { 1, 1 } });   // a crate, sunk in by 0.1
    CHECK(flat && flat->count == 2 && flat->hit.n == vec2(0, 1));
    if (flat) for (int i = 0; i < 2; ++i) {
        CHECK_NEAR(flat->at[i].depth, 0.1, 1e-6);
        CHECK_NEAR(flat->at[i].p.y, -0.1, 1e-6);
        CHECK_NEAR(std::abs(flat->at[i].p.x - 0.5f), 1.0, 1e-6);
    }
    if (flat) CHECK_NEAR(glm::length(meetingPoint(*flat) - vec2(0.5f, -0.1f)), 0.0, 1e-6);

    auto over = contacts(ledge, Box{ { 1.9f, 0.9f }, { 1, 1 } });   // hanging over the end: cut at x = 2
    CHECK(over && over->count == 2);
    if (over) CHECK_NEAR(std::max(over->at[0].p.x, over->at[1].p.x), 2.0, 1e-6);

    float quarter = glm::radians(45.0f);
    auto corner = contacts(ledge, Box{ { 0, 1.4f }, { 1, 1 }, quarter });
    CHECK(corner && corner->count == 1);
    if (corner) CHECK_NEAR(glm::length(meetingPoint(*corner) - vec2(0, 1.4f - std::sqrt(2.0f))), 0.0, 1e-6);

    auto touching = contacts(ledge, Box{ { 0, 1 }, { 1, 1 } });     // depth 0 is still a hit
    CHECK(touching && touching->count == 2);
    CHECK(!contacts(ledge, Box{ { 0, 1.01f }, { 1, 1 } }));
}

TEST_CASE(contacts_with_circles) {
    auto c = contacts(Circle{ { 0, 0 }, 1 }, Circle{ { 1.8f, 0 }, 1 });
    CHECK(c && c->count == 1);
    if (c) CHECK_NEAR(glm::length(c->at[0].p - vec2(0.9f, 0)), 0.0, 1e-6);

    Box floorBox{ { 0, -1 }, { 5, 1 } };
    Circle ball{ { 2, 0.4f }, 0.5f };                               // sunk in by 0.1
    auto down = contacts(ball, floorBox), up = contacts(floorBox, ball);
    CHECK(down && up);
    if (!down || !up) return;
    CHECK(down->hit.n == vec2(0, -1) && up->hit.n == vec2(0, 1));
    CHECK_NEAR(glm::length(down->at[0].p - vec2(2, -0.05f)), 0.0, 1e-6);
    CHECK(up->at[0].p == down->at[0].p);
}

TEST_CASE(meeting_point_is_the_deepest_when_a_box_is_tilted) {
    auto c = contacts(Box{ { 0, -1 }, { 5, 1 } }, Box{ { 0, 0.95f }, { 1, 1 }, 0.05f });     // its left corner is lower
    CHECK(c && c->count >= 1);
    if (c) CHECK(meetingPoint(*c).x < -0.9f && meetingPoint(*c).y < 0);
}
