#pragma once
// atlas/physics/pid.h -- PID control: how hard to push, so that something goes where you want it and stays there.
//
// The push has three parts. P pulls toward the target, like a spring. D slows it down, like a damper. I slowly adds up
// what is left over, so that a steady load, such as a weight, can't hold it away from the target.
// T is float (an angle, or a height), glm::vec2, or glm::vec3.
#include <algorithm>
#include <cmath>
#include <limits>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

namespace atlas { namespace physics {

template <class T> struct Pid {
    float p = 0.0f, i = 0.0f, d = 0.0f;                         // how strong each part is
    float strongest = std::numeric_limits<float>::infinity();   // the longest push that it may give
    T sum{0.0f};                                                // what I has added up so far. Set it to 0 to start over

    // The push for this step. error is target - now, and speed is how fast the thing itself is moving. D works against
    // that speed and not against the change in the error, so a target that jumps does not kick.
    T push(T error, T speed, float dt) {
        T more = sum + error * dt, out = error * p + more * i - speed * d;
        float size = glm::length(out);
        // At its limit it can't do more, so I must not keep adding. If it did, it would push far past the target later.
        if (size <= strongest || glm::dot(out, error) < 0.0f) sum = more;
        return size > strongest ? out * (strongest / size) : out;
    }

    // The same, when you don't know the speed. It finds it from where the thing was one step ago.
    T follow(T target, T now, float dt) {
        T speed = started ? (now - before) / dt : T(0.0f);
        before = now;
        started = true;
        return push(target - now, speed, dt);
    }

private:
    T before{0.0f};
    bool started = false;
};

// Strengths that go to the target as fast as they can without swinging past it, for something that nothing else pushes.
// A larger quickness is faster: most of the way is done after about 3 / quickness seconds. Keep quickness * dt under 0.3.
// If the push has a limit, a high quickness flies past the target, because it brakes too late.
// To turn something, give its moment of inertia as the mass.
template <class T> Pid<T> springDamper(float mass, float quickness) {
    Pid<T> pid;
    pid.p = mass * quickness * quickness;
    pid.d = 2.0f * mass * quickness;
    return pid;
}

// The same with an I part, for when something else pushes too: a weight to carry, or wind. It goes past the target a
// little, because what I has added up must be used up again.
template <class T> Pid<T> springDamperAndSum(float mass, float quickness) {
    Pid<T> pid;
    pid.p = 3.0f * mass * quickness * quickness;
    pid.i = mass * quickness * quickness * quickness;
    pid.d = 3.0f * mass * quickness;
    return pid;
}

// The error for a heading, in radians: the short way around, from -pi to pi.
inline float turnTo(float now, float target) { return std::remainder(target - now, 6.28318531f); }

// The error for something turned in 3D: the line to turn about, in the world's axes, times the angle. The short way too.
inline glm::vec3 turnTo(glm::quat now, glm::quat target) {
    glm::quat q = target * glm::conjugate(now);
    if (q.w < 0.0f) q = -q;                                     // q and -q are the same turn
    glm::vec3 part(q.x, q.y, q.z);
    float s = glm::length(part);
    return s > 1e-9f ? part * (2.0f * std::atan2(s, q.w) / s) : part * 2.0f;
}

}} // namespace atlas::physics
