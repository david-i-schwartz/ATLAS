#pragma once
// level.h -- a small level with walls, a player, and guards, with no drawing.
// main.cpp draws it, and the tests check it.
#include "atlas/physics/bsp.h"
#include "atlas/physics/closest.h"
#include <algorithm>
#include <cmath>
#include <vector>

struct Level {
    using Wall = atlas::physics::Segment<glm::vec2>;
    static constexpr float Wide = 16, Deep = 12, Radius = 0.3f;     // meters: the level, and the player
    std::vector<Wall> walls;
    atlas::physics::Bsp<glm::vec2> bsp;

    glm::vec2 me{ 2, 2 };
    float heading = 0.6f;                       // radians, counterclockwise from x

    struct Guard { glm::vec2 a, b, x; bool back; };                 // it walks from a to b, and back again
    std::vector<Guard> guards{ { { 9, 1 }, { 15, 1 }, { 9, 1 }, false }, { { 9, 11 }, { 9, 4.5f }, { 9, 11 }, false }, { { 1, 7.7f }, { 6, 7.7f }, { 1, 7.7f }, false } };

    std::vector<atlas::physics::Bsp<glm::vec2>::Found> marks;       // where the shots hit

    Level() {
        // The room is a hole in solid ground, so its walls go the other way around from those of a solid shape.
        add({ { { 0, 0 }, { 7, 0 }, { 7, 4 }, { 7.4f, 4 }, { 7.4f, 0 }, { 16, 0 }, { 16, 7 }, { 11, 7 }, { 11, 7.4f }, { 16, 7.4f },
                { 16, 12 }, { 7.4f, 12 }, { 7.4f, 8.6f }, { 7, 8.6f }, { 7, 12 }, { 0, 12 } } }, true);
        add({ { { 3.5f, 4.2f }, { 4.6f, 5.3f }, { 3.5f, 6.4f }, { 2.4f, 5.3f } } });                                         // a pillar on its corner
        add({ { { 10, 2.4f }, { 13.5f, 2.4f }, { 13.5f, 2.9f }, { 10.5f, 2.9f }, { 10.5f, 5 }, { 10, 5 } } });               // an L
        add({ { { 2, 9.2f }, { 5, 9.2f }, { 3.5f, 10.6f } } });                                                              // a wedge
        std::vector<glm::vec2> round;
        for (int k = 0; k < 8; ++k) round.push_back(glm::vec2(12.4f, 9.8f) + 0.8f * glm::vec2(std::cos(0.7853982f * float(k)), std::sin(0.7853982f * float(k))));
        add({ round });
        bsp = atlas::physics::Bsp<glm::vec2>(walls);
    }

    glm::vec2 ahead() const { return { std::cos(heading), std::sin(heading) }; }

    // Walk in the direction of the heading, and slide along any wall that is in the way.
    void walk(float speed, float dt) {
        me += ahead() * (speed * dt);
        for (int pass = 0; pass < 4; ++pass)
            for (const Wall& w : walls) {
                glm::vec2 off = me - atlas::physics::closest(me, w);
                float far = glm::length(off);
                if (far > 0.0f && far < Radius) me += off * (Radius / far - 1.0f);
            }
    }
    void moveGuards(float dt) {
        for (Guard& g : guards) {
            glm::vec2 way = (g.back ? g.a : g.b) - g.x;
            float far = glm::length(way), go = 1.2f * dt;           // 1.2 meters per second
            if (far <= go) { g.x += way; g.back = !g.back; } else g.x += way * (go / far);
        }
    }
    bool seen(const Guard& g) const { return bsp.sees(g.x, me); }

    // Shoot straight ahead. The ray stops at the first wall.
    void shoot() {
        auto found = bsp.cast({ me, ahead(), 100.0f });
        if (!found) return;
        marks.push_back(*found);
        if (marks.size() > 30) marks.erase(marks.begin());
    }

private:
    void add(const atlas::physics::Polygon& shape, bool room = false) {
        for (Wall w : atlas::physics::walls(shape)) {
            if (room) std::swap(w.a, w.b);
            walls.push_back(w);
        }
    }
};
