#include "atlas/physics/particles.h"
#include "atlas/test.h"
using namespace atlas::physics;
using glm::vec2;
using glm::vec3;

namespace {
// How much more air leaves a small box around p than comes in, from the wind on each side.
template <class V, class Wind> float pileUp(const Wind& wind, V p) {
    float sum = 0, h = 0.01f;
    for (int k = 0; k < V::length(); ++k) {
        V d(0.0f);
        d[k] = h;
        sum += (wind(p + d)[k] - wind(p - d)[k]) / (2 * h);
    }
    return sum;
}
template <class V> void tryGusts() {
    Gusts<V> gusts(3, 2, 1);
    Chance r;
    float sum = 0;
    int many = 20000;
    for (int i = 0; i < many; ++i) {
        V p = r.inBall<V>(500), v = gusts(p);
        sum += glm::dot(v, v);
        if (i < 500) CHECK_NEAR(pileUp(gusts, p / 100.0f), 0, 0.02);
    }
    CHECK_NEAR(std::sqrt(sum / float(many)), 3, 0.1);
    V before = gusts(V(1.0f));
    gusts.time = 1;
    CHECK(glm::length(gusts(V(1.0f)) - before) > 0.1f);         // it changes
}
} // namespace

TEST_CASE(no_drag_is_a_parabola) {
    Particles<vec2> these;
    these.gravity = { 0, -9.8f };
    Particle<vec2> p;
    p.v = { 3, 5 };
    for (int i = 0; i < 100; ++i) these.move(p, 0.01f);
    CHECK_NEAR(p.x.x, 3, 1e-4);
    CHECK_NEAR(p.x.y, 5 - 4.9, 1e-4);
    CHECK_NEAR(p.v.y, 5 - 9.8, 1e-4);
}

TEST_CASE(drag_matches_a_reference) {
    // Many tiny steps of v' = g + k (wind - v), in double, against one step and many steps.
    for (float k : { 0.001f, 0.019f, 0.021f, 0.5f, 4.0f, 60.0f }) {
        double x = 0, y = 0, vx = 6, vy = 2, h = 1e-5;
        for (int i = 0; i < 100000; ++i) {
            double ax = k * (2 - vx), ay = -9.8 - k * vy;       // the wind blows at 2 m/s along x
            x += h * (vx + 0.5 * h * ax); y += h * (vy + 0.5 * h * ay);
            vx += h * ax * (1 - 0.5 * h * k); vy += h * ay * (1 - 0.5 * h * k);
        }
        for (int steps : { 1, 7, 100 }) {
            Particles<vec2> these;
            these.gravity = { 0, -9.8f };
            these.drag = k;
            these.wind = [](vec2) { return vec2(2, 0); };
            Particle<vec2> p;
            p.v = { 6, 2 };
            for (int i = 0; i < steps; ++i) these.move(p, 1.0f / float(steps));
            CHECK(std::abs(p.x.x - x) < 2e-4 && std::abs(p.x.y - y) < 2e-4);
            CHECK(std::abs(p.v.x - vx) < 2e-4 && std::abs(p.v.y - vy) < 2e-4);
        }
    }
    // A long fall ends at the speed where drag holds up the weight: g / k.
    Particles<vec3> snow;
    snow.gravity = { 0, -9.8f, 0 };
    snow.drag = 7;
    Particle<vec3> flake;
    for (int i = 0; i < 300; ++i) snow.move(flake, 1.0f / 60);
    CHECK_NEAR(flake.v.y, -1.4, 1e-4);
}

TEST_CASE(swirls_turn_and_do_not_pile_up) {
    Swirl flat{ { 1, 2 }, 3, 0.5f };
    Swirl3 deep{ { 1, 0, 2 }, { 0, 0, 1 }, 3, 0.5f };
    CHECK(glm::length(flat({ 1.5f, 2 }) - vec2(0, 3)) < 1e-5f);                 // 3 m/s at 0.5 m, counterclockwise
    CHECK(glm::length(deep({ 1.5f, 0, 9 }) - vec3(0, 3, 0)) < 1e-5f);           // the same around z
    CHECK(glm::length(flat({ 1.4f, 2 })) < 3 && glm::length(flat({ 1.6f, 2 })) < 3);
    CHECK(flat({ 1, 2 }) == vec2(0));
    Chance r;
    for (int i = 0; i < 300; ++i) {
        CHECK_NEAR(pileUp(flat, r.inBall<vec2>(3)), 0, 0.02);
        CHECK_NEAR(pileUp(deep, r.inBall<vec3>(3)), 0, 0.02);
    }

    // Something light goes around and around at the same distance.
    Particles<vec2> dust;
    dust.drag = 5000;
    dust.wind = Swirl{ { 0, 0 }, 2, 1 };
    Particle<vec2> p;
    p.x = { 1, 0 };
    p.v = { 0, 2 };
    float turned = 0;
    for (int i = 0; i < 1200; ++i) {
        vec2 was = p.x;
        dust.move(p, 1.0f / 60);
        turned += std::atan2(was.x * p.x.y - was.y * p.x.x, glm::dot(was, p.x));
    }
    CHECK_NEAR(glm::length(p.x), 1, 0.05);          // its own weight still throws it out a little
    CHECK_NEAR(turned, 40, 1);                      // 2 m/s at 1 m for 20 s
}

