#pragma once
// atlas/physics/body3d.h -- a 3D body: how it moves, and how it turns.
//
// Turning in 3D is harder than in 2D. With nothing pushing on it, a body keeps its angular momentum, but its
// spin changes as it turns, unless it spins about one of its own main axes. That is why a thrown phone tumbles.
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

namespace atlas { namespace physics {

struct Body3 {
    glm::vec3 x{0.0f};                      // position of the center
    glm::vec3 v{0.0f};                      // velocity
    glm::quat q{1.0f, 0.0f, 0.0f, 0.0f};    // how it is turned. The parts are w, x, y, z
    glm::vec3 w{0.0f};                      // spin, in radians per second, about the world's axes
    float invMass = 0.0f;                   // 1 / mass. 0 means that nothing can move it
    glm::vec3 invMoments{0.0f};             // 1 / each moment of inertia, about the body's own axes. 0 means that nothing can turn it
};

// The moments of inertia of a solid box about its own x, y, and z. half: half of each side.
inline glm::vec3 boxMoments(float mass, glm::vec3 half) {
    glm::vec3 s = half * half;
    return glm::vec3(s.y + s.z, s.x + s.z, s.x + s.y) * (mass / 3.0f);
}

// The same for a capsule that lies along its own y axis: half is half the distance between its two ends, not counting the
// round caps. With half = 0 it is a solid ball.
inline glm::vec3 capsuleMoments(float mass, float half, float r) {
    float tube = 2.0f * half, ball = 4.0f / 3.0f * r;                       // their volumes, over pi r^2
    float mt = mass * tube / (tube + ball), mb = mass - mt, rr = r * r;
    float along = 0.5f * mt * rr + 0.4f * mb * rr;
    float across = mt * (0.25f * rr + half * half / 3.0f) + mb * (0.4f * rr + half * half + 0.75f * half * r);
    return { across, along, across };
}

// 1 / inertia as a matrix in the world's axes: it turns angular momentum into spin.
inline glm::mat3 worldInvInertia(const Body3& b) {
    glm::mat3 R = glm::mat3_cast(b.q), D(0.0f);
    for (int k = 0; k < 3; ++k) D[k][k] = b.invMoments[k];
    return R * D * glm::transpose(R);
}

inline glm::vec3 velocityAt(const Body3& b, glm::vec3 p) { return b.v + glm::cross(b.w, p - b.x); }

// The angular momentum about the body's own center.
inline glm::vec3 angularMomentum(const Body3& b) {
    glm::mat3 R = glm::mat3_cast(b.q);
    glm::vec3 own = glm::transpose(R) * b.w;
    for (int k = 0; k < 3; ++k) own[k] = b.invMoments[k] > 0.0f ? own[k] / b.invMoments[k] : 0.0f;
    return R * own;
}

// q after a spin w for a time dt. Each step stretches q a little, so its length is set back to 1.
inline glm::quat turned(glm::quat q, glm::vec3 w, float dt) {
    return glm::normalize(q + glm::quat(0.0f, w.x, w.y, w.z) * q * (0.5f * dt));
}

// Turns a body for one step with nothing pushing on it. It keeps the angular momentum, and it uses the spin
// from halfway through the step, which is far more accurate than the spin from the start.
inline void turn(Body3& b, float dt) {
    if (b.invMoments == glm::vec3(0.0f)) { b.q = turned(b.q, b.w, dt); return; }    // a moving platform: its spin is set by hand
    glm::vec3 L = angularMomentum(b);
    auto spin = [&](glm::quat q) {
        glm::mat3 R = glm::mat3_cast(q);
        return R * ((glm::transpose(R) * L) * b.invMoments);
    };
    b.w = spin(turned(b.q, b.w, 0.5f * dt));
    b.q = turned(b.q, b.w, dt);
    b.w = spin(b.q);
}

}} // namespace atlas::physics
