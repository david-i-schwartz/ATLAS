#pragma once
// sky.h -- two galaxies, a sun with planets, and a cloud of stars, with no drawing.
// main.cpp draws them, and the tests check them.
#include "atlas/physics/gravity.h"
#include <algorithm>
#include <cmath>
#include <random>
#include <vector>

struct Sky {
    enum Scene { Galaxies, Planets, Cloud } scene = Galaxies;
    atlas::physics::Stars<glm::vec3> stars;     // the units are made up, so that G is 1
    std::vector<int> group;                     // which galaxy a star came from, or which planet this is
    int count = 1000;                           // for the next start

    void start(Scene s) {
        scene = s;
        float wide = stars.gravity.wide;
        stars = {};
        group.clear();
        stars.gravity = { 1.0f, 0.0f, wide };
        random.seed(7);
        if (scene == Galaxies) {
            // They start on a path that nearly falls together, and pass each other a little to the side.
            stars.gravity.soft = 0.15f;
            galaxy({ -10, -2, 0 }, { 1.5f, 0, 0.3f }, glm::normalize(glm::vec3(0.2f, 1, 0.3f)), count / 2, 0);
            galaxy({ 10, 2, 0 }, { -1.5f, 0, -0.3f }, glm::normalize(glm::vec3(-0.6f, 1, -0.2f)), count - count / 2, 1);
        } else if (scene == Planets) {
            add({ 0, 0, 0 }, { 0, 0, 0 }, 100, 0);
            const float far[] = { 1.5f, 2.5f, 4, 7 }, mass[] = { 0.002f, 0.01f, 0.01f, 0.5f };
            for (int i = 0; i < 4; ++i) {
                float a = 1.9f * float(i);
                add(glm::vec3(std::cos(a), 0, std::sin(a)) * far[i], glm::vec3(-std::sin(a), 0, std::cos(a)) * std::sqrt(100 / far[i]), mass[i], i + 1);
            }
            glm::vec3 x = stars.x[4], v = stars.v[4];                       // a moon that goes around the last planet
            add(x + glm::vec3(0, 0, 0.35f), v + glm::vec3(std::sqrt(0.5f / 0.35f), 0, 0), 0.0001f, 5);
        } else {
            // A ball of stars that turns slowly. Nothing holds it up, so it falls in on itself.
            stars.gravity.soft = 0.3f;
            for (int i = 0; i < count; ++i) {
                glm::vec3 p;
                do p = { any(-1, 1), any(-1, 1), any(-1, 1) }; while (glm::dot(p, p) > 1);
                p *= 6.0f;
                add(p, glm::cross(glm::vec3(0, 0.25f, 0), p), 100 / float(count), 0);
            }
        }
        // Take away the drift of the whole, so that it stays in the picture.
        glm::vec3 drift(0.0f);
        float all = 0;
        for (std::size_t i = 0; i < stars.x.size(); ++i) { drift += stars.v[i] * stars.mass[i]; all += stars.mass[i]; }
        for (glm::vec3& v : stars.v) v -= drift / all;
    }

    void step(float dt) { stars.step(dt); }

    // How many pulls the tree adds up for each star, and how far off the total is, on average. It looks at a few stars only.
    struct Cost { float pulls, off; };
    Cost cost(int tries = 40) const {
        atlas::physics::GravityTree<glm::vec3> tree(stars.x, stars.mass);
        atlas::physics::Gravity exact = stars.gravity;
        exact.wide = 0;
        Cost c{ 0, 0 };
        int n = int(stars.x.size());
        tries = std::min(tries, n);
        for (int k = 0; k < tries; ++k) {
            int i = int(long(k) * n / tries), looked = 0;
            glm::vec3 fast = tree.pull(stars.x[i], stars.gravity, i, &looked), slow = tree.pull(stars.x[i], exact, i);
            c.pulls += float(looked) / float(tries);
            if (glm::length(slow) > 0) c.off += glm::length(fast - slow) / glm::length(slow) / float(tries);
        }
        return c;
    }

private:
    std::mt19937 random;
    float any(float low, float high) { return low + (high - low) * float(random() >> 8) / 16777216.0f; }
    void add(glm::vec3 x, glm::vec3 v, float mass, int of) { stars.add(x, v, mass); group.push_back(of); }

    // A heavy middle, and a flat disc of light stars that go around it. `up` is the line that they go around.
    void galaxy(glm::vec3 c, glm::vec3 v, glm::vec3 up, int size, int of) {
        const float middle = 100, each = 5 / float(std::max(1, size));
        add(c, v, middle, of);
        glm::vec3 a = glm::normalize(glm::cross(up, glm::vec3(0, 0, 1))), b = glm::cross(a, up);
        for (int i = 1; i < size; ++i) {
            float r = 0.8f + 4.2f * std::sqrt(any(0, 1)), turn = any(0, 6.2831853f), soft = stars.gravity.soft;
            glm::vec3 out = a * std::cos(turn) + b * std::sin(turn);
            float speed = r * std::sqrt(middle / std::pow(r * r + soft * soft, 1.5f));      // what keeps it on a circle
            add(c + out * r + up * any(-0.1f, 0.1f), v + glm::cross(up, out) * speed, each, of);
        }
    }
};
