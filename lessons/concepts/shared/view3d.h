#pragma once
// view3d.h -- what the 3-D physics examples share: a camera that goes around the scene, and how to draw the solids of a World3.
#include "atlas/core.h"
#include "atlas/physics/world3d.h"
#include <algorithm>
#include <cmath>
#include <vector>

// Drag to go around the target, and scroll to go closer or farther.
struct View {
    atlas::Camera camera;
    glm::vec3 target{0.0f};
    float distance = 10, around = 0.6f, up = 0.35f;     // meters, and radians

    void place() {
        glm::vec3 out(std::cos(up) * std::sin(around), std::sin(up), std::cos(up) * std::cos(around));
        camera.setClip(0.05f, 200.0f);
        camera.setPosition(target + out * distance);
        camera.lookAt(target);
    }
    void drag(glm::vec2 by) {                           // in pixels
        around -= by.x * 0.008f;
        up = std::clamp(up + by.y * 0.008f, 0.02f, 1.5f);
    }
    void scroll(float amount) { distance = std::clamp(distance * std::pow(0.9f, amount), 1.5f, 60.0f); }

    // The direction from the camera through a place in the window.
    glm::vec3 through(glm::vec2 pixel) const {
        return glm::normalize(camera.screenToWorld({ pixel.x, pixel.y, 0.9f }) - camera.position());
    }
};

inline atlas::Color darker(atlas::Color c, float share) { return { int(c.r * share), int(c.g * share), int(c.b * share), c.a }; }

// There are no lights, so each solid is drawn in one color, and its edges in a darker one.
inline void drawBox(const atlas::physics::Solid3& s, atlas::Color c) {
    {
        atlas::Push keep;
        atlas::mult(glm::translate(glm::mat4(1.0f), s.x) * glm::mat4_cast(s.q) * glm::scale(glm::mat4(1.0f), s.half * 2.0f));
        atlas::color(c);
        atlas::box({ 0, 0, 0 }, 1);
    }
    atlas::color(darker(c, 0.45f));
    auto corner = [&](int k) {                          // a hair outside, so that the face does not hide the line
        return s.x + s.q * ((s.half + glm::vec3(0.003f)) * glm::vec3(k & 1 ? 1 : -1, k & 2 ? 1 : -1, k & 4 ? 1 : -1));
    };
    for (int k = 0; k < 8; ++k)
        for (int bit : { 1, 2, 4 }) if (!(k & bit)) atlas::line(corner(k), corner(k | bit));
}

// A ball gets three rings, so that you can see it roll. A capsule is a row of balls that overlap.
inline void drawRound(const atlas::physics::Solid3& s, atlas::Color c) {
    atlas::physics::Capsule3 shape = asCapsule(s);
    int balls = 1 + int(std::ceil(glm::length(shape.b - shape.a) / (0.5f * s.radius)));
    atlas::color(c);
    for (int k = 0; k < balls; ++k) atlas::sphere(balls == 1 ? s.x : glm::mix(shape.a, shape.b, float(k) / float(balls - 1)), s.radius);
    if (balls > 1) return;
    atlas::color(darker(c, 0.45f));
    for (int axis = 0; axis < 3; ++axis)
        for (int k = 0; k < 24; ++k) {
            auto at = [&](int i) {
                glm::vec3 p(0.0f);
                p[(axis + 1) % 3] = std::cos(0.2618f * i);
                p[(axis + 2) % 3] = std::sin(0.2618f * i);
                return s.x + s.q * p * (s.radius + 0.004f);
            };
            atlas::line(at(k), at(k + 1));
        }
}
inline void drawSolid(const atlas::physics::Solid3& s, atlas::Color c) { if (s.radius > 0.0f) drawRound(s, c); else drawBox(s, c); }

// Lines on the ground, 1 m apart.
inline void drawGround(int reach) {
    atlas::color(75, 80, 90);
    for (int k = -reach; k <= reach; ++k) {
        atlas::line(glm::vec3(k, 0, -reach), glm::vec3(k, 0, reach));
        atlas::line(glm::vec3(-reach, 0, k), glm::vec3(reach, 0, k));
    }
}
