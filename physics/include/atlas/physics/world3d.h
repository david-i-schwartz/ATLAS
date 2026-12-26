#pragma once
// atlas/physics/world3d.h -- 3D boxes that fall, tumble, slide, rest, and stack, and joints that hold them together.
//
// This is world2d.h again with one more dimension, and the same limits: the answer is close, not exact, it
// tests every pair, and fast, small boxes can jump past each other between steps.
#include "atlas/physics/body3d.h"
#include "atlas/physics/contacts3d.h"
#include "atlas/physics/joints3d.h"

namespace atlas { namespace physics {

struct Solid3 : Body3 {
    glm::vec3 half{0.0f};       // half of each side
};

// mass 0 makes a box that nothing can move, like a floor.
inline Solid3 makeBox3(glm::vec3 center, glm::vec3 half, float mass, glm::quat q = glm::quat(1.0f, 0.0f, 0.0f, 0.0f)) {
    Solid3 s;
    s.x = center;
    s.half = half;
    s.q = q;
    if (mass > 0.0f) { s.invMass = 1.0f / mass; s.invMoments = 1.0f / boxMoments(mass, half); }
    return s;
}
// A fixed point with no size, to hang things from. Nothing hits it.
inline Solid3 makePin3(glm::vec3 at) { return makeBox3(at, glm::vec3(0.0f), 0.0f); }
inline bool isPin(const Solid3& s) { return s.half == glm::vec3(0.0f); }

// One point where two solids touch, and the pushes there.
struct Touch3 {
    int a = 0, b = 0;                           // which solids. n points from a toward b
    glm::vec3 p{0.0f}, n{0.0f}, t{0.0f}, u{0.0f};   // t and u lie along the surface, square to each other
    float depth = 0.0f;
    float jn = 0.0f;                            // the total push so far this step, along n
    glm::vec2 jt{0.0f};                         // and along t and u: friction
    float want = 0.0f;                          // the parting speed that the push must reach
    float easeN = 0.0f, easeT = 0.0f;           // the push that changes the speed by 1, along n and along the surface
};

struct World3 {
    std::vector<Solid3> solids;
    std::vector<Touch3> touches;    // from the last step. Leave them here: the next step starts from their pushes
    std::vector<Joint3> joints;

    glm::vec3 gravity{0.0f, -9.81f, 0.0f};
    float friction = 0.5f;
    float restitution = 0.0f;
    int passes = 20;                // more passes hold taller and heavier stacks
    float calm = 0.5f;              // no bounce when closing slower than this (m/s), so that a stack can rest
    float share = 0.2f;             // how much of the overlap to fix in each step
    float allowed = 0.005f;         // overlap to leave alone (m), so that resting solids keep touching
    float sameWithin = 0.05f;       // a point that moved less than this (m) is the same point as a step ago

    void step(float dt) {
        turnsInto.clear();
        for (Solid3& s : solids) {
            if (s.invMass > 0.0f) s.v += gravity * dt;
            turnsInto.push_back(worldInvInertia(s));
        }
        findTouches(dt);
        for (Joint3& j : joints) j.prepare(solids[j.a], solids[j.b], turnsInto[j.a], turnsInto[j.b], dt, share);
        for (const Touch3& c : touches) push(c, c.n * c.jn + c.t * c.jt.x + c.u * c.jt.y);     // start from the last step's pushes
        for (int k = 0; k < passes; ++k) {
            for (Joint3& j : joints) j.visit(solids[j.a], solids[j.b], turnsInto[j.a], turnsInto[j.b]);
            for (Touch3& c : touches) visit(c);         // after the joints, so that nothing sinks into the floor
        }
        for (Solid3& s : solids) {
            s.x += s.v * dt;
            turn(s, dt);
        }
    }

    // Each of these joins solids a and b, where they are now. The points p and q are places in the world, and axis is a
    // direction in it. To change a joint, use what comes back, or joints[...]. Adding another joint can move it.
    Joint3& addBall(int a, int b, glm::vec3 p) {
        Joint3 j;
        j.kind = Joint3::Ball;
        return join(j, a, b, p, p);
    }
    Joint3& addHinge(int a, int b, glm::vec3 p, glm::vec3 axis) {
        Joint3 j;
        j.kind = Joint3::Hinge;
        axis = glm::normalize(axis);
        glm::vec3 side = glm::normalize(glm::cross(axis, std::abs(axis.z) < 0.9f ? glm::vec3(0, 0, 1) : glm::vec3(1, 0, 0)));
        glm::quat A = glm::conjugate(solids[a].q), B = glm::conjugate(solids[b].q);
        j.axisA = A * axis;
        j.axisB = B * axis;
        j.sideA = A * side;
        j.sideB = B * side;
        return join(j, a, b, p, p);
    }
    Joint3& addRod(int a, int b, glm::vec3 p, glm::vec3 q) {        // p on a and q on b stay as far apart as they are now
        Joint3& j = addCord(a, b, p, q, glm::length(q - p));
        j.shortest = j.longest;
        return j;
    }
    Joint3& addCord(int a, int b, glm::vec3 p, glm::vec3 q, float length) {     // no farther apart than length
        Joint3 j;
        j.kind = Joint3::Length;
        j.longest = length;
        return join(j, a, b, p, q);
    }

private:
    Joint3& join(Joint3 j, int a, int b, glm::vec3 p, glm::vec3 q) {
        j.a = a;
        j.b = b;
        j.atA = ownPoint(solids[a], p);
        j.atB = ownPoint(solids[b], q);
        joints.push_back(j);
        return joints.back();
    }
    bool heldApart(int a, int b) const {        // joined solids pass through each other, unless the joint says otherwise
        for (const Joint3& j : joints) if (!j.collide && ((j.a == a && j.b == b) || (j.a == b && j.b == a))) return true;
        return false;
    }
    std::vector<glm::mat3> turnsInto;       // for each solid, the matrix that turns angular momentum into spin

