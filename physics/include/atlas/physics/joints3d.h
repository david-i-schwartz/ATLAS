#pragma once
// atlas/physics/joints3d.h -- rods, cords, balls, and hinges between two bodies in 3D.
//
// This is joints2d.h with one more dimension. The easy way in is World3 in world3d.h.
#include "atlas/physics/body3d.h"
#include "atlas/physics/joints2d.h"

namespace atlas { namespace physics {

namespace detail {
// Bend b straight back to a, and sideB with it. How far is sideB from sideA then, about a? If b spins at w compared to a,
// the angle changes at dot(w, rate).
struct TwistOf { float angle; glm::vec3 rate; };
inline TwistOf twistOf(glm::vec3 a, glm::vec3 b, glm::vec3 sideA, glm::vec3 sideB) {
    float k = std::max(1.0f + glm::dot(a, b), 1e-6f);
    glm::vec3 back = sideB - (a + b) * (glm::dot(sideB, a) / k);        // sideB after the shortest turn from b to a
    return { std::atan2(glm::dot(glm::cross(sideA, back), a), glm::dot(sideA, back)), (a + b) / k };
}
} // namespace detail

struct Joint3 {
    enum Kind { Length, Ball, Hinge } kind = Ball;
    int a = 0, b = 0;                       // which bodies
    glm::vec3 atA{0.0f}, atB{0.0f};         // where it holds each one, from its center, in the body's own axes
    bool collide = false;                   // may the two bodies hit each other?

    float shortest = 0.0f, longest = 0.0f;  // Length: how close and how far apart the two points may be

    // Hinge: the line that it turns about, and a line square to that, in each body's own axes. The angle is from
    // sideA to sideB, so it is 0 at the start. Keep the limits between -3 and 3 radians. A motor works as in 2D.
    glm::vec3 axisA{0.0f}, axisB{0.0f}, sideA{0.0f}, sideB{0.0f};
    float least = -std::numeric_limits<float>::infinity(), most = std::numeric_limits<float>::infinity();
    float motorSpeed = 0.0f, motorTorque = 0.0f;

    // A Ball can have limits too, like a shoulder. bend is the largest angle between axisA and axisB. least and most are
    // for the twist: the angle about the axis that is left after b is bent straight back to line up with a.
    float bend = std::numeric_limits<float>::infinity();

    // The total pushes of the last step. Leave them here: the next step starts from them.
    Limits along;                           // Length: along the line between the points
    glm::vec3 push{0.0f};                   // Ball and Hinge: on b
    glm::vec2 line{0.0f};                   // Hinge: the twist that keeps the two axes in line
    Limits stop;                            // Ball and Hinge: the twist from the limits least and most
    Limits stopBend;                        // Ball: the twist from the limit bend
    float motor = 0.0f;                     // Hinge: the twist from the motor

