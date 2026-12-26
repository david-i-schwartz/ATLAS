#pragma once
// table.h -- billiard balls on a table, with no drawing. main.cpp draws it, and the tests check it.
//
// Seen from above, in meters. The middle of the table is (0, 0). The balls slide and bounce, but have no spin.
#include "atlas/physics/bounce2d.h"
#include "atlas/physics/pairs.h"
#include "atlas/physics/rays.h"
#include <vector>

const float BALL = 0.028575f;                       // radius of a pool ball: 2 1/4 inches across

// Where the cue ball would be when it first touches something, and which way that something would go.
struct Aim {
    glm::vec2 ghost{0.0f};
    int ball = -1;                                  // -1: it reaches a cushion first
    glm::vec2 push{0.0f};                           // from the ghost to the ball that it touches
};

struct Table {
    glm::vec2 half{ 1.27f, 0.635f };                // half of a 9-foot table: 2.54 m by 1.27 m
    std::vector<atlas::physics::Mover> balls;       // ball 0 is the cue ball
    float restitution = 0.95f;                      // how much of the closing speed two balls keep
    float cushion = 0.75f;                          // and a ball and a cushion
    float slowing = 0.1f;                           // rolling takes this much off the speed each second (m/s)
    bool grid = false;                              // find the close pairs with a grid, or look at every pair?

    int looked = 0;                                 // pairs of balls that needed a hit test in the last step
    long hits = 0;                                  // hits between balls since the start

    void add(glm::vec2 x, glm::vec2 v = glm::vec2(0.0f)) { balls.push_back({ x, v, 1.0f / 0.17f }); }

    // ---- four ways to start, from one ball to many ----
    void clear() { balls.clear(); hits = 0; }
    void one() { clear(); add({ -0.8f, 0.0f }); }
    void two() { one(); add({ 0.3f, 0.0f }); }
    void rack() {                                   // 15 balls in a triangle, almost touching
        one();
        float gap = 2.0f * BALL + 0.0002f;
        for (int row = 0; row < 5; ++row)
            for (int k = 0; k <= row; ++k) add({ 0.6f + row * gap * 0.8661f, (k - 0.5f * row) * gap });
    }
    void many(int across, int up) {                 // in rows, each with its own velocity
        clear();
        for (int i = 0; i < across; ++i)
            for (int j = 0; j < up; ++j) {
                glm::vec2 x(half.x * (2.0f * (i + 0.5f) / across - 1.0f), half.y * (2.0f * (j + 0.5f) / up - 1.0f));
                float turn = 2.4f * balls.size();
                add(x, glm::vec2(std::cos(turn), std::sin(turn)));
            }
    }

    // ---- one step ----
    void step(float dt) {
        using namespace atlas::physics;
        for (Mover& b : balls) {
            float speed = glm::length(b.v);
            if (speed <= slowing * dt) { b.v = glm::vec2(0.0f); continue; }
            b.v -= b.v * (slowing * dt / speed);
            b.x += b.v * dt;
        }
        for (Pair pair : closePairs()) {
            Mover &a = balls[pair.first], &b = balls[pair.second];
            std::optional<Hit> hit = overlap(Circle{ a.x, BALL }, Circle{ b.x, BALL });
            if (!hit) continue;
            pushApart(a, b, *hit);
            if (bounce(a, b, hit->n, restitution) > 0.0f) ++hits;
        }
        for (Mover& b : balls)
            for (int k = 0; k < 2; ++k) {           // the cushions on the left and right, and then the two others
                float most = half[k] - BALL;
                if (std::abs(b.x[k]) <= most) continue;
                b.x[k] = b.x[k] > 0.0f ? most : -most;
                if (b.x[k] * b.v[k] > 0.0f) b.v[k] *= -cushion;
            }
    }
    std::vector<atlas::physics::Pair> closePairs() {
        std::vector<atlas::physics::Pair> pairs;
        if (grid) {
            std::vector<atlas::physics::Bounds> around;
            for (const auto& b : balls) around.push_back(bounds(atlas::physics::Circle{ b.x, BALL }));
            pairs = atlas::physics::gridPairs(around, 4.0f * BALL);
        } else {
            for (int i = 0; i < int(balls.size()); ++i)
                for (int j = i + 1; j < int(balls.size()); ++j) pairs.push_back({ i, j });
        }
        looked = int(pairs.size());
        return pairs;
    }

    // ---- aiming ----
    // The middle of the cue ball moves along a line. It touches a ball when it gets within two radii of that ball's middle,
    // so this casts a ray at circles that are twice as large.
    Aim aim(glm::vec2 way) const {
        atlas::physics::Ray<glm::vec2> ray{ balls[0].x, glm::normalize(way) };
        float t = 1e9f;
        for (int k = 0; k < 2; ++k)
            if (ray.dir[k] != 0.0f) t = std::min(t, ((ray.dir[k] > 0.0f ? 1.0f : -1.0f) * (half[k] - BALL) - ray.from[k]) / ray.dir[k]);
        Aim out;
        for (int i = 1; i < int(balls.size()); ++i) {
            auto hit = cast(ray, atlas::physics::Circle{ balls[i].x, 2.0f * BALL });
            if (hit && hit->t < t) { t = hit->t; out.ball = i; }
        }
        out.ghost = ray.from + ray.dir * t;
        if (out.ball >= 0) out.push = glm::normalize(balls[out.ball].x - out.ghost);
        return out;
    }

    float energy() const {                          // of motion, in joules
        float sum = 0.0f;
        for (const auto& b : balls) sum += 0.5f * glm::dot(b.v, b.v) / b.invMass;
        return sum;
    }
    bool still() const { return energy() == 0.0f; }
};
