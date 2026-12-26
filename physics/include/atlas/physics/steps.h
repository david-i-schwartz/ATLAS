#pragma once
// atlas/physics/steps.h -- five ways to move a point forward by one time step.
//
// Each function takes a position x, a velocity v, a time step dt in seconds, and accel(x), which returns
// the acceleration at a position. It changes x and v in place. V can be glm::vec2 or glm::vec3.
// dt may change from one step to the next, though a fixed dt keeps energy steadier.
#include <glm/glm.hpp>

namespace atlas { namespace physics {

// Explicit Euler: moves with the old velocity. Simple, but it adds energy to springs and orbits.
template <class V, class Accel> void stepEuler(V& x, V& v, float dt, Accel accel) {
    V a = accel(x);
    x += v * dt;
    v += a * dt;
}

// Semi-implicit Euler: velocity first, then moves with the new velocity. The usual choice in games.
template <class V, class Accel> void stepSemiImplicitEuler(V& x, V& v, float dt, Accel accel) {
    v += accel(x) * dt;
    x += v * dt;
}

// Midpoint (second-order Runge-Kutta): uses the slope halfway through the step.
template <class V, class Accel> void stepMidpoint(V& x, V& v, float dt, Accel accel) {
    V xMid = x + v * (0.5f * dt);
    V vMid = v + accel(x) * (0.5f * dt);
    x += vMid * dt;
    v += accel(xMid) * dt;
}

// Velocity Verlet: averages the acceleration at both ends of the step.
template <class V, class Accel> void stepVerlet(V& x, V& v, float dt, Accel accel) {
    V a = accel(x);
    x += v * dt + a * (0.5f * dt * dt);
    v += (a + accel(x)) * (0.5f * dt);
}

// Fourth-order Runge-Kutta: four slopes, weighted 1, 2, 2, 1.
template <class V, class Accel> void stepRK4(V& x, V& v, float dt, Accel accel) {
    float half = 0.5f * dt;
    V v1 = v,             a1 = accel(x);
    V v2 = v + a1 * half, a2 = accel(x + v1 * half);
    V v3 = v + a2 * half, a3 = accel(x + v2 * half);
    V v4 = v + a3 * dt,   a4 = accel(x + v3 * dt);
    x += (v1 + (v2 + v3) * 2.0f + v4) * (dt / 6.0f);
    v += (a1 + (a2 + a3) * 2.0f + a4) * (dt / 6.0f);
}

}} // namespace atlas::physics
