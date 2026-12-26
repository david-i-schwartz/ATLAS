#pragma once
// atlas/physics/world2d.h -- boxes and circles that fall, slide, rest, and stack, and joints that hold them together.
//
// Put solids in a World, and call step() with a fixed time step. Each step finds every point where two
// solids touch, and then goes around all of the points several times, adjusting the push at each one.
//
// The answer is close, not exact. If a stack that should stand creeps or falls, use a shorter step or more
// passes. Fast, small solids can jump past each other between steps, because nothing checks the path between.
#include "atlas/physics/contacts2d.h"
#include "atlas/physics/friction2d.h"
#include "atlas/physics/joints2d.h"
#include <vector>

namespace atlas { namespace physics {

// A Body with a shape: a circle if radius is above 0, and a box if not.
struct Solid : Body {
    glm::vec2 half{0.0f};       // half of the width, half of the height
    float radius = 0.0f;
};

// mass 0 makes a solid that nothing can move, like a floor.
inline Solid makeBox(glm::vec2 center, glm::vec2 half, float mass, float angle = 0.0f) {
    Solid s;
    s.x = center;
    s.half = half;
    s.angle = angle;
    if (mass > 0.0f) { s.invMass = 1.0f / mass; s.invInertia = 1.0f / boxInertia(mass, half); }
    return s;
}
inline Solid makeCircle(glm::vec2 center, float radius, float mass) {
    Solid s;
    s.x = center;
    s.radius = radius;
    if (mass > 0.0f) { s.invMass = 1.0f / mass; s.invInertia = 1.0f / discInertia(mass, radius); }
    return s;
}
// A fixed point with no size, to hang things from. Nothing hits it.
inline Solid makePin(glm::vec2 at) { return makeBox(at, glm::vec2(0.0f), 0.0f); }
inline bool isPin(const Solid& s) { return s.radius == 0.0f && s.half == glm::vec2(0.0f); }

inline std::optional<Contacts> contacts(const Solid& a, const Solid& b) {
    Circle ca{ a.x, a.radius }, cb{ b.x, b.radius };
    Box ba{ a.x, a.half, a.angle }, bb{ b.x, b.half, b.angle };
    if (a.radius > 0.0f) return b.radius > 0.0f ? contacts(ca, cb) : contacts(ca, bb);
    return b.radius > 0.0f ? contacts(ba, cb) : contacts(ba, bb);
}

// One point where two solids touch, and the pushes there.
struct Touch {
    int a = 0, b = 0;               // which solids. n points from a toward b
    glm::vec2 p{0.0f}, n{0.0f};
    float depth = 0.0f;
    float jn = 0.0f, jt = 0.0f;     // the total push so far this step, along n and along the surface
    float want = 0.0f;              // the parting speed that the push must reach
    float easeN = 0.0f, easeT = 0.0f;   // the push that changes the speed by 1, along n and along the surface

    glm::vec2 t() const { return { -n.y, n.x }; }
};

struct World {
    std::vector<Solid> solids;
    std::vector<Touch> touches;     // from the last step. Leave them here: the next step starts from their pushes
    std::vector<Joint> joints;

    glm::vec2 gravity{0.0f, -9.81f};
    float friction = 0.5f;
    float restitution = 0.0f;
    int passes = 10;                // more passes hold taller and heavier stacks
    float calm = 1.0f;              // no bounce when closing slower than this (m/s), so that a stack can rest
    float share = 0.2f;             // how much of the overlap to fix in each step
    float allowed = 0.005f;         // overlap to leave alone (m), so that resting solids keep touching
    float sameWithin = 0.05f;           // a point that moved less than this (m) is the same point as a step ago

    void step(float dt) {
        for (Solid& s : solids) if (s.invMass > 0.0f) s.v += gravity * dt;
        findTouches(dt);
        for (Joint& j : joints) j.prepare(solids[j.a], solids[j.b], dt, share);     // these also start from the pushes of the last step
        for (const Touch& c : touches) push(c, c.jn, c.jt);     // start from the pushes of the last step
        for (int k = 0; k < passes; ++k) {
            for (Joint& j : joints) j.visit(solids[j.a], solids[j.b]);
            for (Touch& c : touches) visit(c);                  // after the joints, so that nothing sinks into the floor
        }
        for (Solid& s : solids) {
            s.x += s.v * dt;
            s.angle += s.w * dt;
        }
    }

