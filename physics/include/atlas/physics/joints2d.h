#pragma once
// atlas/physics/joints2d.h -- rods, cords, and hinges between two bodies in 2D.
//
// The easy way in is World in world2d.h: addRod, addCord, and addHinge make joints, and step() keeps them.
// This file is how one joint works. As with stacking, each joint corrects the speeds at its own two points,
// and visiting all of the joints several times brings them close to right together.
#include "atlas/physics/body2d.h"
#include <algorithm>
#include <limits>

namespace atlas { namespace physics {

// Two one-sided pushes: one keeps a speed from being too slow, and one keeps it from being too fast.
struct Limits {
    float up = 0.0f, down = 0.0f;       // the total push of each so far this step: up >= 0, and down <= 0

    // Returns the change in push that brings `speed` between slow and fast. ease: the push that changes the speed by 1.
    float visit(float speed, float slow, float fast, float ease) {
        if (ease == 0.0f) return 0.0f;
        float before = up + down;
        up = std::max(0.0f, up + (slow - speed) * ease);
        speed += (up + down - before) / ease;
        down = std::min(0.0f, down + (fast - speed) * ease);
        return up + down - before;
    }
    float total() const { return up + down; }
};

namespace detail {
// How fast may a length or an angle change, if it has `room` left before its limit? It may use up all of the room in one
// step. If it is already past the limit (room < 0), it must come back by a share of that.
inline float allowedSpeed(float room, float share, float dt) { return (room > 0.0f ? room : share * room) / dt; }
} // namespace detail

struct Joint {
    enum Kind { Length, Hinge } kind = Hinge;
    int a = 0, b = 0;                       // which bodies
    glm::vec2 atA{0.0f}, atB{0.0f};         // where it holds each one, from its center, in the body's own axes
    bool collide = false;                   // may the two bodies hit each other?

    // Length: how close and how far apart the two points may be. A rod has the same number twice.
    float shortest = 0.0f, longest = 0.0f;

    // Hinge: how far b may turn from where it started, as seen from a, in radians. And a motor, which is off when its
    // torque is 0. It turns b at motorSpeed (radians per second), with at most motorTorque (newton meters).
    float start = 0.0f;                     // b.angle - a.angle when the joint was made
    float least = -std::numeric_limits<float>::infinity(), most = std::numeric_limits<float>::infinity();
    float motorSpeed = 0.0f, motorTorque = 0.0f;

    // The total pushes of the last step, in newton-seconds. Divide by dt for the force. Leave them here: the next step starts from them.
    Limits along;                           // Length: along the line between the points. Below 0, it pulls them together
    glm::vec2 push{0.0f};                   // Hinge: on b
    Limits stop;                            // Hinge: the twist from the angle limits
    float motor = 0.0f;                     // Hinge: the twist from the motor

    // Call once before the visits of each step. share: how much of an error to fix in each step.
    void prepare(Body& A, Body& B, float dt, float share) {
        p = A.x + turnedBy(A.angle, atA);
        q = B.x + turnedBy(B.angle, atB);
        glm::vec2 d = q - p, ra = p - A.x, rb = q - B.x;
        float m = A.invMass + B.invMass, i = A.invInertia, j = B.invInertia;
        if (kind == Length) {
            float length = glm::length(d);
            n = length > 0.0f ? d / length : glm::vec2(0.0f, 1.0f);
            float x = cross(ra, n), y = cross(rb, n), k = m + x * x * i + y * y * j;
            ease = k > 0.0f ? 1.0f / k : 0.0f;
            slow = -detail::allowedSpeed(length - shortest, share, dt);
            fast = detail::allowedSpeed(longest - length, share, dt);
            both(A, B, n * along.total());
        } else {
            glm::mat2 K(m + ra.y * ra.y * i + rb.y * rb.y * j, -ra.x * ra.y * i - rb.x * rb.y * j,
                        -ra.x * ra.y * i - rb.x * rb.y * j, m + ra.x * ra.x * i + rb.x * rb.x * j);
            solve = glm::determinant(K) > 0.0f ? glm::inverse(K) : glm::mat2(0.0f);
            want = d * (-share / dt);
            ease = i + j > 0.0f ? 1.0f / (i + j) : 0.0f;
            float turnedSoFar = B.angle - A.angle - start;
            slow = -detail::allowedSpeed(turnedSoFar - least, share, dt);
            fast = detail::allowedSpeed(most - turnedSoFar, share, dt);
            strongest = motorTorque * dt;
            motor = std::clamp(motor, -strongest, strongest);
            both(A, B, push);
            twist(A, B, stop.total() + motor);
        }
    }
    void visit(Body& A, Body& B) {
        if (kind == Length) {
            both(A, B, n * along.visit(glm::dot(velocityAt(B, q) - velocityAt(A, p), n), slow, fast, ease));
            return;
        }
        float total = std::clamp(motor + (motorSpeed - (B.w - A.w)) * ease, -strongest, strongest);
        twist(A, B, total - motor);
        motor = total;
        twist(A, B, stop.visit(B.w - A.w, slow, fast, ease));
        glm::vec2 more = solve * (want - (velocityAt(B, q) - velocityAt(A, p)));    // last, so that the points hold best
        both(A, B, more);
        push += more;
    }

private:
    glm::vec2 p{0.0f}, q{0.0f}, n{0.0f}, want{0.0f};    // the two points, the line between them, and the parting speed to reach
    glm::mat2 solve{0.0f};                              // turns a change in speed into the push that makes it
    float ease = 0.0f, slow = 0.0f, fast = 0.0f, strongest = 0.0f;

    static glm::vec2 turnedBy(float angle, glm::vec2 r) {
        float c = std::cos(angle), s = std::sin(angle);
        return { c * r.x - s * r.y, s * r.x + c * r.y };
    }
    void both(Body& A, Body& B, glm::vec2 J) { pushAt(A, -J, p); pushAt(B, J, q); }
    static void twist(Body& A, Body& B, float J) { A.w -= J * A.invInertia; B.w += J * B.invInertia; }
};

// Turns a point in the world into one in the body's own axes, for atA and atB.
inline glm::vec2 ownPoint(const Body& b, glm::vec2 p) {
    float c = std::cos(b.angle), s = std::sin(b.angle);
    glm::vec2 r = p - b.x;
    return { c * r.x + s * r.y, -s * r.x + c * r.y };
}

}} // namespace atlas::physics
