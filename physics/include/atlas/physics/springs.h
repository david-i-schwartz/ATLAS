#pragma once
// atlas/physics/springs.h -- ropes, cloth, and other nets of points joined by springs.
//
// A Net is a list of points with mass and a list of springs between them. V is glm::vec2 or glm::vec3.
// Fill the lists yourself, or start with makeRope or makeCloth. Then call one of three steps each frame:
//   stepSprings         semi-implicit Euler. The fastest, but stiff springs need a short dt (see longestStep).
//   stepSpringsImplicit backward Euler. Steady for stiff springs with a long dt, but it damps the motion.
//   stepFixedLengths    no springs: it moves the points until the lengths are right, in passes.
// A net does not hit anything, itself included.
#include <glm/glm.hpp>
#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace atlas { namespace physics {

template <class V> struct NetPoint {
    V x{0.0f};          // meters
    V v{0.0f};          // meters per second
    float im = 0.0f;    // 1 / mass. 0 holds the point in place; to drag it, set its x and v yourself
};

struct Spring {
    int a = 0, b = 0;       // which points it joins
    float rest = 0.0f;      // its length when nothing pulls on it
    float k = 0.0f;         // stiffness, N/m
    float c = 0.0f;         // damping along the spring, N s/m
    bool push = false;      // false: it goes slack when it is short, like a thread. true: it pushes back
};

template <class V> struct Net {
    std::vector<NetPoint<V>> points;
    std::vector<Spring> springs;
    V gravity = down();
    V wind{0.0f};           // how fast the air moves, m/s
    float air = 0.0f;       // air drag on each point, N s/m
    static V down() { V g(0.0f); g.y = -9.81f; return g; }
};

// What one spring does right now. pull is in newtons: it draws the two ends together, or apart if it is negative.
template <class V> struct SpringState {
    V n{0.0f};              // unit vector from a toward b
    float length = 0.0f, pull = 0.0f;
    bool on = false;        // false: the spring is slack, or its ends are in the same place
};
template <class V> SpringState<V> springState(const Net<V>& net, const Spring& s) {
    const NetPoint<V> &a = net.points[s.a], &b = net.points[s.b];
    SpringState<V> now;
    now.length = glm::length(b.x - a.x);
    if (now.length > 0.0f) now.n = (b.x - a.x) / now.length;
    now.on = now.length > 0.0f && (s.push || now.length >= s.rest);
    if (now.on) now.pull = s.k * (now.length - s.rest) + s.c * glm::dot(b.v - a.v, now.n);
    return now;
}

namespace detail {
// The total force on every point: gravity, air, and springs. Held points get one too, which nothing uses.
template <class V> std::vector<V> netForces(const Net<V>& net) {
    std::vector<V> f;
    for (const NetPoint<V>& p : net.points)
        f.push_back(p.im > 0.0f ? net.gravity / p.im + net.air * (net.wind - p.v) : V(0.0f));
    for (const Spring& s : net.springs) {
        SpringState<V> now = springState(net, s);
        f[s.a] += now.pull * now.n;
        f[s.b] -= now.pull * now.n;
    }
    return f;
}
} // namespace detail

template <class V> void stepSprings(Net<V>& net, float dt) {
    std::vector<V> f = detail::netForces(net);
    for (std::size_t i = 0; i < f.size(); ++i) {
        NetPoint<V>& p = net.points[i];
        if (p.im == 0.0f) continue;
        p.v += f[i] * p.im * dt;
        p.x += p.v * dt;
    }
}

// The longest dt that keeps stepSprings steady. It is a safe estimate: the real limit is from 1 to about
// 1.5 times this. More stiffness, more damping, more pieces, or lighter points all make it shorter.
template <class V> float longestStep(const Net<V>& net) {
    std::vector<float> k(net.points.size(), 0.0f), c(net.points.size(), net.air * 0.5f);
    for (const Spring& s : net.springs)
        for (int i : { s.a, s.b }) { k[i] += s.k; c[i] += s.c; }
    float w2 = 0.0f, d = 0.0f;      // no shake of the net is faster than this (squared), or dies down faster than d
    for (std::size_t i = 0; i < k.size(); ++i) {
        w2 = std::max(w2, 2.0f * k[i] * net.points[i].im);
        d = std::max(d, 2.0f * c[i] * net.points[i].im);
    }
    if (w2 == 0.0f && d == 0.0f) return std::numeric_limits<float>::infinity();
    return 4.0f / (d + std::sqrt(d * d + 4.0f * w2));       // where w2 dt^2 + 2 d dt = 4
}