    // Ia and Ib turn angular momentum into spin, in the world's axes: see worldInvInertia.
    void prepare(Body3& A, Body3& B, const glm::mat3& Ia, const glm::mat3& Ib, float dt, float share) {
        p = A.x + A.q * atA;
        q = B.x + B.q * atB;
        glm::vec3 d = q - p, ra = p - A.x, rb = q - B.x;
        float m = A.invMass + B.invMass;
        auto change = [&](glm::vec3 J) {    // how a push of J on b, and -J on a, changes the parting speed
            return J * m + glm::cross(Ia * glm::cross(ra, J), ra) + glm::cross(Ib * glm::cross(rb, J), rb);
        };
        if (kind == Length) {
            float length = glm::length(d);
            n = length > 0.0f ? d / length : glm::vec3(0.0f, 1.0f, 0.0f);
            float k = glm::dot(n, change(n));
            ease = k > 0.0f ? 1.0f / k : 0.0f;
            slow = -detail::allowedSpeed(length - shortest, share, dt);
            fast = detail::allowedSpeed(longest - length, share, dt);
            both(A, B, Ia, Ib, n * along.total());
            return;
        }
        glm::mat3 K(change({ 1, 0, 0 }), change({ 0, 1, 0 }), change({ 0, 0, 1 }));
        solve = glm::determinant(K) > 0.0f ? glm::inverse(K) : glm::mat3(0.0f);
        want = d * (-share / dt);
        both(A, B, Ia, Ib, push);
        if (kind == Ball) {
            if (hasLimits()) prepareLimits(A, B, Ia, Ib, dt, share);
            return;
        }

        axis = A.q * axisA;
        glm::vec3 other = B.q * axisB, side = A.q * sideA, sideOfB = B.q * sideB;
        t = side;
        u = glm::cross(axis, t);
        glm::mat3 I = Ia + Ib;
        glm::mat2 L(glm::dot(t, I * t), glm::dot(u, I * t), glm::dot(t, I * u), glm::dot(u, I * u));
        solveLine = glm::determinant(L) > 0.0f ? glm::inverse(L) : glm::mat2(0.0f);
        glm::vec3 back = glm::cross(other, axis) * (share / dt);     // the spin that brings b's axis back in line
        wantLine = { glm::dot(back, t), glm::dot(back, u) };

        float k = glm::dot(axis, I * axis), angle = std::atan2(glm::dot(glm::cross(side, sideOfB), axis), glm::dot(side, sideOfB));
        ease = k > 0.0f ? 1.0f / k : 0.0f;
        slow = -detail::allowedSpeed(angle - least, share, dt);
        fast = detail::allowedSpeed(most - angle, share, dt);
        strongest = motorTorque * dt;
        motor = std::clamp(motor, -strongest, strongest);
        twist(A, B, Ia, Ib, t * line.x + u * line.y + axis * (stop.total() + motor));
    }
    void visit(Body3& A, Body3& B, const glm::mat3& Ia, const glm::mat3& Ib) {
        if (kind == Length) {
            both(A, B, Ia, Ib, n * along.visit(glm::dot(velocityAt(B, q) - velocityAt(A, p), n), slow, fast, ease));
            return;
        }
        if (kind == Ball && hasLimits()) {
            glm::vec3 w = B.w - A.w;
            twist(A, B, Ia, Ib, axis * stop.visit(glm::dot(w, axis), slow, fast, ease));
            w = B.w - A.w;
            twist(A, B, Ia, Ib, t * stopBend.visit(glm::dot(w, t), -std::numeric_limits<float>::infinity(), fastBend, easeBend));
        }
        if (kind == Hinge) {
            float total = std::clamp(motor + (motorSpeed - glm::dot(B.w - A.w, axis)) * ease, -strongest, strongest);
            twist(A, B, Ia, Ib, axis * (total - motor));
            motor = total;
            twist(A, B, Ia, Ib, axis * stop.visit(glm::dot(B.w - A.w, axis), slow, fast, ease));
            glm::vec3 w = B.w - A.w;
            glm::vec2 more = solveLine * (wantLine - glm::vec2(glm::dot(w, t), glm::dot(w, u)));
            twist(A, B, Ia, Ib, t * more.x + u * more.y);
            line += more;
        }
        glm::vec3 more = solve * (want - (velocityAt(B, q) - velocityAt(A, p)));    // last, so that the points hold best
        both(A, B, Ia, Ib, more);
        push += more;
    }

private:
    glm::vec3 p{0.0f}, q{0.0f}, n{0.0f}, want{0.0f}, axis{0.0f}, t{0.0f}, u{0.0f};
    glm::vec2 wantLine{0.0f};
    glm::mat3 solve{0.0f};
    glm::mat2 solveLine{0.0f};
    float ease = 0.0f, slow = 0.0f, fast = 0.0f, strongest = 0.0f, easeBend = 0.0f, fastBend = 0.0f;

    bool hasLimits() const { return axisA != glm::vec3(0.0f); }
    void prepareLimits(Body3& A, Body3& B, const glm::mat3& Ia, const glm::mat3& Ib, float dt, float share) {
        glm::vec3 lineA = A.q * axisA, lineB = B.q * axisB, side = A.q * sideA;
        glm::vec3 square = glm::cross(lineA, lineB);
        float sine = glm::length(square), cosine = glm::dot(lineA, lineB);
        auto easeAbout = [&](glm::vec3 d) { float k = glm::dot(d, (Ia + Ib) * d); return k > 0.0f ? 1.0f / k : 0.0f; };

        t = sine > 1e-6f ? square / sine : side;            // spin of b about this line bends the joint more
        easeBend = easeAbout(t);
        fastBend = detail::allowedSpeed(bend - std::atan2(sine, cosine), share, dt);

        // Spin about the line halfway between the two axes changes the twist without bending. When they point opposite
        // ways the twist can't be told, so then it is left alone.
        detail::TwistOf now = detail::twistOf(lineA, lineB, side, B.q * sideB);
        axis = now.rate;
        ease = cosine > -0.99f ? easeAbout(axis) : 0.0f;
        if (ease == 0.0f) stop = {};
        slow = -detail::allowedSpeed(now.angle - least, share, dt);
        fast = detail::allowedSpeed(most - now.angle, share, dt);
        twist(A, B, Ia, Ib, axis * stop.total() + t * stopBend.total());
    }

    void both(Body3& A, Body3& B, const glm::mat3& Ia, const glm::mat3& Ib, glm::vec3 J) {
        A.v -= J * A.invMass;
        B.v += J * B.invMass;
        A.w -= Ia * glm::cross(p - A.x, J);
        B.w += Ib * glm::cross(q - B.x, J);
    }
    static void twist(Body3& A, Body3& B, const glm::mat3& Ia, const glm::mat3& Ib, glm::vec3 J) { A.w -= Ia * J; B.w += Ib * J; }
};

// Turns a point in the world into one in the body's own axes, for atA and atB.
inline glm::vec3 ownPoint(const Body3& b, glm::vec3 p) { return glm::conjugate(b.q) * (p - b.x); }

}} // namespace atlas::physics
