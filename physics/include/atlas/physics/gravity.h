#pragma once
// atlas/physics/gravity.h -- gravity between many bodies: every one pulls on every other one.
//
// With n bodies that is n (n - 1) / 2 pulls, which is too slow for thousands. So the bodies go into a tree of boxes, and
// a group that is far away pulls as if it were one body at its center of mass. (J. Barnes and P. Hut, "A hierarchical
// O(N log N) force-calculation algorithm", 1986.)
//
// V is glm::vec2 or glm::vec3. In 2D the bodies still pull as they do in space, with the square of the distance.
#include "atlas/physics/bounds.h"
#include <array>
#include <cmath>
#include <numeric>
#include <vector>

namespace atlas { namespace physics {

struct Gravity {
    float G = 6.6743e-11f;      // in meters, kilograms, and seconds. For a game, use units that make this about 1
    // Two bodies that pass very close would pull almost without limit, and fly apart. This makes them pull as if each one
    // were spread out over about this distance. 0 is true gravity.
    float soft = 0.0f;
    // A group counts as one body if its box is smaller than wide * its distance. 0 adds up every pull, and 0.5 is usually
    // off by less than 1 percent. Keep it at 1 or less.
    float wide = 0.5f;
};

template <class V> class GravityTree {
public:
    GravityTree(const std::vector<V>& places, const std::vector<float>& masses) : at(places), mass(masses), ids(places.size()) {
        std::iota(ids.begin(), ids.end(), 0);
        if (ids.empty()) return;
        Range<V> box{ at[0], at[0] };
        for (const V& p : at) box = both(box, Range<V>{ p, p });
        V size = box.hi - box.lo;
        float side = 0.0f;
        for (int k = 0; k < V::length(); ++k) side = std::max(side, size[k]);
        build(0, int(ids.size()), (box.lo + box.hi) * 0.5f, side * 0.5f, 0);
    }

    // The acceleration at p. To leave out body number i, which can't pull on itself, give i as `skip`.
    // `looked`, if you give it, counts the pulls that were added up.
    V pull(V p, const Gravity& g, int skip = -1, int* looked = nullptr) const {
        V total(0.0f);
        int count = nodes.empty() ? 0 : look(p, g, skip, total);
        if (looked) *looked = count;
        return total * g.G;
    }

private:
    // A cube with everything in it. Its first child, if it has any, is the next node, and `after` is the node that comes
    // after all of its children.
    struct Node { V c; float half; V center; float mass; int first, count, after; bool leaf; };
    std::vector<V> at;
    std::vector<float> mass;
    std::vector<int> ids;       // each node holds ids[first] to ids[first + count - 1]
    std::vector<Node> nodes;

    void build(int first, int count, V c, float half, int depth) {
        int me = int(nodes.size());
        double all = 0.0;
        std::array<double, 3> sum{};
        for (int k = first; k < first + count; ++k) {
            int i = ids[k];
            all += mass[i];
            for (int a = 0; a < V::length(); ++a) sum[a] += double(mass[i]) * at[i][a];
        }
        V center = c;
        if (all > 0.0) for (int a = 0; a < V::length(); ++a) center[a] = float(sum[a] / all);
        bool leaf = count <= 4 || depth >= 40;              // bodies in one place can't be parted, so stop some time
        nodes.push_back({ c, half, center, float(all), first, count, 0, leaf });
        if (!leaf) {
            // Sort the bodies by which corner of the cube they are in: 4 corners in 2D, and 8 in 3D.
            int from = first, end = first + count;
            for (int corner = 0; corner < (1 << V::length()) && from < end; ++corner) {
                auto here = [&](int i) {
                    for (int a = 0; a < V::length(); ++a) if ((at[i][a] >= c[a]) != bool(corner >> a & 1)) return false;
                    return true;
                };
                int cut = int(std::partition(ids.begin() + from, ids.begin() + end, here) - ids.begin());
                if (cut == from) continue;
                V next = c;
                for (int a = 0; a < V::length(); ++a) next[a] += (corner >> a & 1 ? 0.5f : -0.5f) * half;
                build(from, cut - from, next, half * 0.5f, depth + 1);
                from = cut;
            }
        }
        nodes[me].after = int(nodes.size());
    }

    static void add(V d, float m, const Gravity& g, V& total) {
        float far2 = glm::dot(d, d) + g.soft * g.soft;
        if (far2 > 0.0f) total += d * (m / (far2 * std::sqrt(far2)));
    }
    int look(V p, const Gravity& g, int skip, V& total) const {
        int count = 0;
        for (int n = 0; n < int(nodes.size()); ) {
            const Node& node = nodes[n];
            V d = node.center - p;
            float size = 2.0f * node.half;
            bool inside = glm::all(glm::lessThanEqual(glm::abs(p - node.c), V(node.half * 1.001f)));    // then it may hold p's own body
            if (!inside && size * size < g.wide * g.wide * glm::dot(d, d)) { add(d, node.mass, g, total); ++count; n = node.after; continue; }
            if (node.leaf) for (int k = node.first; k < node.first + node.count; ++k) if (int i = ids[k]; i != skip) { add(at[i] - p, mass[i], g, total); ++count; }
            ++n;                                            // the first child, or whatever comes after a leaf
        }
        return count;
    }
};

// The acceleration of every body, from all of the others.
template <class V> std::vector<V> pulls(const std::vector<V>& places, const std::vector<float>& masses, const Gravity& g) {
    GravityTree<V> tree(places, masses);
    std::vector<V> all;
    for (int i = 0; i < int(places.size()); ++i) all.push_back(tree.pull(places[i], g, i));
    return all;
}

// Stars, planets, and moons.
template <class V> struct Stars {
    std::vector<V> x, v;        // where each one is, and its velocity
    std::vector<float> mass;
    Gravity gravity;

    void add(V place, V velocity, float m) { x.push_back(place); v.push_back(velocity); mass.push_back(m); }

    // Half of the move, the whole pull, and the other half of the move. Orbits keep their size this way, for as long as
    // you like, if dt stays the same.
    void step(float dt) {
        for (std::size_t i = 0; i < x.size(); ++i) x[i] += v[i] * (0.5f * dt);
        std::vector<V> a = pulls(x, mass, gravity);
        for (std::size_t i = 0; i < x.size(); ++i) { v[i] += a[i] * dt; x[i] += v[i] * (0.5f * dt); }
    }
};

}} // namespace atlas::physics
