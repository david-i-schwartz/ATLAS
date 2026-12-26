#pragma once
// atlas/physics/steering.h -- characters that chase, flee, arrive, dodge, and move in a group.
//
// V is glm::vec2 or glm::vec3. Each function below answers with an acceleration. Add up the ones you want, times how
// much each one matters, and give the sum to move(). It keeps the character within its top speed and its strength.
//
// The behaviors are Craig Reynolds's: "Steering Behaviors For Autonomous Characters" (1999), and for groups, "Flocks,
// Herds, and Schools: A Distributed Behavioral Model" (1987). How hard each one pushes is worked out here from the motion.
#include "atlas/physics/closest.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <map>
#include <optional>
#include <vector>

namespace atlas { namespace physics {

template <class V> struct Agent {
    V x{0.0f}, v{0.0f};
    float radius = 0.5f;        // m
    float topSpeed = 4.0f;      // m/s
    float strength = 10.0f;     // the most it can accelerate, m/s^2
    float react = 0.2f;         // seconds that it takes to change to a new speed. Keep dt shorter than this
};

namespace detail {
template <class V> V capped(V a, float most) {
    float len = glm::length(a);
    return len > most ? a * (most / len) : a;
}
template <class V> V toward(V d) {      // a unit vector, or 0 if there is no direction
    float len = glm::length(d);
    return len > 0.0f ? d / len : V(0.0f);
}
inline glm::vec2 sideways(glm::vec2 d) { return toward(glm::vec2(-d.y, d.x)); }
inline glm::vec3 sideways(glm::vec3 d) { return toward(glm::cross(d, std::abs(d.y) < 0.9f * glm::length(d) ? glm::vec3(0, 1, 0) : glm::vec3(1, 0, 0))); }
} // namespace detail

template <class V> void move(Agent<V>& me, V acceleration, float dt) {
    me.v = detail::capped(me.v + detail::capped(acceleration, me.strength) * dt, me.topSpeed);
    me.x += me.v * dt;
}

// Change to the velocity `want`.
template <class V> V steer(const Agent<V>& me, V want) { return (want - me.v) / me.react; }

template <class V> V seek(const Agent<V>& me, V target) { return steer(me, detail::toward(target - me.x) * me.topSpeed); }
template <class V> V flee(const Agent<V>& me, V from) { return steer(me, detail::toward(me.x - from) * me.topSpeed); }

namespace detail {
// The fastest that something may close in on a place `left` meters ahead, and still stop there. Braking at a takes
// s^2 / 2a from a speed s, and this plans on half of its strength. Close in, its own reaction time matters more, and
// a quarter of the distance for each of those is the fastest that never overshoots.
template <class V> float speedToStop(const Agent<V>& me, float left) {
    return std::min(std::sqrt(me.strength * std::max(left, 0.0f)), left / (4.0f * me.react));
}
} // namespace detail

// Like seek, but it slows down so that it stops at the target.
template <class V> V arrive(const Agent<V>& me, V target) {
    V d = target - me.x;
    return steer(me, detail::toward(d) * std::min(me.topSpeed, detail::speedToStop(me, glm::length(d))));
}

// How long until something that leaves `from` now, at this speed, can meet a target that keeps its velocity?
// Solves |target + v t - from| = speed t for the first t >= 0. Nothing comes back if it can never catch up.
template <class V> std::optional<float> meetingTime(V from, float speed, V target, V v) {
    V d = target - from;
    float c = glm::dot(d, d), b = glm::dot(d, v), a = glm::dot(v, v) - speed * speed;
    if (c == 0.0f) return 0.0f;
    if (std::abs(a) < 1e-6f * speed * speed) return b < 0.0f ? std::optional<float>(-0.5f * c / b) : std::nullopt;   // equal speeds
    float under = b * b - a * c;
    if (under < 0.0f) return std::nullopt;
    float root = std::sqrt(under), q = -(b + (b < 0.0f ? -root : root));        // the two answers are q / a and c / q
    float t1 = q / a, t2 = q != 0.0f ? c / q : -1.0f, t = std::min(t1, t2);
    if (t < 0.0f) t = std::max(t1, t2);
    return t >= 0.0f ? std::optional<float>(t) : std::nullopt;
}

// Go to where the target will be, not to where it is. If it is too fast to catch, just chase it.
template <class V> V pursue(const Agent<V>& me, V target, V targetV) {
    return seek(me, target + targetV * meetingTime(me.x, me.topSpeed, target, targetV).value_or(0.0f));
}
template <class V> V evade(const Agent<V>& me, V hunter, V hunterV) {
    return flee(me, hunter + hunterV * (glm::length(hunter - me.x) / me.topSpeed));
}

// Stay near a path of points. `ahead` is how many seconds in front of itself it looks.
template <class V> V follow(const Agent<V>& me, const std::vector<V>& path, float ahead = 0.5f) {
    if (path.empty()) return V(0.0f);
    V look = me.x + me.v * ahead, spot = path[0], along(0.0f);
    float best = std::numeric_limits<float>::infinity();
    for (std::size_t i = 0; i + 1 < path.size(); ++i) {
        V p = closest(look, Segment<V>{ path[i], path[i + 1] });
        if (glm::length(p - look) < best) { best = glm::length(p - look); spot = p; along = detail::toward(path[i + 1] - path[i]); }
    }
    if (glm::length(path.back() - me.x) < me.topSpeed * ahead) return arrive(me, path.back());     // the end of the path
    return seek(me, spot + along * (me.topSpeed * ahead));
}

// Something round to stay clear of. It may move.
template <class V> struct Obstacle {
    V x{0.0f}, v{0.0f};
    float radius = 0.5f;
};

// Finds the first obstacle that it would hit within `ahead` seconds if nobody turned, and pushes to the side just hard
// enough to miss it by `room`. If there is none, it answers 0. It counts far more than the others, so add it last, whole.
template <class V> V avoid(const Agent<V>& me, const std::vector<Obstacle<V>>& others, float ahead = 1.5f, float room = 0.1f) {
    float soonest = ahead;
    V push(0.0f);
    for (const Obstacle<V>& o : others) {
        V d = o.x - me.x, v = o.v - me.v;                   // where it is and how it moves, as I see it
        float keep = me.radius + o.radius + room, vv = glm::dot(v, v), now = glm::length(d);
        if (now >= keep && (vv == 0.0f || glm::dot(d, v) >= 0.0f)) continue;            // moving apart
        float t = vv > 0.0f ? std::max(0.0f, -glm::dot(d, v) / vv) : 0.0f;              // when we are closest
        V miss = d + v * t;
        float gap = glm::length(miss);
        // We touch before we are closest, so there is less time than t.
        float touch = now < keep ? 0.0f : gap < keep ? t - std::sqrt((keep * keep - gap * gap) / vv) : ahead;
        if (touch >= soonest) continue;
        soonest = touch;
        V away = gap > 1e-3f * keep ? -miss / gap : detail::sideways(vv > 0.0f ? v : V(d + V(1e-3f)));     // straight at it: pick a side
        float time = std::max(t, 0.1f);
        push = away * (2.0f * (keep - gap) / (time * time));        // from rest, a push of a moves a t^2 / 2 in a time t
    }
    return push;
}

// Stay off a wall. Give it the acceleration that you were about to use, and the closest point of the wall to me (see
// closest.h). It takes out only the part that would carry me too close, so I can still slide along the wall.
template <class V> V stayOff(const Agent<V>& me, V acceleration, V wall, float room = 0.1f) {
    V out = detail::toward(me.x - wall);
    float left = glm::length(me.x - wall) - me.radius - room, closing = -glm::dot(me.v, out);
    float least = (closing - detail::speedToStop(me, left)) / me.react;     // what it takes to stop in time
    float along = glm::dot(acceleration, out);
    if (along >= least) return acceleration;
    least = std::min(least, me.strength);
    // Stopping comes first, and what is left of my strength goes to the rest.
    return out * least + detail::capped(acceleration - out * along, std::sqrt(me.strength * me.strength - least * least));
}

// For each point, the others within `reach` of it, in order. It uses a grid, so big groups stay quick.
template <class V> std::vector<std::vector<int>> neighbors(const std::vector<V>& pts, float reach) {
    using Cell = std::array<int, V::length()>;
    auto cellOf = [&](V p) {
        Cell c{};
        for (int k = 0; k < V::length(); ++k) c[k] = int(std::floor(p[k] / reach));
        return c;
    };
    std::map<Cell, std::vector<int>> cells;
    for (int i = 0; i < int(pts.size()); ++i) cells[cellOf(pts[i])].push_back(i);
    std::vector<std::vector<int>> found(pts.size());
    int around = V::length() == 2 ? 9 : 27;
    for (int i = 0; i < int(pts.size()); ++i) {
        Cell home = cellOf(pts[i]);
        for (int n = 0; n < around; ++n) {                  // its own cell, and every cell beside it
            Cell c = home;
            for (int k = 0, m = n; k < V::length(); ++k, m /= 3) c[k] += m % 3 - 1;
            auto at = cells.find(c);
            if (at == cells.end()) continue;
            for (int j : at->second) if (j != i && glm::length(pts[j] - pts[i]) <= reach) found[i].push_back(j);
        }
        std::sort(found[i].begin(), found[i].end());
    }
    return found;
}

struct FlockRules {
    float reach = 3.0f;         // how far each one sees, m
    float room = 1.2f;          // how close is too close, m
    float apart = 1.5f, align = 1.0f, gather = 0.5f;        // how much each rule matters
};

// The three rules of a flock, for everybody at once: don't crowd, go the way the others go, and stay with them.
template <class V> std::vector<V> flock(const std::vector<Agent<V>>& all, const FlockRules& rules = {}) {
    std::vector<V> places, answers(all.size(), V(0.0f));
    for (const Agent<V>& a : all) places.push_back(a.x);
    std::vector<std::vector<int>> others = neighbors(places, rules.reach);
    for (std::size_t i = 0; i < all.size(); ++i) {
        if (others[i].empty()) continue;
        const Agent<V>& me = all[i];
        V crowd(0.0f), speed(0.0f), middle(0.0f);
        for (int j : others[i]) {
            V d = me.x - all[j].x;
            float gap = glm::length(d);
            if (gap < rules.room) {                         // harder when closer
                V out = gap > 0.0f ? d / gap : V(int(i) < j ? 1.0f : -1.0f) / std::sqrt(float(V::length()));
                crowd += out * (1.0f - gap / rules.room);
            }
            speed += all[j].v;
            middle += all[j].x;
        }
        float count = float(others[i].size());
        V in = middle / count - me.x;
        answers[i] = crowd * (rules.apart * me.strength) + steer(me, speed / count) * rules.align
                   + in * (rules.gather * me.strength / rules.reach);
    }
    return answers;
}

}} // namespace atlas::physics
