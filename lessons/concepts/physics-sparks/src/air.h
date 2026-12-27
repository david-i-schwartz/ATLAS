#pragma once
// air.h -- sparks, smoke, and snow, and the air that carries them, with no drawing.
// main.cpp draws them, and the tests check them.
#include "atlas/physics/particles.h"

struct Air {
    enum Scene { Sparks, Smoke, Snow };

    int scene = Sparks;
    atlas::physics::Particles<glm::vec2> bits;
    atlas::physics::Emitter<glm::vec2> source;
    atlas::physics::Gusts<glm::vec2> gusts{ 1.0f, 1.5f, 1.5f };         // about 1 m/s, 1.5 m wide, and 1.5 s long
    atlas::physics::Swirl swirl;
    float gusty = 1.0f, breeze = 0.0f;          // how strong the gusts are, and a steady wind to the right, m/s
    bool swirling = false;                      // is the swirl on?
    glm::vec2 half{ 8, 5 };                     // the picture is 16 m by 10 m, and the ground is at y = 0

    void start(int which) {
        scene = which;
        bits = {};
        source = {};
        gusty = which == Sparks ? 0.0f : 1.0f;
        breeze = 0.0f;
        swirling = false;
        swirl = { { 0, 5 }, 4.0f, 1.2f };
        if (which == Sparks) {
            bits.gravity = { 0, -9.81f };
            bits.drag = 0.4f;
            source.x = { 0, 1.5f };
            source.v = { 0, 7 };
            source.spread = 3;
            source.rate = 500;
            source.life = 1.8f;
            source.lifeSpread = 0.7f;
        }
        if (which == Smoke) {
            bits.gravity = { 0, 2.5f };         // hot air rises
            bits.drag = 2.5f;                   // so smoke settles to 1 m/s
            source.x = { 0, 0.5f };
            source.size = 0.25f;
            source.v = { 0, 1 };
            source.spread = 0.4f;
            source.rate = 220;
            source.life = 6;
            source.lifeSpread = 1.5f;
        }
        if (which == Snow) {
            bits.gravity = { 0, -9.81f };
            bits.drag = 8;                      // so snow falls at about 1.2 m/s
            source.size = 0.3f;
            source.spread = 0.3f;
            source.rate = 180;
            source.life = 14;
        }
    }

    glm::vec2 wind(glm::vec2 p) const {
        glm::vec2 air(breeze, 0.0f);
        if (gusty > 0.0f) air += gusts(p) * gusty;
        if (swirling) air += swirl(p);
        return air;
    }

    void step(float dt) {
        gusts.time += dt;
        bits.wind = [this](glm::vec2 p) { return wind(p); };
        if (scene == Snow) source.x = { chance(-half.x - 2, half.x + 2), 2 * half.y + 0.5f };      // anywhere along the top
        bits.step(dt);
        source.emit(bits, dt);
        if (scene == Sparks) bounce(bits, atlas::physics::Plane<glm::vec2>{ { 0, 1 }, 0 }, 0.5f, 0.2f);
        if (scene == Snow) for (auto& p : bits.all) if (p.x.y < 0.0f) p.age = p.life;               // it melts on the ground
    }
    void burst(int count) { source.burst(bits, count); }

private:
    atlas::physics::Chance chance;
};
