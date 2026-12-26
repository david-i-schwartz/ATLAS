#pragma once
// atlas/physics/friction2d.h -- one hit between two bodies that can spin, with bounce and friction together.
//
// For each hit: find the contacts (contacts2d.h), call collide at the meeting point, and then pushApart.
#include "atlas/physics/body2d.h"

namespace atlas { namespace physics {

struct Push {
    float jn = 0.0f;        // the push along n, never negative
    float jt = 0.0f;        // the push along the surface, from friction
    bool grips = false;     // true if friction stopped the sliding, false if the point still slides (or there was no hit)
};

// Changes the velocities and spins, but only if the bodies are closing at p.
// n: unit vector from a toward b. restitution: 0 to 1. mu: the friction coefficient, and 0 means no friction.
//
// The bounce and the friction are solved together, because each one changes the other's speed. Doing the
// bounce first and the friction after leaves the wrong bounce, and sometimes leaves the point still closing.
// A known weakness: with friction, this simple rule for restitution can add a little energy in some hits.
inline Push collide(Body& a, Body& b, glm::vec2 p, glm::vec2 n, float restitution, float mu) {
    glm::vec2 t(-n.y, n.x), ra = p - a.x, rb = p - b.x;
    glm::vec2 u = velocityAt(b, p) - velocityAt(a, p);
    float un = glm::dot(u, n), ut = glm::dot(u, t);     // closing speed (negative) and sliding speed
    float im = a.invMass + b.invMass;

    // How much a push of 1 along n, or along t, changes each speed.
    float an = cross(ra, n), at = cross(ra, t), bn = cross(rb, n), bt = cross(rb, t);
    float knn = im + an * an * a.invInertia + bn * bn * b.invInertia;
    float ktt = im + at * at * a.invInertia + bt * bt * b.invInertia;
    float knt = an * at * a.invInertia + bn * bt * b.invInertia;
    if (un >= 0.0f || knn == 0.0f) return {};
    float want = -(1.0f + restitution) * un;            // the change in speed that the bounce needs

    // Try to grip: two equations, for the right bounce and no sliding. (If a body can only turn, the two equations
    // can be the same one. Then det is 0 up to rounding, and the bounce is done alone.)
    Push out;
    float det = knn * ktt - knt * knt;
    if (det > 1e-5f * knn * ktt) {
        out.jn = (want * ktt + ut * knt) / det;
        out.jt = -(ut * knn + want * knt) / det;
        out.grips = std::abs(out.jt) <= mu * out.jn;
    }
    // Past the friction limit, it slides, and friction is as strong as it can be: mu times the push along n.
    if (!out.grips) {
        float s = out.jt > 0.0f ? mu : out.jt < 0.0f ? -mu : 0.0f;
        out.jn = want / (knn + s * knt);
        out.jt = s * out.jn;
    }

    glm::vec2 J = n * out.jn + t * out.jt;
    pushAt(a, -J, p);
    pushAt(b, J, p);
    return out;
}

}} // namespace atlas::physics
