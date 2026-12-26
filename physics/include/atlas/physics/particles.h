#pragma once
// atlas/physics/particles.h -- sparks, smoke, snow, and leaves: many small things that don't touch each other.
//
// V is glm::vec2 or glm::vec3. `Particles` moves them with gravity, drag, and wind. An `Emitter` makes new ones. `Swirl`
// and `Gusts` are winds. Both are made so that air never piles up anywhere, which is why smoke looks right in them.
#include "atlas/physics/shapes.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <random>
#include <vector>

namespace atlas { namespace physics {

template <class V> struct Particle {
    V x{0.0f}, v{0.0f};
    float age = 0.0f, life = 1.0f;      // s. It dies when its age reaches its life
};

// Random numbers that are the same on every computer for the same seed.
struct Chance {
    std::mt19937 g{ 1 };
    float operator()(float lo, float hi) { return lo + (hi - lo) * float(g() / 4294967296.0); }
    template <class V> V inBall(float r) {          // a random point in a disk or a ball
        V p(0.0f);
        do for (int k = 0; k < V::length(); ++k) p[k] = (*this)(-1, 1); while (glm::dot(p, p) > 1.0f);
        return p * r;
    }
};

template <class V> struct Particles {
    std::vector<Particle<V>> all;       // the living ones, in no special order
    std::size_t most = 10000;           // no new ones are added past this many
    V gravity{0.0f};                    // m/s^2. Hot smoke rises, so point it up for that
    float drag = 0.0f;                  // 1/s. How fast a particle takes on the speed of the air: it gets 63% of the way in 1/drag seconds
    std::function<V(V)> wind;           // the velocity of the air at a place. Leave it empty for still air

    // Moves one particle. The drag is solved exactly, so any drag and any dt are safe, and if the wind is the same
    // everywhere, the whole path is exact.
    void move(Particle<V>& p, float dt) const {
        V air(0.0f);
        if (wind) {                     // use the wind from halfway along the step, or everything drifts out of a swirl
            Particle<V> half = p;
            glide(half, wind(p.x), 0.5f * dt);
            air = wind(half.x);
        }
        glide(p, air, dt);
        p.age += dt;
    }

    void step(float dt) {
        for (std::size_t i = 0; i < all.size();) {
            move(all[i], dt);
            if (all[i].age < all[i].life) { ++i; continue; }
            all[i] = all.back();        // the last one takes the place of a dead one, so no memory is moved or freed
            all.pop_back();
        }
    }

    bool add(const Particle<V>& p) {
        if (all.size() >= most) return false;
        all.push_back(p);
        return true;
    }

private:
    void glide(Particle<V>& p, V air, float dt) const {
        // Solves v' = gravity + drag (air - v).
        float k = drag * dt;
        float a = k > 0.0f ? -std::expm1(-k) / k : 1.0f;                // the average of e^(-drag t) over the step
        float b = k > 0.02f ? (1.0f - a) / k : 0.5f - k / 6.0f;         // 1/2 if there is no drag, as in x = g t^2 / 2
        V push = gravity + drag * air;
        p.x += p.v * (a * dt) + push * (b * dt * dt);
        p.v += (push - drag * p.v) * (a * dt);
    }
};

// Bounces every particle off a plane. e is the restitution, and `slow` is the part of the sideways speed that it loses.
template <class V> void bounce(Particles<V>& these, const Plane<V>& floor, float e = 0.5f, float slow = 0.1f) {
    for (Particle<V>& p : these.all) {
        float under = floor.d - glm::dot(floor.n, p.x), in = glm::dot(floor.n, p.v);
        if (under <= 0.0f) continue;
        p.x += floor.n * under;
        if (in < 0.0f) p.v = (p.v - floor.n * in) * (1.0f - slow) - floor.n * (e * in);
    }
}

template <class V> struct Emitter {
    V x{0.0f}, v{0.0f};                 // where they start, and how fast
    float size = 0.0f;                  // they start anywhere within this distance of x
    float spread = 0.0f;                // m/s. Each one's velocity differs from v by up to this much
    float rate = 100.0f;                // new ones each second
    float life = 1.0f, lifeSpread = 0.0f;       // s. Each one lives life, give or take lifeSpread
    Chance chance;
    float due = 0.0f;                   // the part of a particle that is left over from the last step

    Particle<V> make() {
        Particle<V> p;
        p.x = x + chance.inBall<V>(size);
        p.v = v + chance.inBall<V>(spread);
        p.life = std::max(0.0f, life + chance(-lifeSpread, lifeSpread));
        return p;
    }
    // Call this after step(). The new ones start at even times within the step, so a fast stream has no clumps.
    void emit(Particles<V>& to, float dt) {
        if (rate <= 0.0f) return;
        for (due += rate * dt; due >= 1.0f;) {
            due -= 1.0f;
            Particle<V> p = make();
            to.move(p, std::min(due / rate, dt));
            if (p.age < p.life && !to.add(p)) { due = std::fmod(due, 1.0f); return; }       // full
        }
    }
    void burst(Particles<V>& to, int count) { for (int i = 0; i < count; ++i) to.add(make()); }
};

// Air that turns around a point, or in 3-D, around an axis. It is fastest at `radius` from the middle.
struct Swirl {
    glm::vec2 c{0.0f};
    float speed = 1.0f, radius = 1.0f;          // m/s at that radius (above 0 turns counterclockwise), and m
    glm::vec2 operator()(glm::vec2 p) const {
        glm::vec2 d = p - c;
        return glm::vec2(-d.y, d.x) * (2.0f * speed * radius / (glm::dot(d, d) + radius * radius));
    }
};
struct Swirl3 {
    glm::vec3 c{0.0f}, axis{0.0f, 1.0f, 0.0f};  // the axis is a unit vector, and it turns by the right-hand rule
    float speed = 1.0f, radius = 1.0f;
    glm::vec3 operator()(glm::vec3 p) const {
        glm::vec3 around = glm::cross(axis, p - c);
        return around * (2.0f * speed * radius / (glm::dot(around, around) + radius * radius));
    }
};

// Restless air: a sum of waves in random directions. Each wave blows across the way it travels, never along it, so the
// air does not pile up. The idea is from R. H. Kraichnan, "Diffusion by a Random Velocity Field" (1970).
template <class V> struct Gusts {
    struct Wave { V k, a; float turn, start; };
    std::vector<Wave> waves;
    float time = 0.0f;                  // s. Move it forward to make the gusts change

    // `speed` is the typical (root mean square) speed, `size` is about how wide a gust is in meters, and `lasts` is
    // about how long one takes to change, in seconds.
    Gusts(float speed, float size, float lasts, int count = 24, unsigned seed = 1) {
        const float tau = 6.2831853f;
        Chance chance;
        chance.g.seed(seed);
        for (int i = 0; i < count; ++i) {
            V k = direction(chance), a(0.0f);
            do { a = direction(chance); a -= k * glm::dot(a, k); } while (glm::length(a) < 0.1f);       // square to k
            a *= speed * std::sqrt(2.0f / float(count)) / glm::length(a);
            waves.push_back({ k * (tau / (2.0f * size * chance(0.6f, 1.6f))), a, tau / (2.0f * lasts) * chance(-1, 1), chance(0, tau) });
        }
    }
    V operator()(V p) const {
        V sum(0.0f);
        for (const Wave& w : waves) sum += w.a * std::cos(glm::dot(w.k, p) + w.turn * time + w.start);
        return sum;
    }

private:
    static V direction(Chance& chance) {
        V d(0.0f);
        do d = chance.inBall<V>(1.0f); while (glm::length(d) < 0.1f);
        return glm::normalize(d);
    }
};

}} // namespace atlas::physics