// Backward Euler: it uses the forces at the END of the step. Nobody knows those yet, so it guesses them from how
// each force changes as the points move, and solves for all the velocity changes together (Baraff and Witkin,
// "Large Steps in Cloth Simulation", 1998). The solver is the conjugate gradient method.
template <class V> void stepSpringsImplicit(Net<V>& net, float dt) {
    std::size_t count = net.points.size();
    std::vector<SpringState<V>> now;
    for (const Spring& s : net.springs) now.push_back(springState(net, s));

    // The force that springs answer with when the points move by u, times stiff, or have velocity u, times damp.
    auto resist = [&](const std::vector<V>& u, float stiff, float damp) {
        std::vector<V> f(count, V(0.0f));
        for (std::size_t j = 0; j < now.size(); ++j) {
            if (!now[j].on) continue;
            const Spring& s = net.springs[j];
            V d = u[s.b] - u[s.a], along = glm::dot(d, now[j].n) * now[j].n;
            // Sideways, only a stretched spring resists. A squeezed one would buckle, which this leaves out.
            float side = std::max(0.0f, 1.0f - s.rest / now[j].length);
            V pull = (stiff * s.k + damp * s.c) * along + (stiff * s.k * side) * (d - along);
            f[s.a] -= pull;
            f[s.b] += pull;
        }
        return f;
    };
    auto dot = [&](const std::vector<V>& p, const std::vector<V>& q) {
        double sum = 0.0;
        for (std::size_t i = 0; i < count; ++i) sum += double(glm::dot(p[i], q[i]));
        return sum;
    };
    // Solve A dv = r, where A u = mass u + dt air u + resist(u, dt dt, dt). Held points stay out of it.
    auto times = [&](const std::vector<V>& u) {
        std::vector<V> out = resist(u, dt * dt, dt);
        for (std::size_t i = 0; i < count; ++i) {
            float im = net.points[i].im;
            out[i] = im > 0.0f ? out[i] + u[i] * (1.0f / im + dt * net.air) : V(0.0f);
        }
        return out;
    };
    std::vector<V> v, dv(count, V(0.0f)), r = detail::netForces(net);
    for (const NetPoint<V>& p : net.points) v.push_back(p.im > 0.0f ? p.v : V(0.0f));       // a held point stays
    std::vector<V> later = resist(v, dt, 0.0f);
    for (std::size_t i = 0; i < count; ++i) r[i] = net.points[i].im > 0.0f ? dt * (r[i] - later[i]) : V(0.0f);

    std::vector<V> way = r;
    double size = dot(r, r), enough = size * 1e-12;
    for (std::size_t turn = 0; turn < 6 * count && size > enough; ++turn) {
        std::vector<V> Aw = times(way);
        float go = float(size / dot(way, Aw));
        for (std::size_t i = 0; i < count; ++i) { dv[i] += go * way[i]; r[i] -= go * Aw[i]; }
        double next = dot(r, r);
        for (std::size_t i = 0; i < count; ++i) way[i] = r[i] + float(next / size) * way[i];
        size = next;
    }
    for (std::size_t i = 0; i < count; ++i) {
        NetPoint<V>& p = net.points[i];
        if (p.im == 0.0f) continue;
        p.v += dv[i];
        p.x += p.v * dt;
    }
}

// Position-based: move every point as if it were free, put each pair back at its length, over and over, and take the
// velocity from the move. k and c are not used. It never blows up from stiffness, but more passes or a shorter dt
// make the net stiffer, and lengths that start out wrong turn into speed.
template <class V> void stepFixedLengths(Net<V>& net, float dt, int passes) {
    std::vector<V> old;
    for (NetPoint<V>& p : net.points) {
        old.push_back(p.x);
        if (p.im == 0.0f) continue;
        p.v += (net.gravity + net.air * (net.wind - p.v) * p.im) * dt;
        p.x += p.v * dt;
    }
    for (int pass = 0; pass < passes; ++pass)
        for (const Spring& s : net.springs) {
            NetPoint<V> &a = net.points[s.a], &b = net.points[s.b];
            V d = b.x - a.x;
            float length = glm::length(d), im = a.im + b.im;
            if (im == 0.0f || length == 0.0f || (length < s.rest && !s.push)) continue;
            V fix = d * ((length - s.rest) / (length * im));
            a.x += a.im * fix;
            b.x -= b.im * fix;
        }
    for (std::size_t i = 0; i < old.size(); ++i)
        if (net.points[i].im > 0.0f) net.points[i].v = (net.points[i].x - old[i]) / dt;
}

// A rope from one place to another. It may be longer than the distance between them. k and c are for the WHOLE rope:
// pieces in a row share a stretch, so each piece is `pieces` times as stiff. Points run from 0 to pieces, in order.
// Nothing is held yet: set net.points[0].im = 0 to hang it. For a weight on the end, set net.points.back().im = 1 / mass.
template <class V> Net<V> makeRope(V from, V to, float length, int pieces, float mass, float k, float c) {
    Net<V> net;
    for (int i = 0; i <= pieces; ++i) {
        net.points.push_back({ from + (to - from) * (float(i) / pieces), V(0.0f), (pieces + 1) / mass });
        if (i > 0) net.springs.push_back({ i - 1, i, length / pieces, k * pieces, c * pieces, false });
    }
    return net;
}

// A cloth: across and down are two of its sides, as vectors from the corner. It has nx by ny squares, and point
// (i, j) is number j * (nx + 1) + i. k and c are for EACH spring. There are three kinds of spring: along the threads,
// across each square (against shear), and past every second point (against folding). The last kind always pushes back.
template <class V> Net<V> makeCloth(V corner, V across, V down, int nx, int ny, float mass, float k, float c, bool bending = true) {
    Net<V> net;
    auto id = [&](int i, int j) { return j * (nx + 1) + i; };
    float im = float((nx + 1) * (ny + 1)) / mass;
    for (int j = 0; j <= ny; ++j)
        for (int i = 0; i <= nx; ++i)
            net.points.push_back({ corner + across * (float(i) / nx) + down * (float(j) / ny), V(0.0f), im });
    auto join = [&](int a, int b, bool push) {
        net.springs.push_back({ a, b, glm::length(net.points[b].x - net.points[a].x), k, c, push });
    };
    for (int j = 0; j <= ny; ++j)
        for (int i = 0; i <= nx; ++i) {
            if (i < nx) join(id(i, j), id(i + 1, j), false);
            if (j < ny) join(id(i, j), id(i, j + 1), false);
            if (i < nx && j < ny) { join(id(i, j), id(i + 1, j + 1), false); join(id(i + 1, j), id(i, j + 1), false); }
            if (bending && i + 2 <= nx) join(id(i, j), id(i + 2, j), true);
            if (bending && j + 2 <= ny) join(id(i, j), id(i, j + 2), true);
        }
    return net;
}

}} // namespace atlas::physics
