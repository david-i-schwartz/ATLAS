#pragma once
// arm.h -- a robot arm and a crane, moved by motors, with no drawing.
// main.cpp draws them, and the tests check them.
#include "atlas/physics/linkage.h"
#include "atlas/physics/pid.h"
#include <algorithm>
#include <cmath>
#include <vector>

struct Arm {
    enum Scene { Robot, Crane } scene = Robot;
    atlas::physics::Linkage linkage;
    std::vector<glm::vec3> half;        // half of each side of each link, for drawing. Both lists have the same order
    int load = 0;                       // which link is the weight
    float weight = 20.0f;               // kg
    float strongest = 1000.0f;          // of the shoulder and the turntable, N m. The elbow has 0.6 of it. The crane's cart gets N
    float quickness = 6.0f;             // of the robot's motors: see springDamper in pid.h
    bool calm = true;                   // the crane works against the swing
    glm::vec3 goal{0.0f};               // where the hand, or the crane's cart, should go
    glm::vec3 wish{0.0f};               // the robot's hand is led along this point, which goes to the goal at a steady pace

    static constexpr float Shoulder = 1.6f, Upper = 1.2f, Fore = 1.0f;     // meters: the height of the shoulder, and two lengths
    static constexpr float Rail = 6.0f, Cable = 4.0f;                      // the crane

    // A turntable, an upper arm, a forearm, and a weight that a wrist keeps level. At angle 0 the arm points along x.
    void robot() {
        begin(Robot, 20.0f, 1000.0f);
        link(linkage.addHinge(-1, brick({ 0, 0.5f * Shoulder, 0 }, { 0.15f, 0.5f * Shoulder, 0.15f }, 30), { 0, 0, 0 }, { 0, 1, 0 }));
        link(linkage.addHinge(0, brick({ 0.5f * Upper, Shoulder, 0 }, { 0.5f * Upper, 0.08f, 0.08f }, 12), { 0, Shoulder, 0 }, { 0, 0, 1 }));
        link(linkage.addHinge(1, brick({ Upper + 0.5f * Fore, Shoulder, 0 }, { 0.5f * Fore, 0.06f, 0.06f }, 8), { Upper, Shoulder, 0 }, { 0, 0, 1 }));
        load = link(linkage.addHinge(2, brick({ Upper + Fore, Shoulder - 0.2f, 0 }, glm::vec3(0.18f), weight), { Upper + Fore, Shoulder, 0 }, { 0, 0, 1 }));
        linkage.links[1].least = -0.15f; linkage.links[1].most = 2.2f;
        linkage.links[2].least = -2.7f; linkage.links[2].most = 0.0f;
        for (auto& l : linkage.links) l.drag = 1.0f;
        goal = wish = { 1.4f, 1.4f, 0.6f };
        glm::vec3 pose = reach(wish);
        for (int i = 0; i < 3; ++i) linkage.links[i].angle = pose[i];
        linkage.links[3].angle = -pose[1] - pose[2];
        linkage.place();
    }

    // A cart on a rail, a cable made of ten rods, and a heavy load.
    void crane() {
        begin(Crane, 500.0f, 8000.0f);
        const int rods = 10;
        const float rod = Cable / rods;
        link(linkage.addSlide(-1, brick({ -3, Rail, 0 }, { 0.4f, 0.15f, 0.3f }, CartMass), { 1, 0, 0 }));
        for (int i = 0; i < rods; ++i) {
            float y = Rail - rod * float(i);
            link(linkage.addBall(i, brick({ -3, y - 0.5f * rod, 0 }, { 0.02f, 0.5f * rod, 0.02f }, 1), { -3, y, 0 }));
        }
        load = link(linkage.addBall(rods, brick({ -3, Rail - Cable - 0.4f, 0 }, glm::vec3(0.4f), weight), { -3, Rail - Cable, 0 }));
        linkage.links[0].least = -3.0f; linkage.links[0].most = 9.0f;       // the rail goes from x = -6 to x = 6
        for (auto& l : linkage.links) if (l.kind == atlas::physics::Link::Ball) l.drag = 0.02f;
        goal = { -3, Rail, 0 };
    }

    void step(float dt) {
        auto& all = linkage.links;
        all[load].body.invMass = 1.0f / weight;
        all[load].body.invMoments = 1.0f / atlas::physics::boxMoments(weight, half[load]);
        if (scene == Robot) moveRobot(dt); else moveCrane();
        linkage.step(dt);
    }