    glm::vec3 parting(const Touch3& c) const { return velocityAt(solids[c.b], c.p) - velocityAt(solids[c.a], c.p); }
    void pushOne(int i, glm::vec3 J, glm::vec3 p) {
        solids[i].v += J * solids[i].invMass;
        solids[i].w += turnsInto[i] * glm::cross(p - solids[i].x, J);
    }
    void push(const Touch3& c, glm::vec3 J) {
        pushOne(c.a, -J, c.p);
        pushOne(c.b, J, c.p);
    }
    // How much a push of 1 along y at this point changes the speed there along x.
    float change(const Touch3& c, glm::vec3 x, glm::vec3 y) const {
        glm::vec3 ra = c.p - solids[c.a].x, rb = c.p - solids[c.b].x;
        return (solids[c.a].invMass + solids[c.b].invMass) * glm::dot(x, y)
             + glm::dot(glm::cross(ra, x), turnsInto[c.a] * glm::cross(ra, y))
             + glm::dot(glm::cross(rb, x), turnsInto[c.b] * glm::cross(rb, y));
    }

    void findTouches(float dt) {
        std::vector<Touch3> last;
        last.swap(touches);
        int count = int(solids.size());
        for (int i = 0; i < count; ++i)
            for (int j = i + 1; j < count; ++j) {       // every pair. A big world needs a grid or a tree here
                const Solid3 &a = solids[i], &b = solids[j];
                if (a.invMass + b.invMass == 0.0f && a.invMoments + b.invMoments == glm::vec3(0.0f)) continue;
                if (isPin(a) || isPin(b)) continue;
                std::optional<Contacts3> found = contacts(Box3{ a.x, a.half, a.q }, Box3{ b.x, b.half, b.q });
                if (!found || heldApart(i, j)) continue;
                for (const Contact3& point : found->at) {
                    Touch3 c;
                    c.a = i;
                    c.b = j;
                    c.p = point.p;
                    c.depth = point.depth;
                    c.n = found->hit.n;
                    c.t = glm::normalize(glm::cross(std::abs(c.n.z) < 0.9f ? glm::vec3(0, 0, 1) : glm::vec3(1, 0, 0), c.n));
                    c.u = glm::cross(c.n, c.t);
                    float kn = change(c, c.n, c.n);
                    c.easeN = kn > 0.0f ? 1.0f / kn : 0.0f;
                    // One number for friction in every direction: the largest change that a push of 1 along the
                    // surface can make. So friction always points straight against the sliding, and never overshoots.
                    float tt = change(c, c.t, c.t), uu = change(c, c.u, c.u), tu = change(c, c.t, c.u);
                    float kt = 0.5f * (tt + uu) + glm::length(glm::vec2(0.5f * (tt - uu), tu));
                    c.easeT = kt > 0.0f ? 1.0f / kt : 0.0f;

                    float closing = -glm::dot(parting(c), c.n);
                    c.want = share / dt * std::max(0.0f, c.depth - allowed);
                    if (closing > calm) c.want = std::max(c.want, restitution * closing);
                    float best = sameWithin;
                    for (const Touch3& q : last) {
                        float d = glm::length(q.p - c.p);
                        if (q.a == i && q.b == j && d < best && glm::dot(q.n, c.n) > 0.9f) {
                            best = d;
                            c.jn = q.jn;
                            glm::vec3 J = q.t * q.jt.x + q.u * q.jt.y;
                            c.jt = { glm::dot(J, c.t), glm::dot(J, c.u) };
                        }
                    }
                    touches.push_back(c);
                }
            }
    }

    // One visit to one point. The limits are on the total push, so a visit may also take some push back.
    void visit(Touch3& c) {
        glm::vec3 v = parting(c);
        glm::vec2 jt = c.jt - glm::vec2(glm::dot(v, c.t), glm::dot(v, c.u)) * c.easeT;
        float size = glm::length(jt), limit = friction * c.jn;
        if (size > limit) jt *= limit / size;
        glm::vec2 more = jt - c.jt;
        push(c, c.t * more.x + c.u * more.y);
        c.jt = jt;
        float jn = std::max(0.0f, c.jn + (c.want - glm::dot(parting(c), c.n)) * c.easeN);      // never a pull
        push(c, c.n * (jn - c.jn));
        c.jn = jn;
    }
};

}} // namespace atlas::physics
