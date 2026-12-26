#include "atlas/physics/steering.h"
#include "atlas/test.h"
#include "random.h"
using namespace atlas::physics;
using glm::vec2;
using glm::vec3;

namespace {
const float dt = 1.0f / 60;
template <class V> V anywhere(Random& r, float size) { V v(0.0f); for (int k = 0; k < V::length(); ++k) v[k] = r(-size, size); return v; }
template <class V> Agent<V> at(V x, V v = V(0.0f)) { Agent<V> a; a.x = x; a.v = v; return a; }

template <class V> void tryArrive(Random& r) {
    for (int i = 0; i < 100; ++i) {
        Agent<V> me = at(anywhere<V>(r, 10), anywhere<V>(r, 2));
        me.topSpeed = r(1, 8);
        me.strength = r(4, 30);
        V target = anywhere<V>(r, 10);
        float past = 0, closest = 99;
        for (int k = 0; k < 60 * 40; ++k) {
            move(me, arrive(me, target), dt);
            float d = glm::length(me.x - target);
            closest = std::min(closest, d);
            if (closest < 0.05f) past = std::max(past, d);      // once there, it stays there
            CHECK(glm::length(me.v) <= me.topSpeed * 1.0001f);
        }
        CHECK(past < 0.1f && glm::length(me.x - target) < 1e-3f && glm::length(me.v) < 1e-3f);
    }
}
// An agent that seeks a goal on the far side of a crowd of still and moving obstacles.
template <class V> int hits(Random& r, bool dodge) {
    int count = 0;
    for (int i = 0; i < 200; ++i) {
        V goal(0.0f);
        goal.x = 12;
        Agent<V> me = at(V(0.0f));
        me.radius = 0.3f;
        me.strength = 20;
        std::vector<Obstacle<V>> all;
        for (int k = 0; k < 4; ++k) {
            Obstacle<V> o;
            o.x = anywhere<V>(r, 0.5f);
            o.x.x = 2.5f + 2.5f * k;
            o.v = anywhere<V>(r, k % 2 ? 0.3f : 0.0f);
            o.radius = r(0.2f, 0.6f);
            all.push_back(o);
        }
        bool hit = false;
        for (int k = 0; k < 300; ++k) {
            V a = seek(me, goal);
            if (dodge) if (V side = avoid(me, all); side != V(0.0f)) a = side;
            move(me, a, dt);
            for (Obstacle<V>& o : all) { o.x += o.v * dt; hit = hit || glm::length(o.x - me.x) < o.radius + me.radius; }
        }
        count += hit;
    }
    return count;
}
template <class V> float together(const std::vector<Agent<V>>& all) {     // 1 if everybody goes the same way, and near 0 if not
    V sum(0.0f);
    for (const Agent<V>& a : all) sum += glm::normalize(a.v);
    return glm::length(sum) / float(all.size());
}
template <class V> void tryFlock(Random& r) {
    std::vector<Agent<V>> all;
    for (int i = 0; i < 80; ++i) all.push_back(at(anywhere<V>(r, 4), anywhere<V>(r, 3)));
    float before = together(all);
    FlockRules rules;
    for (int k = 0; k < 60 * 20; ++k) {
        std::vector<V> push = flock(all, rules);
        for (std::size_t i = 0; i < all.size(); ++i) move(all[i], push[i], dt);
    }
    CHECK(before < 0.4f && together(all) > 0.95f);
    std::vector<V> places;
    for (const Agent<V>& a : all) places.push_back(a.x);
    float closest = 99;
    int alone = 0;
    std::vector<std::vector<int>> seen = neighbors(places, rules.reach);
    for (std::size_t i = 0; i < all.size(); ++i) {
        alone += seen[i].empty();
        for (int j : seen[i]) closest = std::min(closest, glm::length(places[j] - places[i]));
    }
    CHECK(alone <= 4);                              // a few may have been left behind at the wild start
    CHECK(closest > 0.3f);
}
} // namespace

TEST_CASE(seek_and_flee) {
    Agent<vec2> me = at(vec2(0, 0), vec2(0, 3));
    for (int i = 0; i < 180; ++i) move(me, seek(me, vec2(100, 0)), dt);
    CHECK_NEAR(me.v.x, me.topSpeed, 0.02);
    CHECK(me.x.x > 9);
    vec2 from = me.x + vec2(1, 0);
    for (int i = 0; i < 180; ++i) move(me, flee(me, from), dt);
    CHECK_NEAR(glm::length(me.v), me.topSpeed, 0.02);
    CHECK(me.x.x < from.x - 5);
    CHECK(seek(me, me.x) == -me.v / me.react);      // already there: no direction, so it stops
}

TEST_CASE(arrive_stops_at_the_target) {
    Random r;
    tryArrive<vec2>(r);
    tryArrive<vec3>(r);
}

TEST_CASE(meeting_time_meets) {
    Random r;
    int met = 0, never = 0;
    for (int i = 0; i < 5000; ++i) {
        vec3 from = anywhere<vec3>(r, 10), target = anywhere<vec3>(r, 10), v = anywhere<vec3>(r, 4);
        float speed = i % 10 ? r(0.5f, 6) : glm::length(v);
        std::optional<float> t = meetingTime(from, speed, target, v);
        auto short_ = [&](float s) { return glm::length(target + v * s - from) - speed * s; };       // above 0: can't be there yet
        if (t) {
            ++met;
            CHECK(std::abs(short_(*t)) < 2e-3f * (1 + speed * *t));
            for (int k = 1; k < 20; ++k) CHECK(short_(*t * k / 20) > -2e-3f * (1 + speed * *t));     // and no sooner
        } else {
            ++never;
            for (float s = 0; s < 200; s += 1) CHECK(short_(s) > -1e-2f);
        }
    }
    CHECK(met > 1000 && never > 200);
}

