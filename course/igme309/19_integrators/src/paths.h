#pragma once
// igme/paths.h -- a path tracer for a small room, for example 38. Numbers in, numbers out, no drawing.
// Follow light backward, from the eye: at each surface, leave in a random direction, until the path finds the lamp.
// The average of many paths is the answer. This is Kajiya, "The Rendering Equation", SIGGRAPH 1986, for surfaces
// with no shine. Near the end of each bounce, `aim` may also ask the lamp directly.
#include "rays.h"
#include <cstdint>

namespace igme {

struct Dice {                                           // one each for every row of the picture, so threads never share
    uint32_t s;                                         // xorshift32: Marsaglia, "Xorshift RNGs", 2003
    explicit Dice(uint32_t seed) : s(seed * 2654435761u + 1) { if (s == 0) s = 1; for (int i = 0; i < 4; i++) roll(); }
    float roll() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (s >> 8) / 16777216.f; }     // 0 up to, not including, 1
};

struct Hit { float t = MISS; glm::vec3 at, normal, paint, glow; bool lamp = false; };

struct Room {
    struct ABall { Ball shape; glm::vec3 paint; };
    struct ABox { Box shape; glm::vec3 paint; };
    Box walls;
    glm::vec3 back{ 0.73f, 0.72f, 0.68f }, left{ 0.62f, 0.09f, 0.06f }, right{ 0.08f, 0.3f, 0.52f };  // how much light each sends back
    bool open = true;                                   // no wall at the front (+z), so you can look in
    float lamp = 0.4f;                                  // half the side of a square lamp in the ceiling; 0 for none
    glm::vec3 lampGlow{ 17, 13, 8.5f }, wallGlow{ 0 };
    std::vector<ABall> balls; std::vector<ABox> boxes;

    Room() { walls.lo = glm::vec3(-1); walls.hi = glm::vec3(1); }

    Hit look(const Ray& ray) const {                    // the nearest thing along the ray
        Hit h; float t0, t1;
        if (crossBox(ray, walls, t0, t1) && t1 > 1e-4f) {                      // from the inside: where it leaves
            glm::vec3 n = side(ray, walls, t1, true), p = ray.from + ray.dir * t1;
            if (!(open && n.z < 0)) {
                h.t = t1; h.normal = n; h.glow = wallGlow;
                h.paint = n.x > 0 ? left : n.x < 0 ? right : back;
                if (n.y < 0 && std::max(std::abs(p.x), std::abs(p.z)) < lamp) { h.lamp = true; h.glow = lampGlow; h.paint = glm::vec3(0); }
            }
        }
        for (const ABall& b : balls) {
            float t = hitBall(ray, b.shape);
            if (t > 1e-4f && t < h.t) { h = Hit(); h.t = t; h.normal = (ray.from + ray.dir * t - b.shape.at) / b.shape.r; h.paint = b.paint; h.glow = glm::vec3(0); }
        }
        for (const ABox& b : boxes)
            if (crossBox(ray, b.shape, t0, t1) && t0 > 1e-4f && t0 < h.t) { h = Hit(); h.t = t0; h.normal = side(ray, b.shape, t0, false); h.paint = b.paint; h.glow = glm::vec3(0); }
        h.at = ray.from + ray.dir * h.t;
        return h;
    }

    // One path, from the eye into the room. Average many of these for one pixel.
    glm::vec3 follow(Ray ray, int bounces, bool aim, Dice& dice) const {
        glm::vec3 light(0), share(1);                   // found so far, and how much of it gets back to the eye
        for (int i = 0; i <= bounces; i++) {
            Hit h = look(ray);
            if (h.t == MISS) break;                     // out through the open front
            if (!(aim && h.lamp && i > 0)) light += share * h.glow;     // when aiming, the lamp was counted one bounce ago
            share *= h.paint;
            glm::vec3 p = h.at + h.normal * 1e-3f;
            if (aim && i < bounces) light += share * fromLamp(p, h.normal, dice);
            ray = { p, scatter(h.normal, dice) };
        }
        return light;
    }

private:
    static glm::vec3 side(const Ray& ray, const Box& b, float t, bool inside) {     // the normal of the side that is hit at t
        glm::vec3 p = ray.from + ray.dir * t, n(0); int best = 0; float closest = MISS;
        for (int k = 0; k < 3; k++) {
            bool high = (ray.dir[k] > 0) == inside;     // leaving: the side ahead. Entering: the side behind
            float d = ray.dir[k] == 0 ? MISS : std::abs(p[k] - (high ? b.hi[k] : b.lo[k]));
            if (d < closest) { closest = d; best = k; }
        }
        n[best] = ray.dir[best] > 0 ? -1.f : 1.f;       // always against the ray
        return n;
    }
    // A random direction, more often straight out than along the surface. The chance follows cos, which is also how
    // much a tilted surface collects, so the two cancel, and only the paint is left to multiply by.
    static glm::vec3 scatter(const glm::vec3& n, Dice& dice) {
        float z = 1 - 2 * dice.roll(), a = TWO_PI * dice.roll(), r = std::sqrt(std::max(1 - z * z, 0.f));
        return glm::normalize(n + glm::vec3(r * std::cos(a), r * std::sin(a), z) * 0.9999f);
    }
    // Pick a random spot on the lamp. If nothing is in the way, how much light comes from the whole lamp?
    glm::vec3 fromLamp(const glm::vec3& p, const glm::vec3& n, Dice& dice) const {
        float x = dice.roll(), z = dice.roll();
        glm::vec3 to = glm::vec3(lamp * (2 * x - 1), walls.hi.y, lamp * (2 * z - 1)) - p;
        float d2 = glm::dot(to, to), d = std::sqrt(d2);
        glm::vec3 dir = to / d;
        float here = glm::dot(n, dir), there = dir.y;   // the tilt of the surface, and of the lamp, which faces down
        if (lamp <= 0 || here <= 0 || there <= 0 || look({ p, dir }).t < d - 2e-3f) return glm::vec3(0);
        return lampGlow * (here * there * 4 * lamp * lamp / (PI * d2));
    }
};

} // namespace igme
