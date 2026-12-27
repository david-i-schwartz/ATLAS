#pragma once
// atlas/physics/linkage.h -- robot arms, cranes, and ragdolls whose joints can't come apart.
//
// World3 moves every solid by itself and then pulls the joints together, so they can part a little. A Linkage stores only
// what can change: the angle of each hinge, how far each slide has gone, and so on. Where the solids are follows from
// that, so the joints hold exactly, even when a light chain carries a heavy weight. The price is that the parts must branch
// like a tree, with no closed loops, and that a Linkage does not hit anything by itself.
//
// Each step finds all of the accelerations in two walks along the tree, so twice the parts are twice the work. (R.
// Featherstone, "The calculation of robot dynamics using articulated-body inertias", 1983.)
#include "atlas/physics/body3d.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <utility>
#include <vector>

namespace atlas { namespace physics {

// One solid, and the joint that holds it to its parent.
struct Link {
    enum Kind { Hinge, Slide, Ball, Free } kind = Free;     // a Free link is held by nothing
    int parent = -1;            // which link it hangs on, or -1 for the world
    Body3 body;                 // where it is now. Only for a Free link may you change this yourself

    // The state of the joint. All of it starts at 0, in the place where you added it.
    float angle = 0.0f;         // Hinge: radians. Slide: meters
    float speed = 0.0f;         // and how fast that grows
    glm::quat turn{1.0f, 0.0f, 0.0f, 0.0f};     // Ball: how it is turned, in the parent's axes
    glm::vec3 spin{0.0f};                       // Ball: its spin compared to the parent, in the parent's axes

    // What pushes on it. These stay as they are until you change them.
    float push = 0.0f;          // the motor. Hinge: a torque. Slide: a force
    glm::vec3 twist{0.0f};      // the motor of a Ball: a torque, in the parent's axes
    float drag = 0.0f;          // a torque or force of drag * speed against the motion, in a Hinge, a Slide, or a Ball
    glm::vec3 force{0.0f}, torque{0.0f};        // from outside, on the center of the solid, in the world's axes

    float least = -std::numeric_limits<float>::infinity(), most = std::numeric_limits<float>::infinity();   // where a Hinge or a Slide stops

    // Set by Linkage, in the axes of the parent or, for `arm`, of this solid.
    glm::vec3 at{0.0f}, axis{0.0f}, arm{0.0f};  // from the parent's center to the joint, its line, and from the joint to this center
    glm::quat rest{1.0f, 0.0f, 0.0f, 0.0f};     // how it was turned when you added it
};

class Linkage {
public:
    std::vector<Link> links;
    glm::vec3 gravity{0.0f, -9.81f, 0.0f};

    // Add the links from the root out: each one goes on a parent that is there already, or on the world, which is -1.
    // They return the number of the new link. The body says where it is now, and it needs a mass.
    int addFree(const Body3& body) { links.push_back({}); links.back().body = body; return int(links.size()) - 1; }
    int addHinge(int parent, const Body3& body, glm::vec3 p, glm::vec3 axis) { return add(Link::Hinge, parent, body, p, axis); }
    int addSlide(int parent, const Body3& body, glm::vec3 axis) { return add(Link::Slide, parent, body, body.x, axis); }
    int addBall(int parent, const Body3& body, glm::vec3 p) { return add(Link::Ball, parent, body, p, glm::vec3(0.0f)); }

    // How far off a speed may be (rad/s or m/s) before a step is cut into shorter ones. A light chain with a heavy weight
    // shakes very fast, and long steps would make it fly apart. `steps` tells how many the last call to step() took.
    float allowed = 0.01f;
    int mostSteps = 1000, steps = 0;

    // Fourth-order Runge-Kutta, so it is very close even at 60 steps a second.
    void step(float dt) {
        steps = 0;
        if (!(dt != 0.0f)) return;
        double done = 0.0;                                  // both are parts of dt, from 0 to 1
        part = std::min(1.0, part * 2.0);
        while (done < 1.0 && steps < mostSteps) {
            double take = std::min(part, 1.0 - done);
            bool last = steps == mostSteps - 1;             // out of steps, so go the whole way
            if (last) take = 1.0 - done;
            double error = advance(dt * take, last);
            if (error > allowed && !last) { part = take * 0.5; continue; }
            done += take;
            ++steps;
            if (error < allowed * 0.05) part = std::min(1.0, part * 2.0);
        }
        place();
    }

