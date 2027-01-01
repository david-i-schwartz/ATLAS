// tests: the shapes, rays, tree, and path tracer of examples 29 to 38. Shaders are not tested here: see tools/check_shaders.sh.
#include "ofMain.h"
#include "test.h"
#include "paths.h"
#include "shapes.h"

using namespace igme;

static glm::vec3 randomDir() {
    glm::vec3 d(ofRandom(-1, 1), ofRandom(-1, 1), ofRandom(-1, 1));
    return glm::length(d) < 0.01f ? glm::vec3(0, 0, 1) : glm::normalize(d);
}

TEST_CASE(shapes_face_outward) {
    for (ofMesh m : { ball(2), ring(3, 1), box({ 1, 2, 3 }), tile(2) })
        for (size_t i = 0; i + 2 < m.getNumIndices(); i += 3) {
            ofIndexType a = m.getIndex(i), b = m.getIndex(i + 1), c = m.getIndex(i + 2);
            glm::vec3 n = glm::cross(m.getVertex(b) - m.getVertex(a), m.getVertex(c) - m.getVertex(a));
            if (glm::length(n) < 1e-5f) continue;                       // at a ball's poles, some triangles have no area
            CHECK(glm::dot(n, m.getNormal(a) + m.getNormal(b) + m.getNormal(c)) > 0);
            CHECK_NEAR(glm::length(m.getNormal(a)), 1, 1e-5);
            glm::vec2 t = m.getTexCoord(a);
            CHECK(t.x >= 0 && t.x <= 1 && t.y >= 0 && t.y <= 1);
        }
}
TEST_CASE(ball_hit_by_hand) {
    Ball s{ { 0, 0, -5 }, 2 };
    CHECK_NEAR(hitBall({ { 0, 0, 0 }, { 0, 0, -1 } }, s), 3, 1e-5);
    CHECK_NEAR(hitBall({ { 0, 1.2f, 0 }, { 0, 0, -1 } }, s), 5 - 1.6, 1e-5);   // a 3-4-5 triangle: 1.2, 1.6, 2
    CHECK_NEAR(hitBall({ { 0, 0, -5 }, { 0, 0, -1 } }, s), 2, 1e-5);           // from the middle, out
    CHECK(hitBall({ { 0, 0, 0 }, { 0, 0, 1 } }, s) == MISS);                   // behind
    CHECK(hitBall({ { 0, 2.1f, 0 }, { 0, 0, -1 } }, s) == MISS);
}
TEST_CASE(box_enter_by_hand) {
    Box b; b.lo = { 1, -1, -1 }; b.hi = { 3, 1, 1 };
    CHECK_NEAR(enterBox({ { 0, 0, 0 }, { 1, 0, 0 } }, b), 1, 1e-6);
    CHECK_NEAR(enterBox({ { 2, 0, 0 }, { 1, 0, 0 } }, b), 0, 1e-6);            // starts inside
    CHECK(enterBox({ { 0, 2, 0 }, { 1, 0, 0 } }, b) == MISS);                  // alongside, and it divides by no zero
    CHECK(enterBox({ { 4, 0, 0 }, { 1, 0, 0 } }, b) == MISS);                  // past it
    CHECK_NEAR(enterBox({ { 0, 0, 0 }, glm::normalize(glm::vec3(1, 0.5f, 0)) }, b), std::sqrt(1.25), 1e-5);
}
TEST_CASE(tree_gives_the_same_answer) {
    ofSeedRandom(7);
    int hits = 0; long asked = 0, all = 0;
    for (int count : { 0, 1, 2, 3, 50, 400 }) {
        std::vector<Ball> balls;
        for (int i = 0; i < count; i++) balls.push_back({ { ofRandom(-10, 10), ofRandom(-10, 10), ofRandom(-10, 10) }, ofRandom(0.1f, 2.5f) });
        Tree tree; tree.build(balls);
        for (int i = 0; i < 400; i++) {
            glm::vec3 from(ofRandom(-15, 15), ofRandom(-15, 15), ofRandom(-15, 15)), to(ofRandom(-9, 9), ofRandom(-9, 9), ofRandom(-9, 9));
            Ray r{ from, glm::normalize(to - from) };                          // some start inside the boxes, or inside a ball
            Found a = askEveryBall(r, balls), b = tree.find(r);
            CHECK(a.ball == b.ball);
            CHECK(a.t == b.t);
            hits += a.ball >= 0; asked += b.askedBalls + b.askedBoxes; all += a.askedBalls;
        }
    }
    CHECK(hits > 500);                  // otherwise the test shows nothing
    CHECK(asked * 2 < all);
}
TEST_CASE(tree_many_balls_in_one_spot) {
    std::vector<Ball> balls(40, Ball{ { 1, 1, 1 }, 1 });                       // no side is the longest: it must still finish
    Tree tree; tree.build(balls);
    CHECK_NEAR(tree.find({ { 1, 1, 5 }, { 0, 0, -1 } }).t, 3, 1e-5);
}
// In a closed room where every wall glows with 1 and sends back half, the light is 1 + 1/2 + 1/4 + ... everywhere,
// so a path with n bounces must find exactly 2 - 1/2^n. This is called a furnace test.
TEST_CASE(furnace) {
    Room room; room.open = false; room.lamp = 0; room.wallGlow = glm::vec3(1);
    room.back = room.left = room.right = glm::vec3(0.5f);
    Dice dice(3);
    for (int n = 0; n < 8; n++)
        for (int i = 0; i < 50; i++)
            CHECK_NEAR(room.follow({ { 0.1f, 0.2f, 0.3f }, randomDir() }, n, false, dice).x, 2 - std::pow(0.5, n), 1e-5);
}
// Straight under the lamp, a floor with paint p gets p E / pi, and the light E from a square lamp is known:
// 4 L (X / sqrt(1 + X X)) atan(X / sqrt(1 + X X)) with X = half side / height. (The four-corner form of the
// view factor from a small patch to a parallel rectangle: Howell's catalog, B-3.)
TEST_CASE(lamp_on_the_floor) {
    Room room; room.back = glm::vec3(0.5f); room.lampGlow = glm::vec3(10);
    double X = 0.4 / 2, k = X / std::sqrt(1 + X * X), E = 4 * 10 * k * std::atan(k), want = 0.5 * E / 3.14159265358979;
    for (bool aim : { false, true }) {
        Dice dice(11); double sum = 0; const int n = aim ? 20000 : 400000;
        for (int i = 0; i < n; i++) sum += room.follow({ { 0, 0, 0 }, { 0, -1, 0 } }, 1, aim, dice).x;
        CHECK_NEAR(sum / n, want, want * 0.03);
    }
}
TEST_CASE(aiming_at_the_lamp_changes_only_the_noise) {
    Room room; room.balls.push_back({ { { -0.4f, -0.6f, 0.2f }, 0.4f }, glm::vec3(0.8f) });
    double mean[2], spread[2]; const int n = 150000;
    Ray r{ { 0, 0, 3 }, glm::normalize(glm::vec3(0.1f, -0.25f, -1)) };
    for (int aim = 0; aim < 2; aim++) {
        Dice dice(5); double s = 0, q = 0;
        for (int i = 0; i < n; i++) { double x = room.follow(r, 4, aim == 1, dice).x; s += x; q += x * x; }
        mean[aim] = s / n; spread[aim] = std::sqrt(q / n - mean[aim] * mean[aim]);
    }
    CHECK_NEAR(mean[0], mean[1], 4 * (spread[0] + spread[1]) / std::sqrt((double)n));
    CHECK(mean[0] > 0.05 && spread[1] < 0.5 * spread[0]);
}
