#pragma once
// atlas/physics/world2d.h -- boxes and circles that fall, slide, rest, and stack, and joints that hold them together.
//
// Put solids in a World, and call step() with a fixed time step. Each step finds every point where two
// solids touch, and then goes around all of the points several times, adjusting the push at each one.
//
// The answer is close, not exact. If a stack that should stand creeps or falls, use a shorter step or more passes.
//
// A tree finds the solids that are close together, so a big world stays quick. A solid that moves more than half of its
// own thickness in a step gets a second look: does it hit something on the way? If so, it stops there for the rest of the
// step, and the next step does the bounce. So a bullet can't jump through a wall.
#include "atlas/physics/contacts2d.h"
#include "atlas/physics/friction2d.h"
#include "atlas/physics/joints2d.h"
#include "atlas/physics/moving.h"
#include "atlas/physics/trees.h"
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

inline Bounds bounds(const Solid& s) { return s.radius > 0.0f ? bounds(Circle{ s.x, s.radius }) : bounds(Box{ s.x, s.half, s.angle }); }

// Half of the thinnest way through it, how far it reaches from its center, and a copy with every side moved in.
inline float thinnest(const Solid& s) { return s.radius > 0.0f ? s.radius : std::min(s.half.x, s.half.y); }
inline float widest(const Solid& s) { return s.radius > 0.0f ? s.radius : glm::length(s.half); }
inline Solid smaller(Solid s, float by) { if (s.radius > 0.0f) s.radius -= by; else s.half -= by; return s; }

// When do two solids first touch, if they keep their speeds? See moving.h.
inline std::optional<FirstTouch<glm::vec2>> firstTouch(const Solid& a, const Solid& b, float dt, float close = 1e-3f) {
    Motion<glm::vec2> ma{ a.v, a.w }, mb{ b.v, b.w };
    Circle ca{ a.x, a.radius }, cb{ b.x, b.radius };
    Box ba{ a.x, a.half, a.angle }, bb{ b.x, b.half, b.angle };
    if (a.radius > 0.0f) return b.radius > 0.0f ? firstTouch(ca, ma, cb, mb, dt, close) : firstTouch(ca, ma, bb, mb, dt, close);
    return b.radius > 0.0f ? firstTouch(ba, ma, cb, mb, dt, close) : firstTouch(ba, ma, bb, mb, dt, close);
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

namespace detail {
// The touches between two solids, in a list that is sorted by which solids they are.
template <class T> struct Stretch {
    const T *from, *to;
    const T* begin() const { return from; }
    const T* end() const { return to; }
    bool empty() const { return from == to; }
};
template <class T> Stretch<T> ofPair(const std::vector<T>& sorted, Pair pair) {
    auto from = std::partition_point(sorted.begin(), sorted.end(), [&](const T& c) { return Pair(c.a, c.b) < pair; });
    auto to = std::partition_point(from, sorted.end(), [&](const T& c) { return Pair(c.a, c.b) == pair; });
    return { sorted.data() + (from - sorted.begin()), sorted.data() + (to - sorted.begin()) };
}
} // namespace detail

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
    bool lookAhead = true;          // check the paths of fast solids

    void step(float dt) {
        for (Solid& s : solids) if (s.invMass > 0.0f) s.v += gravity * dt;
        findHeld();
        findTouches(dt);
        for (Joint& j : joints) j.prepare(solids[j.a], solids[j.b], dt, share);     // these also start from the pushes of the last step
        for (const Touch& c : touches) push(c, c.jn, c.jt);     // start from the pushes of the last step
        for (int k = 0; k < passes; ++k) {
            for (Joint& j : joints) j.visit(solids[j.a], solids[j.b]);
            for (Touch& c : touches) visit(c);                  // after the joints, so that nothing sinks into the floor
        }
        std::vector<float> time = timeToMove(dt);
        for (std::size_t i = 0; i < solids.size(); ++i) {
            solids[i].x += solids[i].v * time[i];
            solids[i].angle += solids[i].w * time[i];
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
    std::vector<Pair> held;                     // joined solids pass through each other, unless the joint says otherwise
    void findHeld() {
        held.clear();
        for (const Joint& j : joints) if (!j.collide) held.push_back(std::minmax(j.a, j.b));
        std::sort(held.begin(), held.end());
    }
    bool mayHit(int i, int j) const {
        const Solid &a = solids[i], &b = solids[j];
        if (a.invMass + b.invMass + a.invInertia + b.invInertia == 0.0f || isPin(a) || isPin(b)) return false;
        return !std::binary_search(held.begin(), held.end(), Pair(std::minmax(i, j)));
    }

    glm::vec2 parting(const Touch& c) const {
        return velocityAt(solids[c.b], c.p) - velocityAt(solids[c.a], c.p);
    }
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
        std::vector<Bounds> around;
        for (const Solid& s : solids) around.push_back(bounds(s));
        for (Pair pair : Tree<glm::vec2>(around).pairs()) {
            auto [i, j] = pair;
            if (!mayHit(i, j)) continue;
            std::optional<Contacts> found = contacts(solids[i], solids[j]);
            if (!found) continue;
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
                for (const Touch& q : detail::ofPair(last, pair)) {
                    float d = glm::length(q.p - c.p);
                    if (d < best) {
                        best = d;
                        c.jn = q.jn;
                        c.jt = q.jt;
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
            const Solid& s = solids[i];
            fast[i] = lookAhead && !isPin(s) && (glm::length(s.v) + std::abs(s.w) * widest(s)) * dt > 0.5f * thinnest(s);
            any = any || fast[i];
        }
        if (!any) return time;
        std::vector<Bounds> path;                          // the space that each one could pass through
        for (const Solid& s : solids)
            path.push_back(s.v == glm::vec2(0.0f) && s.w == 0.0f ? bounds(s) : bounds(Capsule<glm::vec2>{ s.x, s.x + s.v * dt, widest(s) }));
        Tree<glm::vec2> tree(path);
        for (int i = 0; i < int(solids.size()); ++i) {
            if (!fast[i]) continue;
            // It is made a little smaller here, so that it stops a little inside. This also lets a crate slide fast over a
            // floor of tiles, a few mm sunk in, without running into the side of the next tile.
            float less = std::min(1.5f * allowed, 0.5f * thinnest(solids[i]));
            for (int j : tree.touching(path[i])) {
                if (j == i || !mayHit(i, j)) continue;
                detail::Stretch<Touch> already = detail::ofPair(touches, std::minmax(i, j));
                for (const Touch& c : already) {
                    // One corner hit, and the rest is still on its way in, spinning. Its middle may only go a little closer.
                    float in = glm::dot(solids[c.a].v - solids[c.b].v, c.n);
                    float little = 0.5f * thinnest(solids[i]);
                    if (in * dt > little) time[i] = std::min(time[i], little / (in + std::abs(solids[i].w) * widest(solids[i])));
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
            for (const Joint& j : joints) {
                float &a = time[j.a], &b = time[j.b];
                if (a == b || solids[j.a].invMass == 0.0f || solids[j.b].invMass == 0.0f) continue;
                a = b = std::min(a, b);
                again = true;
            }
        }
        return time;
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