    // A sudden push of J, in newton seconds, at point p of a link. All of the links feel it at once.
    void hit(int link, glm::vec3 p, glm::vec3 J) {
        std::vector<Six> loads(links.size(), Six{}), none = loads;
        loads[link] = six(glm::cross(p - links[link].body.x, J), J);
        std::vector<Pose> now = poses(state());
        change(now, solve(now, loads, none, false), 1.0);
        place();
    }

    // Call this if you have set an angle, a turn, or a speed by hand, and want to read the bodies before the next step.
    void place() {
        std::vector<Pose> now = poses(state());
        for (std::size_t i = 0; i < links.size(); ++i) {
            Body3& b = links[i].body;
            b.x = glm::vec3(now[i].x); b.v = glm::vec3(now[i].v); b.w = glm::vec3(now[i].w); b.q = glm::quat(now[i].q);
        }
    }

private:
    // Six numbers: three for turning, and then three for moving. A force goes with its torque about the center, and an
    // acceleration goes with the one that turns.
    using Six = std::array<double, 6>;
    using Matrix = std::array<Six, 6>;
    static Six six(glm::dvec3 a, glm::dvec3 b) { return { a.x, a.y, a.z, b.x, b.y, b.z }; }
    static glm::dvec3 turning(const Six& s) { return { s[0], s[1], s[2] }; }
    static glm::dvec3 moving(const Six& s) { return { s[3], s[4], s[5] }; }
    static double dot(const Six& a, const Six& b) { double d = 0.0; for (int k = 0; k < 6; ++k) d += a[k] * b[k]; return d; }

    // What can change, or how fast each part of it changes.
    struct State { double angle; glm::dquat q; glm::dvec3 x; Six speeds; };

    // Where a link is, and what its joint lets it do. Each column is the motion of its center for a speed of 1.
    struct Pose {
        glm::dvec3 x, v, w;
        glm::dquat q, parentQ;
        glm::dvec3 r;           // from the parent's center to this one
        int ways;               // how many ways the joint can move
        std::array<Six, 6> columns;
        Six bend;               // the acceleration that is there even when no speed changes, because it goes around
    };

    int add(Link::Kind kind, int parent, const Body3& body, glm::vec3 p, glm::vec3 axis) {
        Link l;
        l.kind = kind; l.parent = parent; l.body = body;
        glm::quat q(1.0f, 0.0f, 0.0f, 0.0f);
        glm::vec3 x(0.0f);
        if (parent >= 0) { q = links[parent].body.q; x = links[parent].body.x; }
        l.at = glm::conjugate(q) * (p - x);
        l.axis = axis == glm::vec3(0.0f) ? axis : glm::conjugate(q) * glm::normalize(axis);
        l.arm = glm::conjugate(body.q) * (body.x - p);
        // The parent may have been turned already, so this is only for the joint: angle 0 is the way it is now.
        l.rest = glm::conjugate(q) * body.q;
        links.push_back(l);
        place();
        return int(links.size()) - 1;
    }

    double part = 1.0;          // how much of dt the next step tries

    // One step, but only if it is close enough. It returns about how far off the speeds are.
    double advance(double dt, bool always) {
        std::vector<double> stop(links.size(), 0.0);
        std::vector<State> s = state();
        holdLimits(s, dt, stop);
        std::vector<State> k1 = rates(s, stop), k2 = rates(moved(s, k1, 0.5 * dt), stop), k3 = rates(moved(s, k2, 0.5 * dt), stop);
        double error = 0.0;                                 // the two guesses for the middle should agree
        for (std::size_t i = 0; i < s.size(); ++i) for (int k = 0; k < 6; ++k) {
            double d = std::abs((k2[i].speeds[k] - k3[i].speeds[k]) * dt);
            if (!(d <= error)) error = d < 1e30 ? d : 1e30;
        }
        if (error > allowed && !always) return error;
        std::vector<State> k4 = rates(moved(s, k3, dt), stop);
        save(moved(moved(moved(moved(s, k1, dt / 6.0), k2, dt / 3.0), k3, dt / 3.0), k4, dt / 6.0));
        stopAtLimits();
        return error;
    }