TEST_CASE(gusts_have_their_speed_and_do_not_pile_up) {
    tryGusts<vec2>();
    tryGusts<vec3>();
}

TEST_CASE(shorter_steps_get_closer_fast) {
    // In a wind that changes from place to place, half the step should give about a quarter of the error.
    auto run = [](int steps) {
        Particles<vec3> smoke;
        smoke.gravity = { 0, 1, 0 };
        smoke.drag = 3;
        smoke.wind = Gusts<vec3>(2, 1.5f, 1);
        Particle<vec3> p;
        p.v = { 1, 0, 0 };
        for (int i = 0; i < steps; ++i) smoke.move(p, 2.0f / float(steps));
        return p.x;
    };
    vec3 best = run(4096);
    float coarse = glm::length(run(32) - best), fine = glm::length(run(64) - best);
    CHECK(coarse < 0.05f);
    CHECK(coarse / fine > 3 && coarse / fine < 5.5f);
}

TEST_CASE(emitters_keep_their_rate) {
    for (float dt : { 1.0f / 240, 1.0f / 60, 0.09f }) {         // the rate does not depend on the step
        Particles<vec2> these;
        Emitter<vec2> from;
        from.rate = 130;
        from.life = 100;
        from.v = { 5, 0 };
        int steps = int(3 / dt);
        for (int i = 0; i < steps; ++i) { these.step(dt); from.emit(these, dt); }
        CHECK_NEAR(double(these.all.size()), 130 * dt * float(steps), 1.1);
        // A steady stream: one every 1/130 s, so one every 5/130 m.
        std::vector<float> xs;
        for (const Particle<vec2>& p : these.all) xs.push_back(p.x.x);
        std::sort(xs.begin(), xs.end());
        for (std::size_t i = 1; i < xs.size(); ++i) CHECK_NEAR(xs[i] - xs[i - 1], 5.0 / 130, 1e-3);
    }

    Particles<vec3> these;
    Emitter<vec3> from;
    from.x = { 1, 2, 3 };
    from.v = { 0, 4, 0 };
    from.size = 0.5f;
    from.spread = 1;
    from.life = 2;
    from.lifeSpread = 0.5f;
    from.burst(these, 500);
    CHECK(these.all.size() == 500);
    vec3 middle(0);
    for (const Particle<vec3>& p : these.all) {
        CHECK(glm::length(p.x - from.x) <= 0.5001f && glm::length(p.v - from.v) <= 1.0001f);
        CHECK(p.life >= 1.5f && p.life <= 2.5f);
        middle += p.v / 500.0f;
    }
    CHECK(glm::length(middle - from.v) < 0.1f);
}

TEST_CASE(dead_particles_are_reused) {
    Particles<vec2> these;
    Emitter<vec2> from;
    from.rate = 1000;
    from.life = 0.5f;
    from.lifeSpread = 0.2f;
    const Particle<vec2>* place = nullptr;
    these.most = 600;
    these.all.reserve(these.most);
    place = these.all.data();
    for (int i = 0; i < 1200; ++i) {
        these.step(1.0f / 60);
        from.emit(these, 1.0f / 60);
        for (const Particle<vec2>& p : these.all) CHECK(p.age < p.life);
    }
    CHECK_NEAR(double(these.all.size()), 500, 40);              // rate times life
    CHECK(these.all.data() == place);                           // no new memory in 20 s

    these.most = 200;
    these.all.clear();
    for (int i = 0; i < 300; ++i) { these.step(1.0f / 60); from.emit(these, 1.0f / 60); CHECK(these.all.size() <= 200); }
    CHECK(these.all.size() > 180);
    from.rate = 0;
    for (int i = 0; i < 60; ++i) { these.step(1.0f / 60); from.emit(these, 1.0f / 60); }
    CHECK(these.all.empty());
}

TEST_CASE(sparks_bounce) {
    Particles<vec2> these;
    these.gravity = { 0, -9.8f };
    Particle<vec2> p;
    p.x = { 0, 1 };
    p.v = { 2, 0 };
    p.life = 99;
    these.add(p);
    float top = 0;
    bool hit = false;
    for (int i = 0; i < 1000; ++i) {
        these.step(0.001f);
        float was = these.all[0].v.y;
        bounce(these, Plane<vec2>{ { 0, 1 }, 0 }, 0.5f, 0.25f);
        if (these.all[0].v.y > was) { if (hit) break; hit = true; CHECK_NEAR(these.all[0].v.x, 1.5, 1e-4); }
        if (hit) top = std::max(top, these.all[0].x.y);
        CHECK(these.all[0].x.y >= 0);
    }
    CHECK_NEAR(top, 0.25, 0.01);                    // e squared of the first height
}
