#pragma once
// chains.h -- a heavy ball on a chain, a bridge, and a windmill, with no drawing.
// main.cpp draws them, and the tests check them.
#include "atlas/physics/world2d.h"
#include <algorithm>
#include <cmath>
#include <vector>

struct Chains {
    atlas::physics::World world;
    float ballMass = 200.0f;            // kg. Each link of its chain is 4 kg
    float slowing = 0.5f;               // how fast the links slow down, per second. Real joints rub, and these don't
    float motor = 0.0f;                 // N m, for the windmill
    int ball = -1;                      // which solid is the heavy ball, or -1
    int firstCrate = 0;                 // the solids from here on are crates

    // A long, tight chain trembles if there are few passes, or if each step fixes a big share of the error.
    Chains() { world.passes = 30; world.share = 0.05f; }

    // A heavy ball on a chain, pulled to the side, and a wall of crates.
    void wrecker(int links = 8) {
        clear();
        ground();
        const float link = 0.5f;
        glm::vec2 top{ -1, 6.2f }, out = glm::normalize(glm::vec2(-1, -0.35f));
        int before = add(atlas::physics::makePin(top));
        for (int i = 0; i < links; ++i) {
            int next = add(atlas::physics::makeBox(top + out * (link * (float(i) + 0.5f)), { 0.5f * link, 0.06f }, 4.0f, std::atan2(out.y, out.x)));
            world.addHinge(before, next, top + out * (link * float(i)));
            before = next;
        }
        glm::vec2 end = top + out * (link * float(links));
        ball = add(atlas::physics::makeCircle(end + out * 0.5f, 0.5f, ballMass));
        world.addHinge(before, ball, end);
        firstCrate = int(world.solids.size());
        for (int j = 0; j < 6; ++j)
            for (int i = 0; i < 3; ++i) crate({ 1.4f + 0.62f * float(i), 0.3f + 0.6f * float(j) });
    }

    // Planks between two posts. The last joint is a cord with some slack, because a tight, straight bridge can't hold weight.
    void bridge(int planks = 10) {
        clear();
        ground();
        const float plank = 0.8f, y = 3;
        float left = -0.5f * plank * float(planks) - 0.1f;
        add(atlas::physics::makeBox({ left - 1.2f, 0.5f * y }, { 1, 0.5f * y }, 0));
        add(atlas::physics::makeBox({ -left + 1.2f, 0.5f * y }, { 1, 0.5f * y }, 0));
        int before = add(atlas::physics::makePin({ left, y })), last = add(atlas::physics::makePin({ -left, y }));
        for (int i = 0; i < planks; ++i) {
            int next = add(atlas::physics::makeBox({ left + plank * (float(i) + 0.5f), y }, { 0.5f * plank, 0.06f }, 10));
            world.addHinge(before, next, { left + plank * float(i), y });
            before = next;
        }
        world.addCord(before, last, { left + plank * float(planks), y }, { -left, y }, 0.4f);
        firstCrate = int(world.solids.size());
        for (int i = 0; i < 4; ++i) crate({ -1.5f + float(i), y + 1.5f + 0.4f * float(i) });
    }

    // A motor turns four blades, which knock crates around. Each blade also carries a short chain.
    void windmill() {
        clear();
        ground();
        glm::vec2 hub{ 0, 3.4f };
        int pin = add(atlas::physics::makePin(hub));
        int wheel = add(atlas::physics::makeCircle(hub, 0.35f, 40));
        world.addHinge(pin, wheel, hub).motorSpeed = -2.5f;             // radians per second. Below 0 is clockwise
        mill = int(world.joints.size()) - 1;
        for (int k = 0; k < 4; ++k) {
            glm::vec2 out{ std::cos(1.5707963f * float(k)), std::sin(1.5707963f * float(k)) };
            int blade = add(atlas::physics::makeBox(hub + out * 1.2f, { 0.8f, 0.08f }, 10, 1.5707963f * float(k)));
            atlas::physics::Joint& j = world.addHinge(wheel, blade, hub);
            j.least = j.most = 0;                                       // a hinge that can't turn is a weld
            int before = blade;
            for (int i = 0; i < 3; ++i) {
                int next = add(atlas::physics::makeBox(hub + out * (2.2f + 0.4f * float(i)), { 0.2f, 0.05f }, 1.5f, 1.5707963f * float(k)));
                world.addHinge(before, next, hub + out * (2.0f + 0.4f * float(i)));
                before = next;
            }
        }
        motor = 600;
        firstCrate = int(world.solids.size());
        for (int i = 0; i < 6; ++i) crate({ -1.6f + 0.64f * float(i), 0.3f });
    }

    int crate(glm::vec2 at) { return add(atlas::physics::makeBox(at, { 0.3f, 0.3f }, 15)); }

    void step(float dt) {
        if (mill >= 0) world.joints[std::size_t(mill)].motorTorque = motor;
        if (ball >= 0) {
            atlas::physics::Solid& b = world.solids[std::size_t(ball)];
            b.invMass = 1.0f / ballMass;
            b.invInertia = 1.0f / atlas::physics::discInertia(ballMass, b.radius);
        }
        world.step(dt);
        for (int i = 0; i < firstCrate; ++i) {
            auto& s = world.solids[std::size_t(i)];
            if (i == ball) continue;
            s.v *= 1.0f / (1.0f + slowing * dt);
            s.w *= 1.0f / (1.0f + slowing * dt);
        }
    }

    // How far is the worst joint pulled apart, in meters?
    float gap() const {
        float worst = 0.0f;
        for (const auto& j : world.joints) {
            glm::vec2 p = place(j.a, j.atA), q = place(j.b, j.atB);
            float apart = glm::length(q - p);
            worst = std::max(worst, j.kind == atlas::physics::Joint::Hinge ? apart : apart - j.longest);
        }
        return worst;
    }
    // Where is a point of a solid, given in its own axes?
    glm::vec2 place(int i, glm::vec2 own) const {
        const auto& s = world.solids[std::size_t(i)];
        float c = std::cos(s.angle), n = std::sin(s.angle);
        return s.x + glm::vec2(c * own.x - n * own.y, n * own.x + c * own.y);
    }
    // How hard a joint pulls, in newtons.
    float pull(const atlas::physics::Joint& j, float dt) const {
        return (j.kind == atlas::physics::Joint::Hinge ? glm::length(j.push) : std::abs(j.along.total())) / dt;
    }

private:
    int mill = -1;                      // which joint has the motor, or -1
    void clear() {
        world.solids.clear();
        world.joints.clear();
        world.touches.clear();
        ball = mill = -1;
    }
    void ground() { add(atlas::physics::makeBox({ 0, -1 }, { 30, 1 }, 0)); }
    int add(const atlas::physics::Solid& s) { world.solids.push_back(s); return int(world.solids.size()) - 1; }
};