    std::vector<State> state() const {
        std::vector<State> all;
        for (const Link& l : links) {
            State s{ l.angle, glm::dquat(l.turn), glm::dvec3(l.body.x), Six{} };
            if (l.kind == Link::Free) { s.q = glm::dquat(l.body.q); s.speeds = six(glm::dvec3(l.body.w), glm::dvec3(l.body.v)); }
            else if (l.kind == Link::Ball) s.speeds = six(glm::dvec3(l.spin), glm::dvec3(0.0));
            else s.speeds[0] = l.speed;
            all.push_back(s);
        }
        return all;
    }
    void save(const std::vector<State>& all) {
        for (std::size_t i = 0; i < links.size(); ++i) {
            Link& l = links[i];
            const State& s = all[i];
            if (l.kind == Link::Free) { l.body.x = glm::vec3(s.x); l.body.q = glm::quat(s.q); l.body.w = glm::vec3(turning(s.speeds)); l.body.v = glm::vec3(moving(s.speeds)); }
            else if (l.kind == Link::Ball) { l.turn = glm::quat(s.q); l.spin = glm::vec3(turning(s.speeds)); }
            else { l.angle = float(s.angle); l.speed = float(s.speeds[0]); }
        }
    }
    static std::vector<State> moved(std::vector<State> all, const std::vector<State>& rate, double dt) {
        for (std::size_t i = 0; i < all.size(); ++i) {
            State& s = all[i];
            s.angle += rate[i].angle * dt;
            s.x += rate[i].x * dt;
            s.q = glm::normalize(s.q + rate[i].q * dt);
            for (int k = 0; k < 6; ++k) s.speeds[k] += rate[i].speeds[k] * dt;
        }
        return all;
    }

    // From the root out: where each link is, and how it moves.
    std::vector<Pose> poses(const std::vector<State>& all) const {
        std::vector<Pose> out;
        for (std::size_t i = 0; i < links.size(); ++i) {
            const Link& l = links[i];
            const State& s = all[i];
            Pose p{};
            p.parentQ = glm::dquat(1.0, 0.0, 0.0, 0.0);
            if (l.kind == Link::Free) {
                p.x = p.r = s.x; p.q = s.q; p.w = turning(s.speeds); p.v = moving(s.speeds);
                p.ways = 6;
                for (int k = 0; k < 6; ++k) p.columns[k][k] = 1.0;
                out.push_back(p);
                continue;
            }
            glm::dvec3 px(0.0), pv(0.0), pw(0.0);
            if (l.parent >= 0) { const Pose& up = out[l.parent]; px = up.x; pv = up.v; pw = up.w; p.parentQ = up.q; }
            glm::dvec3 axis = p.parentQ * glm::dvec3(l.axis), at = p.parentQ * glm::dvec3(l.at);
            glm::dquat rest(l.rest);
            if (l.kind == Link::Slide) {
                p.ways = 1;
                p.columns[0] = six(glm::dvec3(0.0), axis);
                p.q = p.parentQ * rest;
                p.r = at + axis * s.angle;
                p.w = pw;
                p.v = pv + glm::cross(pw, p.r) + axis * s.speeds[0];
                p.bend = six(glm::dvec3(0.0), glm::cross(pw, glm::cross(pw, p.r) + axis * (2.0 * s.speeds[0])));
            } else {
                glm::dvec3 own;                                             // the spin of the joint alone
                if (l.kind == Link::Hinge) {
                    p.q = p.parentQ * glm::angleAxis(s.angle, glm::dvec3(l.axis)) * rest;
                    own = axis * s.speeds[0];
                } else {
                    p.q = p.parentQ * s.q * rest;
                    own = p.parentQ * turning(s.speeds);
                }
                p.q = glm::normalize(p.q);
                glm::dvec3 arm = p.q * glm::dvec3(l.arm);
                p.ways = l.kind == Link::Hinge ? 1 : 3;
                for (int k = 0; k < p.ways; ++k) {
                    glm::dvec3 line = axis;
                    if (l.kind == Link::Ball) { line = glm::dvec3(0.0); line[k] = 1.0; }
                    p.columns[k] = six(line, glm::cross(line, arm));
                }
                p.r = at + arm;
                p.w = pw + own;
                p.v = pv + glm::cross(pw, at) + glm::cross(p.w, arm);
                glm::dvec3 swing = glm::cross(pw, own);
                p.bend = six(swing, glm::cross(pw, glm::cross(pw, at)) + glm::cross(swing, arm) + glm::cross(p.w, glm::cross(p.w, arm)));
            }
            p.x = px + p.r;
            out.push_back(p);
        }
        return out;
    }