TEST_CASE(pursue_beats_seek) {
    // A runner crosses in front. Aiming ahead of it gets there sooner than running at it.
    float when[2] = { 99, 99 };
    for (int aim = 0; aim < 2; ++aim) {
        Agent<vec2> me = at(vec2(0, 0));
        vec2 runner(8, -6), v(0, 3);
        for (int i = 0; i < 1200 && when[aim] == 99; ++i) {
            move(me, aim ? pursue(me, runner, v) : seek(me, runner), dt);
            runner += v * dt;
            if (glm::length(runner - me.x) < 0.3f) when[aim] = i * dt;
        }
    }
    CHECK(when[1] < 4 && when[1] < when[0] - 0.5f);

    // And running from where a hunter will be keeps a slower one away.
    Agent<vec2> me = at(vec2(0, 0));
    vec2 hunter(3, 1);
    float closest = 99;
    for (int i = 0; i < 600; ++i) {
        vec2 v = glm::normalize(me.x - hunter) * 3.0f;
        move(me, evade(me, hunter, v), dt);
        hunter += v * dt;
        closest = std::min(closest, glm::length(hunter - me.x));
    }
    CHECK(closest > 1.5f);
}

TEST_CASE(avoid_misses_obstacles) {
    Random r;
    int flat = hits<vec2>(r, false), flatDodge = hits<vec2>(r, true), deep = hits<vec3>(r, false), deepDodge = hits<vec3>(r, true);
    CHECK(flat > 150 && deep > 100);
    CHECK(flatDodge <= 4);                          // 2% of the 200 runs: obstacles can close a gap from both sides
    CHECK(deepDodge <= 4);

    // Head on, with no side that is better: it must still pick one. And two that meet both step aside.
    Agent<vec2> a = at(vec2(0, 0), vec2(4, 0)), b = at(vec2(10, 0), vec2(-4, 0));
    float closest = 99;
    for (int i = 0; i < 180; ++i) {
        vec2 pa = avoid(a, { { b.x, b.v, b.radius } }), pb = avoid(b, { { a.x, a.v, a.radius } });
        move(a, pa == vec2(0) ? seek(a, vec2(10, 0)) : pa, dt);
        move(b, pb == vec2(0) ? seek(b, vec2(0, 0)) : pb, dt);
        closest = std::min(closest, glm::length(a.x - b.x));
    }
    CHECK(closest > 1);
    CHECK(avoid(at(vec2(0, 0), vec2(1, 0)), { { vec2(-3, 0), vec2(0), 1 } }) == vec2(0));      // it is behind me
}

TEST_CASE(stay_off_walls) {
    Random r;
    Box room{ { 0, 0 }, { 100, 1 } };               // a long wall along y = 1
    for (int i = 0; i < 200; ++i) {
        Agent<vec2> me = at(vec2(0, r(4, 8)));
        me.topSpeed = r(1, 8);
        vec2 goal(r(-5, 5), -2);                   // on the other side
        float lowest = 99;
        for (int k = 0; k < 900; ++k) {
            move(me, stayOff(me, seek(me, goal), closest(me.x, room)), dt);
            lowest = std::min(lowest, me.x.y);
        }
        CHECK(lowest > 1 + me.radius);
        CHECK_NEAR(me.x.y, 1 + me.radius + 0.1, 0.05);      // it stopped beside the wall
        CHECK(std::abs(me.x.x - goal.x) < 1);               // and slid along it, to the closest place it can get to
    }
}

TEST_CASE(follow_a_path) {
    std::vector<vec2> path{ { 0, 0 }, { 10, 0 }, { 10, 10 }, { 0, 10 } };
    Agent<vec2> me = at(vec2(0, 2));
    float worst = 0;
    for (int i = 0; i < 1200; ++i) {
        move(me, follow(me, path), dt);
        float off = 99;
        for (int k = 0; k < 3; ++k) off = std::min(off, glm::length(closest(me.x, Segment<vec2>{ path[k], path[k + 1] }) - me.x));
        if (i > 120) worst = std::max(worst, off);
    }
    CHECK(worst < 1);                               // it cuts the corners a little
    CHECK(glm::length(me.x - path.back()) < 0.01f);
}

TEST_CASE(neighbors_match_brute_force) {
    Random r;
    for (int trial = 0; trial < 20; ++trial) {
        std::vector<vec3> pts;
        for (int i = 0; i < 150; ++i) pts.push_back(anywhere<vec3>(r, 5));
        float reach = r(0.5f, 3);
        std::vector<std::vector<int>> got = neighbors(pts, reach);
        for (int i = 0; i < 150; ++i) {
            std::vector<int> want;
            for (int j = 0; j < 150; ++j) if (j != i && glm::length(pts[j] - pts[i]) <= reach) want.push_back(j);
            CHECK(got[i] == want);
        }
    }
}

TEST_CASE(a_flock_forms) {
    Random r;
    tryFlock<vec2>(r);
    tryFlock<vec3>(r);

    // Two in the same place move apart, and one that is alone does nothing.
    std::vector<Agent<vec2>> two{ at(vec2(1, 1)), at(vec2(1, 1)), at(vec2(50, 0)) };
    std::vector<vec2> push = flock(two);
    CHECK(glm::dot(push[0], push[1]) < 0 && push[2] == vec2(0));
}
