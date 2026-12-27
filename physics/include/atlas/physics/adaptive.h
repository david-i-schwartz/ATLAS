#pragma once
// atlas/physics/adaptive.h -- a time step that picks its own length: short where the motion is hard, and long where it is easy.
//
// Good for orbits, cannon shots, and answers that you want to trust. In a game loop with many things that touch, a fixed
// step from steps.h is simpler, and it repeats exactly.
//
// Each small step finds the answer twice, once to third order and once to second order. The difference tells how far off
// it may be. (P. Bogacki and L. F. Shampine, "A 3(2) pair of Runge-Kutta formulas", 1989.)
#include <algorithm>
#include <cmath>
#include <glm/glm.hpp>

namespace atlas { namespace physics {

struct Adaptive {
    float allowed = 1e-4f;      // how far off one small step may be, in your units of length, and of speed too
    int mostSteps = 10000;      // the most small steps that one call may take, about
    // What the last call did:
    float next = 0.0f;          // the length that it would try next. The next call starts from it
    int steps = 0, retries = 0;
    bool close = true;          // false if it had to go on with steps that were off by more than `allowed`
};

// Moves x and v forward by dt, in as many small steps as it needs. accel(x) returns the acceleration at a position, as in
// steps.h. The errors of the small steps add up, so the end can be off by more than `allowed`.
template <class V, class Accel> void stepAdaptive(V& x, V& v, float dt, Accel accel, Adaptive& how) {
    how.steps = how.retries = 0;
    how.close = true;
    if (!(dt > 0.0f)) return;
    const float shortest = dt / float(how.mostSteps);
    float h = how.next > 0.0f ? how.next : dt;
    double left = dt;
    V a1 = accel(x);
    while (left > 0.0) {
        h = std::max(h, shortest);
        bool last = h >= left * 0.9999;
        float s = last ? float(left) : h;

        V v1 = v;
        V v2 = v + a1 * (0.5f * s),  a2 = accel(x + v1 * (0.5f * s));
        V v3 = v + a2 * (0.75f * s), a3 = accel(x + v2 * (0.75f * s));
        V dx = (v1 * 2.0f + v2 * 3.0f + v3 * 4.0f) * (s / 9.0f), dv = (a1 * 2.0f + a2 * 3.0f + a3 * 4.0f) * (s / 9.0f);
        V v4 = v + dv,               a4 = accel(x + dx);
        V offX = (v1 * -5.0f + v2 * 6.0f + v3 * 8.0f - v4 * 9.0f) * (s / 72.0f);
        V offV = (a1 * -5.0f + a2 * 6.0f + a3 * 8.0f - a4 * 9.0f) * (s / 72.0f);

        // The error grows with the cube of the step, so this is the step that would just do, and a little shorter.
        float off = std::max(glm::length(offX), glm::length(offV)) / how.allowed;
        float better = off < 1e-3f ? 5.0f : off < 1e6f ? std::clamp(0.9f / std::cbrt(off), 0.2f, 5.0f) : 0.2f;    // off may be NaN
        bool good = off <= 1.0f;
        if (!good && s > shortest) { h = s * better; ++how.retries; continue; }
        if (!good) how.close = false;
        x += dx;
        v = v4;
        a1 = a4;                // the last slope of this step is the first slope of the next one
        left = last ? 0.0 : left - s;
        ++how.steps;
        h = last && better >= 1.0f ? std::max(h, s * better) : s * better;      // a last step is cut short, which does not make h too long
    }
    how.next = h;
}

}} // namespace atlas::physics