    static double massOf(const Body3& b) { return b.invMass > 0.0f ? 1.0 / b.invMass : 0.0; }
    static glm::dvec3 timesInertia(const Body3& b, glm::dquat q, glm::dvec3 w) {
        w = glm::conjugate(q) * w;
        for (int k = 0; k < 3; ++k) w[k] = b.invMoments[k] > 0.0f ? w[k] / b.invMoments[k] : 0.0;
        return q * w;
    }

    // The inverse of the first n rows and columns, for a matrix that is the same on both sides of its diagonal. A way to
    // move that nothing resists, such as a massless part, gets zeros, so it does not move at all.
    static void invert(Matrix& m, int n) {
        Six size{};
        for (int k = 0; k < n; ++k) size[k] = m[k][k];
        for (int k = 0; k < n; ++k) {
            double pivot = m[k][k];
            if (!(pivot > 1e-12 * size[k])) { for (int j = 0; j < n; ++j) m[k][j] = m[j][k] = 0.0; continue; }
            m[k][k] = 1.0;
            for (int j = 0; j < n; ++j) m[k][j] /= pivot;
            for (int i = 0; i < n; ++i) {
                if (i == k) continue;
                double f = m[i][k];
                m[i][k] = 0.0;
                for (int j = 0; j < n; ++j) m[i][j] -= f * m[k][j];
            }
        }
    }

