#pragma once
// atlas/physics/world3d.h -- 3D solids that fall, tumble, slide, rest, and stack, and joints that hold them together.
//
// This is world2d.h again with one more dimension: the answer is close, not exact, a tree finds the solids that are close
// together, and a fast solid is stopped at what it hits on the way.
#include "atlas/physics/body3d.h"
#include "atlas/physics/contacts_convex3d.h"
#include "atlas/physics/joints3d.h"
#include "atlas/physics/world2d.h"

namespace atlas { namespace physics {

// A Body3 with a shape: a hull if it has one, a capsule if radius is above 0, and a box if not.
struct Solid3 : Body3 {
    glm::vec3 half{0.0f};       // a box: half of each side. A capsule: only y counts, half the distance between its two ends
    float radius = 0.0f;
    Hull hull;                  // from its center of mass, in its own axes
};

inline bool isHull(const Solid3& s) { return !s.hull.pts.empty(); }
inline Box3 asBox(const Solid3& s) { return { s.x, s.half, s.q }; }
inline Capsule3 asCapsule(const Solid3& s) {
    glm::vec3 up = s.q * glm::vec3(0.0f, s.half.y, 0.0f);
    return { s.x - up, s.x + up, s.radius };
}
inline Hull asHull(const Solid3& s) {
    Hull h = s.hull;
    for (glm::vec3& p : h.pts) p = s.x + s.q * p;
    return h;
}
// Calls use(shape) with the shape where it is now, such as a Box3.
template <class Use> auto withShape(const Solid3& s, Use use) { return isHull(s) ? use(asHull(s)) : s.radius > 0.0f ? use(asCapsule(s)) : use(asBox(s)); }

namespace detail {
inline Solid3 solidAt(glm::vec3 x, glm::quat q, float mass, glm::vec3 moments) {
    Solid3 s;
    s.x = x;
    s.q = q;
    if (mass > 0.0f) { s.invMass = 1.0f / mass; s.invMoments = 1.0f / moments; }
    return s;
}
} // namespace detail

// In each of these, mass 0 makes a solid that nothing can move, like a floor.
inline Solid3 makeBox3(glm::vec3 center, glm::vec3 half, float mass, glm::quat q = glm::quat(1.0f, 0.0f, 0.0f, 0.0f)) {
    Solid3 s = detail::solidAt(center, q, mass, boxMoments(mass, half));
    s.half = half;
    return s;
}
inline Solid3 makeBall3(glm::vec3 center, float radius, float mass) {
    Solid3 s = detail::solidAt(center, glm::quat(1.0f, 0.0f, 0.0f, 0.0f), mass, capsuleMoments(mass, 0.0f, radius));
    s.radius = radius;
    return s;
}
// a and b are the middles of its two round ends.
inline Solid3 makeCapsule3(glm::vec3 a, glm::vec3 b, float radius, float mass) {
    float half = 0.5f * glm::length(b - a);
    glm::vec3 up(0.0f, 1.0f, 0.0f), d = half > 0.0f ? (b - a) / (2.0f * half) : up;
    // The turn that takes y to d. If d points straight down, any half turn about a level line will do.
    glm::quat q = d.y > -0.9999f ? glm::normalize(glm::quat(1.0f + d.y, glm::cross(up, d))) : glm::quat(0.0f, 1.0f, 0.0f, 0.0f);
    Solid3 s = detail::solidAt((a + b) * 0.5f, q, mass, capsuleMoments(mass, half, radius));
    s.half.y = half;
    s.radius = radius;
    return s;
}
// The convex hull of these places in the world. Its x is its center of mass. The points must not all be in one plane.
inline Solid3 makeHull3(const std::vector<glm::vec3>& points, float mass) {
    Hull h = hull(points);
    HullMass m = massOf(h, mass > 0.0f ? mass : 1.0f);
    Solid3 s = detail::solidAt(m.center, glm::normalize(glm::quat_cast(m.axes)), mass, m.moments);
    for (glm::vec3& p : h.pts) p = glm::conjugate(s.q) * (p - s.x);
    s.hull = h;
    return s;
}
// A fixed point with no size, to hang things from. Nothing hits it.
inline Solid3 makePin3(glm::vec3 at) { return makeBox3(at, glm::vec3(0.0f), 0.0f); }
inline bool isPin(const Solid3& s) { return s.half == glm::vec3(0.0f) && s.radius == 0.0f && !isHull(s); }

inline Bounds3 bounds(const Solid3& s) { return withShape(s, [](const auto& shape) { return bounds(shape); }); }
inline std::optional<Contacts3> contacts(const Solid3& a, const Solid3& b) {
    return withShape(a, [&](const auto& sa) { return withShape(b, [&](const auto& sb) { return contacts(sa, sb); }); });
}

// Half of the thinnest way through it, how far it reaches from its center, and a copy with every side moved in.
inline float thinnest(const Solid3& s) {
    if (!isHull(s)) return s.radius > 0.0f ? s.radius : std::min(s.half.x, std::min(s.half.y, s.half.z));
    float least = std::numeric_limits<float>::infinity();
    for (const std::array<int, 3>& f : s.hull.faces) {          // the closest side to the center
        glm::vec3 a = s.hull.pts[f[0]], n = glm::cross(s.hull.pts[f[1]] - a, s.hull.pts[f[2]] - a);
        if (glm::length(n) > 0.0f) least = std::min(least, glm::dot(a, glm::normalize(n)));
    }
    return std::max(least, 0.0f);
}
inline float widest(const Solid3& s) {
    if (!isHull(s)) return s.radius > 0.0f ? s.half.y + s.radius : glm::length(s.half);
    float most = 0.0f;
    for (glm::vec3 p : s.hull.pts) most = std::max(most, glm::length(p));
    return most;
}
inline Solid3 smaller(Solid3 s, float by) {
    if (isHull(s)) { float thin = thinnest(s); for (glm::vec3& p : s.hull.pts) p *= 1.0f - by / thin; }
    else if (s.radius > 0.0f) s.radius -= by;
    else s.half -= by;
    return s;
}

// When do two solids first touch, if they keep their speeds? See moving.h.
inline std::optional<FirstTouch<glm::vec3>> firstTouch(const Solid3& a, const Solid3& b, float dt, float close = 1e-3f) {
    Motion<glm::vec3> ma{ a.v, a.w }, mb{ b.v, b.w };
    return withShape(a, [&](const auto& sa) { return withShape(b, [&](const auto& sb) { return firstTouch(sa, ma, sb, mb, dt, close); }); });
}

// One point where two solids touch, and the pushes there.
// Four points hold a solid as well as twelve do, and with fewer points the pushes settle much sooner. So this keeps four
// that are far apart, and the deepest one if it is over 1 mm deeper than those.
inline std::vector<Contact3> fewPoints(const std::vector<Contact3>& at, glm::vec3 n) {
    if (at.size() <= 4) return at;
    std::vector<Contact3> keep;
    auto take = [&](auto score) {               // the point with the highest score
        keep.push_back(*std::max_element(at.begin(), at.end(), [&](const Contact3& a, const Contact3& b) { return score(a) < score(b); }));
    };
    glm::vec3 along = glm::cross(std::abs(n.z) < 0.9f ? glm::vec3(0, 0, 1) : glm::vec3(1, 0, 0), n);
    take([&](const Contact3& c) { return glm::dot(c.p, along); });
    glm::vec3 first = keep[0].p;
    take([&](const Contact3& c) { return glm::length(c.p - first); });
    glm::vec3 across = glm::cross(keep[1].p - first, n);
    take([&](const Contact3& c) { return glm::dot(c.p - first, across); });     // the farthest on each side of that line
    take([&](const Contact3& c) { return -glm::dot(c.p - first, across); });
    float deepest = 0.0f;
    for (const Contact3& c : keep) deepest = std::max(deepest, c.depth + 0.001f);
    for (const Contact3& c : at) if (c.depth > deepest) { take([](const Contact3& k) { return k.depth; }); break; }
    return keep;
}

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
    // The same with limits, like a shoulder. axis points from a along b, such as down an arm. It may bend up to `bend` radians
    // away from where it is now, and twist up to `twist` either way (0 to 3).
    Joint3& addBall(int a, int b, glm::vec3 p, glm::vec3 axis, float bend, float twist = std::numeric_limits<float>::infinity()) {
        Joint3 j;
        j.kind = Joint3::Ball;
        j.bend = bend;
        j.least = -twist;
        j.most = twist;
        setAxis(j, a, b, axis);
        return join(j, a, b, p, p);
    }
    Joint3& addHinge(int a, int b, glm::vec3 p, glm::vec3 axis) {
        Joint3 j;
        j.kind = Joint3::Hinge;
        setAxis(j, a, b, axis);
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
    void setAxis(Joint3& j, int a, int b, glm::vec3 axis) const {
        axis = glm::normalize(axis);
        glm::vec3 side = glm::normalize(glm::cross(axis, std::abs(axis.z) < 0.9f ? glm::vec3(0, 0, 1) : glm::vec3(1, 0, 0)));
        glm::quat A = glm::conjugate(solids[a].q), B = glm::conjugate(solids[b].q);
        j.axisA = A * axis;
        j.axisB = B * axis;
        j.sideA = A * side;
        j.sideB = B * side;
    }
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
        std::vector<int> uses(last.size(), 0);
        std::vector<const Touch3*> was;                     // for each new point, the old one
        std::vector<Bounds3> around;
        for (const Solid3& s : solids) around.push_back(bounds(s));
        for (Pair pair : Tree<glm::vec3>(around).pairs()) {
            auto [i, j] = pair;
            if (!mayHit(i, j)) continue;
            std::optional<Contacts3> found = contacts(solids[i], solids[j]);
            if (!found) continue;
            for (const Contact3& point : fewPoints(found->at, found->hit.n)) {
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
                // Which point was it a step ago? Start from that one's push. One can become two, and then they share its push.
                const Touch3* same = nullptr;
                float best = sameWithin;
                for (const Touch3& q : detail::ofPair(last, pair)) {
                    float d = glm::length(q.p - c.p);
                    if (d < best && glm::dot(q.n, c.n) > 0.9f) { best = d; same = &q; }
                }
                if (same) {
                    c.jn = same->jn;
                    glm::vec3 J = same->t * same->jt.x + same->u * same->jt.y;
                    c.jt = { glm::dot(J, c.t), glm::dot(J, c.u) };
                    ++uses[std::size_t(same - last.data())];
                }
                was.push_back(same);
                touches.push_back(c);
            }
        }
        for (std::size_t k = 0; k < touches.size(); ++k) if (was[k]) {
            float part = 1.0f / float(uses[std::size_t(was[k] - last.data())]);
            touches[k].jn *= part;
            touches[k].jt *= part;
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
                    // One corner hit, and the rest is still on its way in, spinning. Its middle may only go a little closer,
                    // and less so the deeper it is.
                    float in = glm::dot(solids[c.a].v - solids[c.b].v, c.n);
                    float thin = thinnest(solids[i]), little = std::max(0.1f * thin, 0.5f * thin - c.depth);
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
