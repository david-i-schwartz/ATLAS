#pragma once
// igme/integrators.h -- four ways to step x'' = a(x). Used by example 19 and the unit tests.
#include "ofMain.h"
#include <utility>

namespace igme {

struct Body2 { glm::vec2 p, v, pPrev; bool hasPrev = false; };
enum class Integrator { Euler, SemiImplicit, Verlet, RK4 };
inline const char* integratorName(Integrator i) { switch (i) { case Integrator::Euler: return "explicit Euler"; case Integrator::SemiImplicit: return "semi-implicit Euler"; case Integrator::Verlet: return "Verlet"; default: return "RK4"; } }

template <class Accel> void stepEuler(Body2& b, float h, Accel accel) {         // position with the OLD velocity, then velocity
    glm::vec2 a = accel(b.p); b.p += b.v * h; b.v += a * h;
}
template <class Accel> void stepSemiImplicit(Body2& b, float h, Accel accel) {  // velocity first, then position with the NEW velocity
    b.v += accel(b.p) * h; b.p += b.v * h;
}
template <class Accel> void stepVerlet(Body2& b, float h, Accel accel) {        // no velocity in the update; recovered afterwards
    if (!b.hasPrev) { b.pPrev = b.p - b.v * h + accel(b.p) * (0.5f * h * h); b.hasPrev = true; }   // a proper start: x(-h) = x - v h + a h^2 / 2
    glm::vec2 pNew = 2.f * b.p - b.pPrev + accel(b.p) * h * h;
    b.v = (pNew - b.pPrev) / (2 * h); b.pPrev = b.p; b.p = pNew;
}
template <class Accel> void stepRK4(Body2& b, float h, Accel accel) {           // four slope estimates across the step, weighted 1 2 2 1
    auto f = [&](glm::vec2 p, glm::vec2 v) { return std::make_pair(v, accel(p)); };
    auto [k1p, k1v] = f(b.p, b.v);
    auto [k2p, k2v] = f(b.p + k1p * (h * 0.5f), b.v + k1v * (h * 0.5f));
    auto [k3p, k3v] = f(b.p + k2p * (h * 0.5f), b.v + k2v * (h * 0.5f));
    auto [k4p, k4v] = f(b.p + k3p * h, b.v + k3v * h);
    b.p += (k1p + 2.f * k2p + 2.f * k3p + k4p) * (h / 6);
    b.v += (k1v + 2.f * k2v + 2.f * k3v + k4v) * (h / 6);
}
template <class Accel> void step(Integrator which, Body2& b, float h, Accel accel) {
    switch (which) {
    case Integrator::Euler:        stepEuler(b, h, accel); break;
    case Integrator::SemiImplicit: stepSemiImplicit(b, h, accel); break;
    case Integrator::Verlet:       stepVerlet(b, h, accel); break;
    case Integrator::RK4:          stepRK4(b, h, accel); break;
    }
}

} // namespace igme