    // How fast the speed of each joint changes. loads: the force and torque on each solid. efforts: the push in each
    // joint, one number for each way that it can move. With going = false nothing moves yet: that is for sudden pushes.
    std::vector<Six> solve(const std::vector<Pose>& now, const std::vector<Six>& loads, const std::vector<Six>& efforts, bool going) const {
        int n = int(links.size());
        std::vector<Matrix> heavy(n, Matrix{}), inverse(n, Matrix{}), carried(n, Matrix{});
        std::vector<Six> held(n), left(n, Six{});
        for (int i = 0; i < n; ++i) {
            for (int k = 0; k < 6; ++k) held[i][k] = -loads[i][k];
            for (int k = 0; k < 3; ++k) {
                glm::dvec3 line(0.0);
                line[k] = 1.0;
                glm::dvec3 I = timesInertia(links[i].body, now[i].q, line);
                for (int j = 0; j < 3; ++j) heavy[i][j][k] = I[j];
                heavy[i][3 + k][3 + k] = massOf(links[i].body);
            }
        }
        // From the tips in. heavy[i] is how hard link i is to move, with everything that hangs on it, and held[i] is the
        // force that it needs even when it does not speed up.
        for (int i = n - 1; i >= 0; --i) {
            const Pose& p = now[i];
            Matrix& H = heavy[i];
            for (int k = 0; k < p.ways; ++k) {
                for (int j = 0; j < 6; ++j) carried[i][k][j] = dot(H[j], p.columns[k]);
                left[i][k] = efforts[i][k] - dot(p.columns[k], held[i]);
            }
            for (int k = 0; k < p.ways; ++k) for (int j = 0; j < p.ways; ++j) inverse[i][k][j] = dot(p.columns[k], carried[i][j]);
            invert(inverse[i], p.ways);
            int up = p.ways == 6 ? -1 : links[i].parent;
            if (up < 0) continue;

            // The joint gives way, so the parent feels only a part of the weight.
            Matrix felt = H;
            Six force = held[i];
            for (int k = 0; k < p.ways; ++k) for (int m = 0; m < p.ways; ++m) {
                for (int a = 0; a < 6; ++a) for (int b = 0; b < 6; ++b) felt[a][b] -= carried[i][k][a] * inverse[i][k][m] * carried[i][m][b];
                for (int a = 0; a < 6; ++a) force[a] += carried[i][k][a] * inverse[i][k][m] * left[i][m];
            }
            if (going) for (int a = 0; a < 6; ++a) force[a] += dot(felt[a], p.bend);

            // Move it from this center to the parent's. A parent that turns by e_k moves this center by e_k x r.
            Matrix shift{};
            for (int k = 0; k < 3; ++k) {
                glm::dvec3 line(0.0);
                line[k] = 1.0;
                glm::dvec3 go = glm::cross(line, p.r);
                shift[k][k] = shift[3 + k][3 + k] = 1.0;
                for (int j = 0; j < 3; ++j) shift[3 + j][k] = go[j];
            }
            Matrix half{};
            for (int a = 0; a < 6; ++a) for (int b = 0; b < 6; ++b) for (int k = 0; k < 6; ++k) half[a][b] += felt[a][k] * shift[k][b];
            for (int a = 0; a < 6; ++a) for (int k = 0; k < 6; ++k) {
                held[up][a] += shift[k][a] * force[k];
                for (int b = 0; b < 6; ++b) heavy[up][a][b] += shift[k][a] * half[k][b];
            }
        }
        // And back out: now the acceleration of each parent is known.
        std::vector<Six> answer(n, Six{}), total(n, Six{});
        for (int i = 0; i < n; ++i) {
            const Pose& p = now[i];
            Six a{};
            if (p.ways < 6 && links[i].parent >= 0) {
                const Six& up = total[links[i].parent];
                a = six(turning(up), moving(up) + glm::cross(turning(up), p.r));
            }
            if (going) for (int k = 0; k < 6; ++k) a[k] += p.bend[k];
            for (int k = 0; k < p.ways; ++k) for (int m = 0; m < p.ways; ++m) answer[i][k] += inverse[i][k][m] * (left[i][m] - dot(carried[i][m], a));
            for (int k = 0; k < p.ways; ++k) for (int j = 0; j < 6; ++j) a[j] += p.columns[k][j] * answer[i][k];
            total[i] = a;
        }
        return answer;
    }

    // stop: an extra push in each joint, from its limit.
    std::vector<State> rates(const std::vector<State>& s, const std::vector<double>& stop) const {
        std::vector<Pose> now = poses(s);
        std::vector<Six> loads, efforts;
        for (std::size_t i = 0; i < links.size(); ++i) {
            const Link& l = links[i];
            const Pose& p = now[i];
            glm::dvec3 L = timesInertia(l.body, p.q, p.w);
            loads.push_back(six(glm::dvec3(l.torque) - glm::cross(p.w, L), glm::dvec3(l.force) + glm::dvec3(gravity) * massOf(l.body)));
            Six e{};
            if (l.kind == Link::Ball) e = six(p.parentQ * (glm::dvec3(l.twist) - turning(s[i].speeds) * double(l.drag)), glm::dvec3(0.0));
            else if (l.kind != Link::Free) e[0] = l.push - l.drag * s[i].speeds[0] + stop[i];
            efforts.push_back(e);
        }
        std::vector<Six> speedUp = solve(now, loads, efforts, true);
        std::vector<State> rate;
        for (std::size_t i = 0; i < links.size(); ++i) {
            const Six& v = s[i].speeds;
            State d{ v[0], glm::dquat(0.0, v[0], v[1], v[2]) * s[i].q * 0.5, moving(v), speedUp[i] };
            if (links[i].kind == Link::Ball) d.speeds = six(glm::conjugate(now[i].parentQ) * turning(speedUp[i]), glm::dvec3(0.0));
            if (links[i].kind == Link::Hinge || links[i].kind == Link::Slide) d.q = glm::dquat(0.0, 0.0, 0.0, 0.0);
            rate.push_back(d);
        }
        return rate;
    }

