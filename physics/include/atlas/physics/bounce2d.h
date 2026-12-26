#pragma once
// atlas/physics/bounce2d.h -- what to do about a hit, for bodies that do not spin.
//
// Find a Hit with overlap2d.h first. Then call pushApart, and then bounce.
#include "atlas/physics/overlap2d.h"

namespace atlas { namespace physics {

struct Mover {
    glm::vec2 x{0.0f};      // position of the center
    glm::vec2 v{0.0f};      // velocity
    float invMass = 0.0f;   // 1 / mass. 0 means that nothing can move it, like a wall
};

// Moves the bodies apart along the hit, the lighter one farther.
// share: how much of the overlap to fix, from 0 to 1.
inline void pushApart(Mover& a, Mover& b, const Hit& hit, float share = 1.0f) {
    float sum = a.invMass + b.invMass;
    if (sum == 0.0f) return;
    glm::vec2 move = hit.n * (share * hit.depth / sum);
    a.x -= move * a.invMass;
    b.x += move * b.invMass;
}

// Changes the velocities, but only if the bodies are closing. Returns the size of the push (the impulse).
// restitution: 1 keeps all of the closing speed, and 0 keeps none.
inline float bounce(Mover& a, Mover& b, glm::vec2 n, float restitution) {
    float sum = a.invMass + b.invMass;
    float closing = -glm::dot(b.v - a.v, n);
    if (sum == 0.0f || closing <= 0.0f) return 0.0f;
    float j = (1.0f + restitution) * closing / sum;
    a.v -= n * (j * a.invMass);
    b.v += n * (j * b.invMass);
    return j;
}

}} // namespace atlas::physics