    // Where the hand is: the end of the forearm. For the crane, the cart.
    glm::vec3 hand() const {
        if (scene == Crane) return linkage.links[0].body.x;
        const auto& b = linkage.links[2].body;
        return b.x + b.q * glm::vec3(0.5f * Fore, 0, 0);
    }
    // How far the crane's load is from hanging straight down, in meters.
    float swing() const { glm::vec3 d = linkage.links[load].body.x - linkage.links[0].body.x; return std::sqrt(d.x * d.x + d.z * d.z); }

    // The angles of the turntable, the shoulder, and the elbow that put the hand at p, from the law of cosines. A point
    // that is too far or too near gets the closest that the arm can do.
    static glm::vec3 reach(glm::vec3 p) {
        float out = std::sqrt(p.x * p.x + p.z * p.z), up = p.y - Shoulder;
        float d = std::clamp(std::sqrt(out * out + up * up), 0.6f, Upper + Fore - 0.02f);
        float elbow = -std::acos(std::clamp((d * d - Upper * Upper - Fore * Fore) / (2 * Upper * Fore), -1.0f, 1.0f));
        float inner = std::acos(std::clamp((d * d + Upper * Upper - Fore * Fore) / (2 * d * Upper), -1.0f, 1.0f));
        return { std::atan2(-p.z, p.x), std::atan2(up, out) + inner, elbow };
    }

private:
    static constexpr float CartMass = 100.0f;
    atlas::physics::Pid<float> motors[4];

    void begin(Scene s, float newWeight, float newStrongest) {
        scene = s;
        weight = newWeight;
        strongest = newStrongest;
        linkage = {};
        half.clear();
        for (auto& m : motors) m = {};
    }
    glm::vec3 made{0.0f};               // the size of the solid that brick() made last
    atlas::physics::Body3 brick(glm::vec3 x, glm::vec3 size, float mass) {
        atlas::physics::Body3 b;
        b.x = x;
        b.invMass = 1.0f / mass;
        b.invMoments = 1.0f / atlas::physics::boxMoments(mass, size);
        made = size;
        return b;
    }
    int link(int i) { half.push_back(made); return i; }

    // How hard it is to turn joint i: the mass of everything after it, times the square of its distance from the joint's line.
    float moment(int i) const {
        const auto& all = linkage.links;
        glm::vec3 axis = i == 0 ? glm::vec3(0, 1, 0) : all[i].body.q * glm::vec3(0, 0, 1);
        glm::vec3 p = all[i].body.x - all[i].body.q * all[i].arm;
        float sum = 0.5f;
        for (std::size_t k = std::size_t(i); k < all.size(); ++k) {
            glm::vec3 d = all[k].body.x - p;
            d -= axis * glm::dot(d, axis);
            sum += glm::dot(d, d) / all[k].body.invMass;
        }
        return sum;
    }

    void moveRobot(float dt) {
        glm::vec3 way = goal - wish;
        float far = glm::length(way), pace = 1.5f * dt;                     // 1.5 meters per second
        wish = far <= pace ? goal : wish + way * (pace / far);
        glm::vec3 pose = reach(wish);
        auto& all = linkage.links;
        const float share[] = { 1.0f, 1.0f, 0.6f, 0.3f };
        for (int i = 0; i < 4; ++i) {
            atlas::physics::Pid<float> best = atlas::physics::springDamperAndSum<float>(moment(i), quickness);
            motors[i].p = best.p; motors[i].i = best.i; motors[i].d = best.d;
            motors[i].strongest = strongest * share[i];
            float want = i < 3 ? pose[i] : -all[1].angle - all[2].angle;    // the wrist keeps the weight level
            float error = i == 0 ? atlas::physics::turnTo(all[0].angle, want) : want - all[i].angle;
            all[i].push = motors[i].push(error, all[i].speed, dt);
        }
    }

    // The cart is pushed so that it speeds up as a spring and a damper say. To calm the load, it also goes after
    // it: toward the side where the load hangs, and toward the side that it swings to. The last part makes up for the pull
    // of the cable. Swings must be small for this, and these strengths fit a cable of about 4 m.
    void moveCrane() {
        auto& all = linkage.links;
        const auto &cart = all[0].body, &b = all[load].body;
        float speedUp = atlas::physics::springDamper<float>(1.0f, 0.8f).push(goal.x - cart.x.x, cart.v.x, 0.0f);
        if (calm) speedUp += 2.1f * (b.x.x - cart.x.x) + 1.4f * (b.v.x - cart.v.x);
        float pull = weight * 9.81f * (b.x.x - cart.x.x) / (Cable + 0.4f);
        all[0].push = std::clamp(CartMass * speedUp - pull, -strongest, strongest);
    }
};
