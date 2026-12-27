#pragma once
// crowd.h -- a flock, a chase, and a crowd that all want the same place, with no drawing.
// main.cpp draws them, and the tests check them.
#include "atlas/physics/particles.h"
#include "atlas/physics/steering.h"
#include <vector>

struct Crowd {
    using Bird = atlas::physics::Agent<glm::vec2>;
    enum Scene { Flock, Chase, Gather };

    int scene = Flock;
    glm::vec2 half{ 22, 13 };                               // half of the field, in meters
    std::vector<Bird> birds;                                // in Chase: 0 runs, 1 goes to where it is, and 2 goes to where it will be
    std::vector<atlas::physics::Obstacle<glm::vec2>> posts;
    atlas::physics::FlockRules rules;
    std::vector<glm::vec2> path;                            // Chase: where the runner runs
    std::size_t next = 0;
    int caught[3] = { 0, 0, 0 };
    glm::vec2 mouse{ 0, 0 };                                // Flock: a hawk. Gather: the goal
    bool hawk = false;
    float scare = 5.0f;                                     // how far away they see the hawk, m

    void flock(int count = 250) {
        clear(Flock);
        for (int i = 0; i < count; ++i) {
            Bird b = bird(chance(-half.x, half.x) * 0.9f, chance(-half.y, half.y) * 0.9f);
            b.v = chance.inBall<glm::vec2>(b.topSpeed);
            birds.push_back(b);
        }
        for (glm::vec2 p : { glm::vec2(-9, 3), glm::vec2(2, -5), glm::vec2(10, 4) }) posts.push_back({ p, {}, 1.6f });
        clearPosts();
    }
    void chase() {
        clear(Chase);
        for (int k = 0; k < 6; ++k) path.push_back({ 16.0f * std::cos(1.0471976f * float(k)), 10.0f * std::sin(1.0471976f * float(k)) });
        birds = { bird(path[0].x, path[0].y), bird(0, 0), bird(0, 0) };
        birds[0].topSpeed = 5;
        birds[1].topSpeed = birds[2].topSpeed = 6;
    }
    void gather(int count = 60) {
        clear(Gather);
        for (int i = 0; i < count; ++i) birds.push_back(bird(chance(-half.x, half.x) * 0.9f, chance(-half.y, half.y) * 0.9f));
        for (int i = 0; i < 7; ++i) posts.push_back({ { -12.0f + 4 * float(i), i % 2 ? 4.0f : -4.0f }, {}, 1.2f });
        clearPosts();
    }

    void step(float dt) {
        std::vector<glm::vec2> push(birds.size(), glm::vec2(0.0f));
        if (scene == Flock) {
            push = atlas::physics::flock(birds, rules);
            for (std::size_t i = 0; i < birds.size(); ++i) {
                push[i] += cruise(birds[i]);
                if (hawk && glm::length(birds[i].x - mouse) < scare) push[i] += 2.0f * flee(birds[i], mouse);
            }
        }
        if (scene == Chase) {
            Bird& runner = birds[0];
            if (glm::length(path[next] - runner.x) < 1.5f) next = (next + 1) % path.size();
            push[0] = seek(runner, path[next]);
            push[1] = seek(birds[1], runner.x);
            push[2] = pursue(birds[2], runner.x, runner.v);
        }
        if (scene == Gather) {
            // Of the three rules, only "don't crowd" is on, and only for the ones that are very close.
            push = atlas::physics::flock(birds, { 1.2f, 1.2f, 1.0f, 0.0f, 0.0f });
            for (std::size_t i = 0; i < birds.size(); ++i) push[i] += arrive(birds[i], mouse);
        }
        for (std::size_t i = 0; i < birds.size(); ++i) {
            Bird& b = birds[i];
            // What it wants gets at most half of its strength, so that there is always enough left to miss a post.
            push[i] = atlas::physics::detail::capped(push[i], 0.5f * b.strength) + avoid(b, posts);
            // The walls come last, because stayOff takes out what would carry it through.
            push[i] = stayOff(b, push[i], glm::vec2(b.x.x < 0 ? -half.x : half.x, b.x.y));
            push[i] = stayOff(b, push[i], glm::vec2(b.x.x, b.x.y < 0 ? -half.y : half.y));
            move(b, push[i], dt);
            // Steering only nudges, so a crowd can still squeeze somebody into a post. If so, put it back on the edge.
            for (const auto& o : posts) {
                glm::vec2 out = b.x - o.x;
                float in = o.radius + b.radius - glm::length(out);
                if (in > 0.0f) b.x += atlas::physics::detail::toward(out) * in;
            }
        }
        if (scene == Chase)
            for (int k : { 1, 2 })
                if (glm::length(birds[std::size_t(k)].x - birds[0].x) < birds[0].radius + birds[std::size_t(k)].radius) {
                    ++caught[k];
                    birds[std::size_t(k)] = bird(0, 0);     // back to the middle
                    birds[std::size_t(k)].topSpeed = 6;
                }
    }

    // Do they all go the same way? 1: yes. Near 0: every way at once.
    float together() const {
        glm::vec2 sum(0.0f);
        for (const Bird& b : birds) sum += atlas::physics::detail::toward(b.v);
        return birds.empty() ? 0.0f : glm::length(sum) / float(birds.size());
    }

private:
    atlas::physics::Chance chance;
    static Bird bird(float x, float y) {
        Bird b;
        b.x = { x, y };
        b.radius = 0.25f;
        b.topSpeed = 5;
        b.strength = 14;
        return b;
    }
    // Nothing in the three rules keeps a bird flying, so this one does: get back to three quarters of your top speed.
    static glm::vec2 cruise(const Bird& b) { return steer(b, atlas::physics::detail::toward(b.v) * (0.75f * b.topSpeed)) * 0.5f; }
    void clear(int to) {
        scene = to;
        birds.clear();
        posts.clear();
        path.clear();
        next = 1;
        caught[1] = caught[2] = 0;
    }
    void clearPosts() {                                     // nobody starts inside a post
        for (Bird& b : birds)
            for (const auto& o : posts)
                if (glm::length(b.x - o.x) < o.radius + 0.5f) b.x = o.x + glm::normalize(b.x - o.x + glm::vec2(1e-3f, 0)) * (o.radius + 0.6f);
    }
};
