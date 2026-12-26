#pragma once
// atlas/physics/body2d.h -- a 2D body that can spin.
#include "atlas/physics/bounce2d.h"

namespace atlas { namespace physics {

// A Mover that also turns, so pushApart works on it too. Leave invMass and invInertia at 0 for a floor or a wall.
struct Body : Mover {
    float angle = 0.0f;         // radians
    float w = 0.0f;             // spin, in radians per second. Positive turns x toward y
    float invInertia = 0.0f;    // 1 / moment of inertia about the center. 0 means that nothing can turn it
};

// Moments of inertia about the center, for solid shapes of even density.
inline float boxInertia(float mass, glm::vec2 half) { return mass * glm::dot(half, half) / 3.0f; }
inline float discInertia(float mass, float radius) { return 0.5f * mass * radius * radius; }

inline float cross(glm::vec2 a, glm::vec2 b) { return a.x * b.y - a.y * b.x; }
inline glm::vec2 cross(float w, glm::vec2 r) { return { -w * r.y, w * r.x }; }

// The velocity of the point of the body that is at p now.
inline glm::vec2 velocityAt(const Body& b, glm::vec2 p) { return b.v + cross(b.w, p - b.x); }

// A sudden push J (an impulse, in newton-seconds) at the point p. It changes the velocity and the spin.
inline void pushAt(Body& b, glm::vec2 J, glm::vec2 p) {
    b.v += J * b.invMass;
    b.w += cross(p - b.x, J) * b.invInertia;
}

}} // namespace atlas::physics
