#pragma once
// threads.h -- a flag, a cloth that falls on a ball, and a rope with a weight, with no drawing.
// main.cpp draws them, and the tests check them.
#include "atlas/physics/overlap3d.h"
#include "atlas/physics/springs.h"
#include <algorithm>
#include <cmath>
#include <vector>

struct Threads {
    enum Way { Springs, Implicit, FixedLengths };

    atlas::physics::Net<glm::vec3> net;
    atlas::physics::Sphere ball;                // radius 0: there is no ball
    int nx = 0, ny = 0;                         // squares in the cloth. 0: it is a rope
    int way = Implicit;
    int passes = 20;                            // for FixedLengths
    float stiffness = 600.0f;                   // N/m, for each spring of the cloth. The rope is much stiffer
    int steps = 0;                              // how many steps the last frame took

    // Its left side is tied to a pole.
    void flag() {
        cloth({ 0, 3, 0 }, { 2.4f, 0, 0 }, { 0, -1.5f, 0 }, 24, 15, 0.4f);
        for (int j = 0; j <= ny; ++j) hold(at(0, j));
        net.wind = { 6, 0, 1.5f };
    }
    // Nothing holds it.
    void drop() {
        cloth({ -1.2f, 2.6f, -1.2f }, { 2.4f, 0, 0 }, { 0, 0, 2.4f }, 24, 24, 0.6f);
        ball = { { 0, 1.2f, 0 }, 0.8f };
    }
    // It starts level, and swings. The weight is 10 times as heavy as the rope.
    void rope() {
        *this = settings();
        net = atlas::physics::makeRope(glm::vec3(0, 3.2f, 0), glm::vec3(2, 3.2f, 0), 2.0f, 20, 0.3f, RopeTimes * stiffness, 0.5f);
        net.air = 0.001f;
        hold(0);
        net.points.back().im = 1.0f / 3.0f;
    }

    void hold(int i) { net.points[std::size_t(i)].im = 0.0f; net.points[std::size_t(i)].v = glm::vec3(0.0f); }
    void letGo() { for (auto& p : net.points) if (p.im == 0.0f) p.im = net.points[1].im > 0.0f ? net.points[1].im : 300.0f; }
    int at(int i, int j) const { return j * (nx + 1) + i; }

    // Moves by one frame. Springs need many short steps, and the other two ways take a fixed few.
    void frame(float dt) {
        using namespace atlas::physics;
        setStiffness();
        steps = way == Springs ? std::min(1000, int(std::ceil(dt / (0.9f * longestStep(net))))) : 4;
        float h = dt / float(steps);
        for (int k = 0; k < steps; ++k) {
            if (way == Springs) stepSprings(net, h);
            if (way == Implicit) stepSpringsImplicit(net, h);
            if (way == FixedLengths) stepFixedLengths(net, h, passes);
            hit(h);
        }
    }

    // The most that any thread is stretched, as a share of its length. The threads run along and down, not across the squares.
    float stretch() const {
        float most = 0.0f;
        for (const auto& s : net.springs) if (!s.push) most = std::max(most, atlas::physics::springState(net, s).length / s.rest - 1.0f);
        return most;
    }

    static constexpr float RopeTimes = 20;      // the whole rope is this many times as stiff as one spring of the cloth
    static constexpr float Skin = 0.03f;        // each point keeps this far away from what it hits, in meters

private:
    Threads settings() const {
        Threads fresh;
        fresh.way = way;
        fresh.passes = passes;
        fresh.stiffness = stiffness;
        return fresh;
    }
    void cloth(glm::vec3 corner, glm::vec3 across, glm::vec3 down, int sx, int sy, float mass) {
        *this = settings();
        nx = sx;
        ny = sy;
        net = atlas::physics::makeCloth(corner, across, down, nx, ny, mass, stiffness, 0.05f);
        for (auto& s : net.springs) if (s.push) { s.k *= 0.02f; s.c *= 0.1f; }          // thin cloth folds easily
        net.air = 0.002f;
    }
    void setStiffness() {
        for (auto& s : net.springs) s.k = nx == 0 ? RopeTimes * stiffness * 20 : s.push ? 0.02f * stiffness : stiffness;
    }

    // Every point is a small sphere against the ball and the ground. Friction takes away part of the sliding.
    void hit(float dt) {
        for (auto& p : net.points) {
            if (p.im == 0.0f) continue;
            atlas::physics::Sphere point{ p.x, Skin };
            if (ball.r > 0.0f)
                if (auto in = overlap(ball, point)) block(p, in->n, in->depth, dt);
            if (p.x.y < Skin) block(p, { 0, 1, 0 }, Skin - p.x.y, dt);
        }
    }
    static void block(atlas::physics::NetPoint<glm::vec3>& p, glm::vec3 n, float depth, float dt) {
        p.x += n * depth;
        float into = std::min(glm::dot(p.v, n), 0.0f);
        glm::vec3 slide = p.v - n * glm::dot(p.v, n);
        float speed = glm::length(slide), slower = 0.4f * (-into) + 2.0f * dt;         // m/s that friction can take away
        p.v -= n * into;
        if (speed > 0.0f) p.v -= slide * std::min(1.0f, slower / speed);
    }
};