    void change(const std::vector<Pose>& now, const std::vector<Six>& by, double size) {
        for (std::size_t i = 0; i < links.size(); ++i) {
            Link& l = links[i];
            glm::vec3 w(turning(by[i]) * size), v(moving(by[i]) * size);
            if (l.kind == Link::Free) { l.body.w += w; l.body.v += v; }
            else if (l.kind == Link::Ball) l.spin += glm::quat(glm::conjugate(now[i].parentQ)) * w;
            else l.speed += float(by[i][0] * size);
        }
    }

    // Limits. A push that stops one joint moves the others too, so with several limits this goes over them many times.
    struct Stop { int link; double way, goal, total; std::vector<Six> response; };     // way: 1 at `least`, -1 at `most`

    Stop makeStop(const std::vector<Pose>& now, int link, double way, double goal) const {
        std::vector<Six> loads(links.size(), Six{}), efforts = loads;
        efforts[link][0] = way;
        return { link, way, goal, 0.0, solve(now, loads, efforts, false) };
    }
    // speed: the speed of every joint. Afterwards none of the stopped ones goes toward its limit faster than its goal.
    static void balance(std::vector<Stop>& stops, std::vector<double>& speed) {
        for (int pass = 0; pass < 200; ++pass) {
            double biggest = 0.0;
            for (Stop& s : stops) {
                double give = s.response[s.link][0] * s.way;
                if (!(give > 0.0)) continue;
                double total = std::max(0.0, s.total + (s.goal - speed[s.link] * s.way) / give), more = total - s.total;
                for (std::size_t i = 0; i < speed.size(); ++i) speed[i] += s.response[i][0] * more;
                s.total = total;
                biggest = std::max(biggest, std::abs(more * give));
            }
            if (biggest < 1e-9) break;
        }
    }
    bool hasLimits(int i) const { return links[i].kind == Link::Hinge || links[i].kind == Link::Slide; }

    // Before a step: which joints would go past a limit? Find the steady push that lets each one just reach it.
    void holdLimits(const std::vector<State>& s, double dt, std::vector<double>& push) const {
        int n = int(links.size());
        bool any = false;
        for (int i = 0; i < n; ++i) any = any || (hasLimits(i) && (std::isfinite(links[i].least) || std::isfinite(links[i].most)));
        if (!any || dt < 0.0) return;
        std::vector<State> rate = rates(s, push);
        std::vector<Pose> now = poses(s);
        std::vector<double> free(n);
        for (int i = 0; i < n; ++i) free[i] = s[i].speeds[0] + rate[i].speeds[0] * dt;
        std::vector<double> speed = free;
        std::vector<Stop> stops;
        for (;;) {                                          // a stop may send another joint to its own limit, so look again
            std::size_t before = stops.size();
            for (int i = 0; i < n; ++i) {
                if (!hasLimits(i) || std::any_of(stops.begin(), stops.end(), [&](const Stop& t) { return t.link == i; })) continue;
                double low = (links[i].least - s[i].angle) / dt, high = (links[i].most - s[i].angle) / dt;
                if (speed[i] < low) stops.push_back(makeStop(now, i, 1.0, low));
                else if (speed[i] > high) stops.push_back(makeStop(now, i, -1.0, -high));
            }
            if (stops.size() == before) break;
            speed = free;
            for (Stop& t : stops) t.total = 0.0;
            balance(stops, speed);
        }
        for (const Stop& t : stops) push[t.link] = t.way * t.total / dt;
    }

    // After a step: a joint that is still a little past its limit is set back to it, and a sudden push stops it there.
    void stopAtLimits() {
        std::vector<std::pair<int, double>> past;
        std::vector<double> speed;
        for (int i = 0; i < int(links.size()); ++i) {
            Link& l = links[i];
            speed.push_back(l.speed);
            if (!hasLimits(i) || (l.angle > l.least && l.angle < l.most)) continue;
            past.push_back({ i, l.angle <= l.least ? 1.0 : -1.0 });
            l.angle = std::max(l.least, std::min(l.angle, l.most));
        }
        if (past.empty()) return;
        std::vector<Pose> now = poses(state());
        std::vector<Stop> stops;
        for (auto& p : past) stops.push_back(makeStop(now, p.first, p.second, 0.0));
        balance(stops, speed);
        for (const Stop& s : stops) change(now, s.response, s.total);
    }
};

}} // namespace atlas::physics
