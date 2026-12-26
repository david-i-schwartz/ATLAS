#pragma once
// crates.h -- crates in a tower, a wall, or a pyramid, with no drawing. main.cpp draws them, and the tests check them.
#include "atlas/physics/world3d.h"

struct Crates {
    atlas::physics::World3 world;                   // solid 0 is the ground
    const float half = 0.25f;                       // a crate is 0.5 m on each side

    void clear() {
        world.solids.clear();
        world.touches.clear();                      // they belong to the old solids
        world.solids.push_back(atlas::physics::makeBox3({ 0, -5, 0 }, { 30, 5, 30 }, 0));
    }
    void crate(float across, float bottom, float mass = 10) {
        world.solids.push_back(atlas::physics::makeBox3({ across, bottom + half, 0 }, glm::vec3(half), mass));
    }
    void tower(int high) {
        clear();
        for (int k = 0; k < high; ++k) crate(0, 2 * half * k);
    }
    void wall(int wide, int high) {                 // like bricks: each row is shifted by half a crate
        clear();
        for (int row = 0; row < high; ++row)
            for (int k = 0; k < wide; ++k) crate((k - 0.5f * (wide - 1) + (row % 2 ? 0.25f : -0.25f)) * 2.04f * half, 2 * half * row);
    }
    void pyramid(int high) {
        clear();
        for (int row = 0; row < high; ++row)
            for (int k = 0; k < high - row; ++k) crate((k - 0.5f * (high - row - 1)) * 2.04f * half, 2 * half * row);
    }
    void throwBall(glm::vec3 from, glm::vec3 velocity, float mass = 20) {
        atlas::physics::Solid3 ball = atlas::physics::makeBall3(from, 0.2f, mass);
        ball.v = velocity;
        world.solids.push_back(ball);
    }

    float fastest() const {
        float most = 0.0f;
        for (const auto& s : world.solids) most = std::max(most, glm::length(s.v));
        return most;
    }
    // The force on each touching point, in newtons: the push of one step, over the length of the step.
    float weightOnGround(float dt) const {
        float sum = 0.0f;
        for (const auto& t : world.touches) if (t.a == 0) sum += t.jn / dt;
        return sum;
    }
};
