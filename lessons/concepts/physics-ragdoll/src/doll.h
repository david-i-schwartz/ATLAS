#pragma once
// doll.h -- a body made of capsules and joints, and stairs to fall down, with no drawing.
// main.cpp draws it, and the tests check it.
#include "atlas/physics/world3d.h"

struct Doll {
    atlas::physics::World3 world;
    int firstPart = 0;                              // the solids before this one are the ground and the stairs
    float stiffness = 1.0f;                         // how fast spin dies out, per second. Real joints rub
    float loose = 1.0f;                             // 1: the usual limits. 2: joints that bend twice as far

    enum Part { Hips, Chest, Head, ArmL, ForearmL, ArmR, ForearmR, ThighL, ShinL, ThighR, ShinR, Parts };
    const atlas::physics::Solid3& part(int which) const { return world.solids[std::size_t(firstPart + which)]; }

    Doll() { world.friction = 0.4f; }
    void start() {
        using namespace atlas::physics;
        world.solids.clear();
        world.joints.clear();
        world.touches.clear();                      // they belong to the old solids
        world.passes = 30;
        world.solids.push_back(makeBox3({ 0, -5, 0 }, { 30, 5, 30 }, 0));
        const int steps = 8;
        for (int k = 0; k < steps; ++k) {           // the top one is at the back. Each is 0.25 m high and 0.4 m deep
            float top = 0.25f * (steps - k), back = k ? 0.4f * (k - 1) : -3.0f, front = 0.4f * k;
            world.solids.push_back(makeBox3({ 0, 0.5f * top, 0.5f * (back + front) }, { 2, 0.5f * top, 0.5f * (front - back) }, 0));
        }
        firstPart = int(world.solids.size());
        body({ 0, 2.0f, -0.35f });
        push({ 0, 0, 2.5f });
    }

    // Standing, with its feet at `at`, its arms out to the sides, and its face toward +z.
    void body(glm::vec3 at) {
        using glm::vec3;
        limb(at + vec3(-0.08f, 1.00f, 0), at + vec3(0.08f, 1.00f, 0), 0.13f, 14);           // hips, lying across
        limb(at + vec3(-0.10f, 1.33f, 0), at + vec3(0.10f, 1.33f, 0), 0.15f, 22);           // chest
        limb(at + vec3(0, 1.62f, 0), at + vec3(0, 1.68f, 0), 0.10f, 5);
        for (float s : { -1.0f, 1.0f }) {
            limb(at + vec3(s * 0.31f, 1.40f, 0), at + vec3(s * 0.51f, 1.40f, 0), 0.05f, 2.2f);
            limb(at + vec3(s * 0.61f, 1.40f, 0), at + vec3(s * 0.83f, 1.40f, 0), 0.04f, 1.5f);
        }
        for (float s : { -1.0f, 1.0f }) {
            limb(at + vec3(s * 0.11f, 0.82f, 0), at + vec3(s * 0.11f, 0.58f, 0), 0.08f, 8);
            limb(at + vec3(s * 0.11f, 0.44f, 0), at + vec3(s * 0.11f, 0.07f, 0), 0.06f, 4);
        }
        // Balls can bend every way, up to a limit. Hinges turn about one line, and only one way.
        ball(Hips, Chest, at + vec3(0, 1.16f, 0), { 0, 1, 0 }, 0.5f, 0.4f);
        ball(Chest, Head, at + vec3(0, 1.50f, 0), { 0, 1, 0 }, 0.6f, 1.0f);
        ball(Chest, ArmL, at + vec3(-0.26f, 1.40f, 0), { -1, 0, 0 }, 1.4f, 0.8f);
        ball(Chest, ArmR, at + vec3(0.26f, 1.40f, 0), { 1, 0, 0 }, 1.4f, 0.8f);
        ball(Hips, ThighL, at + vec3(-0.11f, 0.90f, 0), { 0, -1, 0 }, 1.2f, 0.4f);
        ball(Hips, ThighR, at + vec3(0.11f, 0.90f, 0), { 0, -1, 0 }, 1.2f, 0.4f);
        hinge(ArmL, ForearmL, at + vec3(-0.56f, 1.40f, 0), { 0, 1, 0 });                    // elbows bend forward
        hinge(ArmR, ForearmR, at + vec3(0.56f, 1.40f, 0), { 0, -1, 0 });
        hinge(ThighL, ShinL, at + vec3(-0.11f, 0.51f, 0), { 1, 0, 0 });                     // and knees bend back
        hinge(ThighR, ShinR, at + vec3(0.11f, 0.51f, 0), { 1, 0, 0 });
    }

    void step(float dt) {
        world.step(dt);
        for (auto& s : world.solids) s.w *= 1.0f / (1.0f + stiffness * dt);
    }
    void push(glm::vec3 velocity) {                 // most on the chest, so that it tips over
        for (int k = 0; k < Parts; ++k) world.solids[std::size_t(firstPart + k)].v += velocity * (k == Chest || k == Head ? 1.0f : 0.4f);
    }

    // How far is the worst joint pulled apart, in meters?
    float gap() const {
        float worst = 0.0f;
        for (const auto& j : world.joints) {
            const auto &a = world.solids[std::size_t(j.a)], &b = world.solids[std::size_t(j.b)];
            worst = std::max(worst, glm::length(a.x + a.q * j.atA - b.x - b.q * j.atB));
        }
        return worst;
    }

private:
    void limb(glm::vec3 a, glm::vec3 b, float radius, float mass) { world.solids.push_back(atlas::physics::makeCapsule3(a, b, radius, mass)); }
    void ball(int a, int b, glm::vec3 p, glm::vec3 axis, float bend, float twist) {
        world.addBall(firstPart + a, firstPart + b, p, axis, std::min(3.0f, bend * loose), std::min(3.0f, twist * loose));
    }
    void hinge(int a, int b, glm::vec3 p, glm::vec3 axis) {
        atlas::physics::Joint3& j = world.addHinge(firstPart + a, firstPart + b, p, axis);
        j.least = 0.0f;
        j.most = 2.3f;
    }
};