    // Each of these joins solids a and b, where they are now. The points p and q are places in the world. To change a
    // joint, such as its limits or its motor, use what comes back, or joints[...]. Adding another joint can move it.
    Joint& addHinge(int a, int b, glm::vec2 p) {
        Joint j;
        j.kind = Joint::Hinge;
        j.start = solids[b].angle - solids[a].angle;
        return join(j, a, b, p, p);
    }
    Joint& addRod(int a, int b, glm::vec2 p, glm::vec2 q) {     // p on a and q on b stay as far apart as they are now
        Joint& j = addCord(a, b, p, q, glm::length(q - p));
        j.shortest = j.longest;
        return j;
    }
    Joint& addCord(int a, int b, glm::vec2 p, glm::vec2 q, float length) {      // no farther apart than length
        Joint j;
        j.kind = Joint::Length;
        j.longest = length;
        return join(j, a, b, p, q);
    }

private:
    Joint& join(Joint j, int a, int b, glm::vec2 p, glm::vec2 q) {
        j.a = a;
        j.b = b;
        j.atA = ownPoint(solids[a], p);
        j.atB = ownPoint(solids[b], q);
        joints.push_back(j);
        return joints.back();
    }
    bool heldApart(int a, int b) const {        // joined solids pass through each other, unless the joint says otherwise
        for (const Joint& j : joints) if (!j.collide && ((j.a == a && j.b == b) || (j.a == b && j.b == a))) return true;
        return false;
    }
    glm::vec2 parting(const Touch& c) const { return velocityAt(solids[c.b], c.p) - velocityAt(solids[c.a], c.p); }
    void push(const Touch& c, float jn, float jt) {
        glm::vec2 J = c.n * jn + c.t() * jt;
        pushAt(solids[c.a], -J, c.p);
        pushAt(solids[c.b], J, c.p);
    }
    // 1 / (how much a push of 1 along u at this point changes the speed there)
    float ease(const Touch& c, glm::vec2 u) const {
        const Solid &a = solids[c.a], &b = solids[c.b];
        float x = cross(c.p - a.x, u), y = cross(c.p - b.x, u);
        float k = a.invMass + b.invMass + x * x * a.invInertia + y * y * b.invInertia;
        return k > 0.0f ? 1.0f / k : 0.0f;
    }

    void findTouches(float dt) {
        std::vector<Touch> last;
        last.swap(touches);
        int count = int(solids.size());
        for (int i = 0; i < count; ++i)
            for (int j = i + 1; j < count; ++j) {       // every pair. A big world needs a grid or a tree here
                const Solid &a = solids[i], &b = solids[j];
                if (a.invMass + b.invMass + a.invInertia + b.invInertia == 0.0f || isPin(a) || isPin(b)) continue;
                std::optional<Contacts> found = contacts(a, b);
                if (!found || heldApart(i, j)) continue;
                for (int k = 0; k < found->count; ++k) {
                    Touch c;
                    c.a = i;
                    c.b = j;
                    c.p = found->at[k].p;
                    c.depth = found->at[k].depth;
                    c.n = found->hit.n;
                    c.easeN = ease(c, c.n);
                    c.easeT = ease(c, c.t());
                    float closing = -glm::dot(parting(c), c.n);
                    c.want = share / dt * std::max(0.0f, c.depth - allowed);
                    if (closing > calm) c.want = std::max(c.want, restitution * closing);
                    float best = sameWithin;
                    for (const Touch& q : last) {
                        float d = glm::length(q.p - c.p);
                        if (q.a == i && q.b == j && d < best) {
                            best = d;
                            c.jn = q.jn;
                            c.jt = q.jt;
                        }
                    }
                    touches.push_back(c);
                }
            }
    }

    // One visit to one point. The limits are on the total push, so a visit may also take some push back.
    void visit(Touch& c) {
        float limit = friction * c.jn;
        float jt = std::clamp(c.jt - glm::dot(parting(c), c.t()) * c.easeT, -limit, limit);
        push(c, 0.0f, jt - c.jt);
        c.jt = jt;
        float jn = std::max(0.0f, c.jn + (c.want - glm::dot(parting(c), c.n)) * c.easeN);     // never a pull
        push(c, jn - c.jn, 0.0f);
        c.jn = jn;
    }
};

}} // namespace atlas::physics
