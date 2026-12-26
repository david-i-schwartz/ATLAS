#pragma once
// atlas/physics/world3d.h -- 3D boxes that fall, tumble, slide, rest, and stack, and joints that hold them together.
//
// This is world2d.h again with one more dimension: the answer is close, not exact, a tree finds the solids that are close
// together, and a fast solid is stopped at what it hits on the way.
#include "atlas/physics/body3d.h"
#include "atlas/physics/contacts3d.h"
#include "atlas/physics/joints3d.h"
#include "atlas/physics/world2d.h"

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

inline Bounds3 bounds(const Solid3& s) { return bounds(Box3{ s.x, s.half, s.q }); }

// Half of the thinnest way through it, how far it reaches from its center, and a copy with every side moved in.
inline float thinnest(const Solid3& s) { return std::min(s.half.x, std::min(s.half.y, s.half.z)); }
inline float widest(const Solid3& s) { return glm::length(s.half); }
inline Solid3 smaller(Solid3 s, float by) { s.half -= by; return s; }

// When do two solids first touch, if they keep their speeds? See moving.h.
inline std::optional<FirstTouch<glm::vec3>> firstTouch(const Solid3& a, const Solid3& b, float dt, float close = 1e-3f) {
    return firstTouch(Box3{ a.x, a.half, a.q }, Motion<glm::vec3>{ a.v, a.w }, Box3{ b.x, b.half, b.q }, Motion<glm::vec3>{ b.v, b.w }, dt, close);
}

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
    bool lookAhead = true;          // check the paths of fast solids

    void step(float dt) {
        turnsInto.clear();
        for (Solid3& s : solids) {
            if (s.invMass > 0.0f) s.v += gravity * dt;
            turnsInto.push_back(worldInvInertia(s));
        }
        findHeld();
        findTouches(dt);
        for (Joint3& j : joints) j.prepare(solids[j.a], solids[j.b], turnsInto[j.a], turnsInto[j.b], dt, share);
        for (const Touch3& c : touches) push(c, c.n * c.jn + c.t * c.jt.x + c.u * c.jt.y);     // start from the last step's pushes
        for (int k = 0; k < passes; ++k) {
            for (Joint3& j : joints) j.visit(solids[j.a], solids[j.b], turnsInto[j.a], turnsInto[j.b]);
            for (Touch3& c : touches) visit(c);         // after the joints, so that nothing sinks into the floor
        }
        std::vector<float> time = timeToMove(dt);
        for (std::size_t i = 0; i < solids.size(); ++i) {
            solids[i].x += solids[i].v * time[i];
            turn(solids[i], time[i]);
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
    std::vector<Pair> held;                 // joined solids pass through each other, unless the joint says otherwise
    std::vector<glm::mat3> turnsInto;       // for each solid, the matrix that turns angular momentum into spin

    void findHeld() {
        held.clear();
        for (const Joint3& j : joints) if (!j.collide) held.push_back(std::minmax(j.a, j.b));
        std::sort(held.begin(), held.end());
    }
    bool mayHit(int i, int j) const {
        const Solid3 &a = solids[i], &b = solids[j];
        if (a.invMass + b.invMass == 0.0f && a.invMoments + b.invMoments == glm::vec3(0.0f)) return false;
        return !isPin(a) && !isPin(b) && !std::binary_search(held.begin(), held.end(), Pair(std::minmax(i, j)));
    }

    glm::vec3 parting(const Touch3& c) const {
        return velocityAt(solids[c.b], c.p) - velocityAt(solids[c.a], c.p);
    }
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

    // Once p and n are known, this works out the rest of what the pushes need.
    void ready(Touch3& c) const {
        c.t = glm::normalize(glm::cross(std::abs(c.n.z) < 0.9f ? glm::vec3(0, 0, 1) : glm::vec3(1, 0, 0), c.n));
        c.u = glm::cross(c.n, c.t);
        float kn = change(c, c.n, c.n);
        c.easeN = kn > 0.0f ? 1.0f / kn : 0.0f;
        // One number for friction in every direction: the largest change that a push of 1 along the surface can
        // make. So friction always points straight against the sliding, and never overshoots.
        float tt = change(c, c.t, c.t), uu = change(c, c.u, c.u), tu = change(c, c.t, c.u);
        float kt = 0.5f * (tt + uu) + glm::length(glm::vec2(0.5f * (tt - uu), tu));
        c.easeT = kt > 0.0f ? 1.0f / kt : 0.0f;
    }

    void findTouches(float dt) {
        std::vector<Touch3> last;
        last.swap(touches);
        std::vector<Bounds3> around;
        for (const Solid3& s : solids) around.push_back(bounds(s));
        for (Pair pair : Tree<glm::vec3>(around).pairs()) {
            auto [i, j] = pair;
            if (!mayHit(i, j)) continue;
            const Solid3 &a = solids[i], &b = solids[j];
            std::optional<Contacts3> found = contacts(Box3{ a.x, a.half, a.q }, Box3{ b.x, b.half, b.q });
            if (!found) continue;
            for (const Contact3& point : found->at) {
                Touch3 c;
                c.a = i;
                c.b = j;
                c.p = point.p;
                c.depth = point.depth;
                c.n = found->hit.n;
                ready(c);
                float closing = -glm::dot(parting(c), c.n);
                c.want = share / dt * std::max(0.0f, c.depth - allowed);
                if (closing > calm) c.want = std::max(c.want, restitution * closing);
                float best = sameWithin;
                for (const Touch3& q : detail::ofPair(last, pair)) {
                    float d = glm::length(q.p - c.p);
                    if (d < best && glm::dot(q.n, c.n) > 0.9f) {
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

    // How much of this step may each solid move for? A fast one stops where it first touches something, and loses the rest of
    // the step. By the next step the two overlap a little, so they push on each other in the usual way.
    std::vector<float> timeToMove(float dt) const {
        std::vector<float> time(solids.size(), dt);
        std::vector<bool> fast(solids.size());
        bool any = false;
        for (std::size_t i = 0; i < solids.size(); ++i) {
            const Solid3& s = solids[i];
            fast[i] = lookAhead && !isPin(s) && (glm::length(s.v) + glm::length(s.w) * widest(s)) * dt > 0.5f * thinnest(s);
            any = any || fast[i];
        }
        if (!any) return time;
        std::vector<Bounds3> path;                          // the space that each one could pass through
        for (const Solid3& s : solids)
            path.push_back(s.v == glm::vec3(0.0f) && s.w == glm::vec3(0.0f) ? bounds(s) : bounds(Capsule3{ s.x, s.x + s.v * dt, widest(s) }));
        Tree<glm::vec3> tree(path);
        for (int i = 0; i < int(solids.size()); ++i) {
            if (!fast[i]) continue;
            // It is made a little smaller here, so that it stops a little inside. This also lets a crate slide fast over a
            // floor of tiles, a few mm sunk in, without running into the side of the next tile.
            float less = std::min(1.5f * allowed, 0.5f * thinnest(solids[i]));
            for (int j : tree.touching(path[i])) {
                if (j == i || !mayHit(i, j)) continue;
                detail::Stretch<Touch3> already = detail::ofPair(touches, std::minmax(i, j));
                for (const Touch3& c : already) {
                    // One corner hit, and the rest is still on its way in, spinning. Its middle may only go a little closer.
                    float in = glm::dot(solids[c.a].v - solids[c.b].v, c.n);
                    float little = 0.5f * thinnest(solids[i]);
                    if (in * dt > little) time[i] = std::min(time[i], little / (in + glm::length(solids[i].w) * widest(solids[i])));
                }
                if (!already.empty()) continue;
                auto hit = firstTouch(smaller(solids[i], less), solids[j], dt, std::min(0.001f, 0.5f * less));
                if (!hit) continue;
                time[i] = std::min(time[i], hit->time);
                if (fast[j]) time[j] = std::min(time[j], hit->time);
            }
        }
        for (bool again = true; again;) {               // joined solids stop together, or the joint would be pulled apart
            again = false;
            for (const Joint3& j : joints) {
                float &a = time[j.a], &b = time[j.b];
                if (a == b || solids[j.a].invMass == 0.0f || solids[j.b].invMass == 0.0f) continue;
                a = b = std::min(a, b);
                again = true;
            }
        }
        return time;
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
