#include "atlas/physics/gravity.h"
#include "atlas/test.h"
#include "random.h"
using namespace atlas::physics;
using glm::vec2;
using glm::vec3;

namespace {
// The plain way, in doubles.
template <class V> std::vector<V> everyPull(const std::vector<V>& x, const std::vector<float>& m, const Gravity& g) {
    std::vector<V> all;
    for (std::size_t i = 0; i < x.size(); ++i) {
        glm::dvec3 a(0);
        for (std::size_t j = 0; j < x.size(); ++j) {
            if (i == j) continue;
            glm::dvec3 d(0);
            for (int k = 0; k < V::length(); ++k) d[k] = double(x[j][k]) - x[i][k];
            double r2 = glm::dot(d, d) + double(g.soft) * g.soft;
            if (r2 > 0) a += d * (double(g.G) * m[j] / (r2 * std::sqrt(r2)));
        }
        V out(0);
        for (int k = 0; k < V::length(); ++k) out[k] = float(a[k]);
        all.push_back(out);
    }
    return all;
}
template <class V> void cloud(Random& r, int n, std::vector<V>& x, std::vector<float>& m) {
    x.clear(); m.clear();
    for (int i = 0; i < n; ++i) {
        V p(0);
        float spread = i % 3 ? 1.0f : 0.05f;                // a third of them in a tight clump
        for (int k = 0; k < V::length(); ++k) p[k] = 2 + spread * r(-5, 5);
        x.push_back(p);
        m.push_back(r(0.1f, 3));
    }
}
struct Off { float usual, worst; };
template <class V> Off offBy(const std::vector<V>& a, const std::vector<V>& b) {            // compared to the average pull
    float size = 0, sum = 0, off = 0;
    for (std::size_t i = 0; i < a.size(); ++i) {
        float o = glm::length(a[i] - b[i]);
        size += glm::length(b[i]); sum += o; off = std::max(off, o);
    }
    return { sum / size, off / (size / float(a.size())) };
}
double energy(const Stars<vec3>& s) {
    double e = 0;
    for (std::size_t i = 0; i < s.x.size(); ++i) {
        e += 0.5 * s.mass[i] * glm::dot(s.v[i], s.v[i]);
        for (std::size_t j = 0; j < i; ++j)
            e -= double(s.gravity.G) * s.mass[i] * s.mass[j] / std::sqrt(glm::dot(s.x[i] - s.x[j], s.x[i] - s.x[j]) + s.gravity.soft * s.gravity.soft);
    }
    return e;
}
template <class V> void compare() {
    Random r;
    std::vector<V> x;
    std::vector<float> m;
    for (int n : { 0, 1, 2, 5, 60, 900 }) {
        cloud(r, n, x, m);
        Gravity g;
        g.G = 1; g.soft = 0.05f; g.wide = 0;
        std::vector<V> right = everyPull(x, m, g), all = pulls(x, m, g);
        CHECK(int(all.size()) == n);
        if (n < 2) continue;
        CHECK(offBy(all, right).worst < 1e-4f);             // wide = 0 adds up every one
        g.wide = 0.5f;
        Off half = offBy(pulls(x, m, g), right);
        g.wide = 0.25f;
        Off quarter = offBy(pulls(x, m, g), right);
        if (n == 900) {
            std::printf("       %d in %dD: usually off by %.2f%%, at worst %.2f%%. With wide = 0.25, %.2f%% and %.2f%%\n", n, int(V::length()), 100 * half.usual, 100 * half.worst, 100 * quarter.usual, 100 * quarter.worst);
            CHECK(half.usual < 0.01f && half.worst < 0.1f && quarter.usual < 0.4f * half.usual);
        }
    }
}
} // namespace

TEST_CASE(gravity_tree_matches_every_pull) { compare<vec2>(); compare<vec3>(); }

// Two stars circle around the point between them. With m1 + m2 = 3 and 2 apart, one lap takes 2 pi sqrt(2^3 / 3).
TEST_CASE(two_stars_circle_each_other) {
    Stars<vec3> s;
    s.gravity.G = 1;
    float spin = std::sqrt(3.0f / 8), lap = 6.2831853f / spin;
    s.add({ 2.0f / 3, 0, 0 }, { 0, 0, 2.0f / 3 * spin }, 2);
    s.add({ -4.0f / 3, 0, 0 }, { 0, 0, -4.0f / 3 * spin }, 1);
    std::vector<vec3> start = s.x;
    for (int i = 0; i < 2000; ++i) s.step(lap / 1000);
    for (int i = 0; i < 2; ++i) CHECK(glm::length(s.x[i] - start[i]) < 2e-3f);
}

// Three equal bodies chase each other along a figure eight, a path that A. Chenciner and R. Montgomery proved in 2000.
// The start and the time for a lap are C. Simo's numbers.
TEST_CASE(three_bodies_dance_a_figure_eight) {
    Stars<vec2> s;
    s.gravity.G = 1;
    vec2 x(0.97000436f, -0.24308753f), v(-0.93240737f, -0.86473146f);
    s.add(x, -0.5f * v, 1);
    s.add(-x, -0.5f * v, 1);
    s.add(vec2(0), v, 1);
    std::vector<vec2> start = s.x;
    const float lap = 6.32591398f;
    for (int i = 0; i < 1000; ++i) s.step(lap / 3000);
    CHECK(glm::length(s.x[0] - start[2]) + glm::length(s.x[0] - start[1]) > 0.1f);      // a third of a lap: they have changed places
    float place = 9;
    for (int k = 1; k < 3; ++k) place = std::min(place, glm::length(s.x[0] - start[k]));
    CHECK(place < 1e-2f);
    for (int i = 0; i < 2000; ++i) s.step(lap / 3000);
    for (int i = 0; i < 3; ++i) CHECK(glm::length(s.x[i] - start[i]) < 1e-2f);
}

// Newton: a hollow ball pulls nothing inside it, and outside it pulls as if it were all at its center.
TEST_CASE(hollow_ball_pulls_only_outside) {
    std::vector<vec3> x;
    const int n = 20000;
    for (int i = 0; i < n; ++i) {                           // evenly spread, along a spiral
        float y = 1 - (2 * float(i) + 1) / float(n), r = std::sqrt(1 - y * y), a = 2.39996323f * float(i);
        x.push_back({ r * std::cos(a), y, r * std::sin(a) });
    }
    GravityTree<vec3> tree(x, std::vector<float>(n, 1.0f / n));
    Gravity g;
    g.G = 1;
    g.wide = 0.3f;
    for (vec3 p : { vec3(0), vec3(0.5f, 0, 0), vec3(-0.3f, 0.4f, 0.5f) }) CHECK(glm::length(tree.pull(p, g)) < 0.01f);
    for (vec3 p : { vec3(1.5f, 0, 0), vec3(-2, 3, 4), vec3(0, -50, 0) }) {
        float r = glm::length(p);
        CHECK(glm::length(tree.pull(p, g) + p / (r * r * r)) < 0.01f / (r * r));
    }
}

TEST_CASE(star_cluster_keeps_its_energy_and_momentum) {
    Random r;
    Stars<vec3> s;
    s.gravity.G = 1;
    s.gravity.soft = 0.1f;
    for (int i = 0; i < 200; ++i) s.add({ r(-1, 1), r(-1, 1), r(-1, 1) }, vec3(r(-1, 1), r(-1, 1), r(-1, 1)) * 0.6f, 1.0f / 200);
    auto momentum = [&] { vec3 p(0); for (std::size_t i = 0; i < s.x.size(); ++i) p += s.v[i] * s.mass[i]; return p; };
    double before = energy(s);
    vec3 start = momentum();
    for (int i = 0; i < 400; ++i) s.step(0.01f);
    std::printf("       energy %.4f, then %.4f\n", before, energy(s));
    CHECK(std::abs(energy(s) - before) < 0.01 * std::abs(before));
    CHECK(glm::length(momentum() - start) < 2e-3f);         // far groups break Newton's third law by a hair
}

TEST_CASE(gravity_tree_with_odd_input) {
    Gravity g;
    g.G = 1;
    std::vector<vec2> x(50, vec2(3, 4));                    // all in one place: no way to tell which way to pull
    for (vec2 a : pulls(x, std::vector<float>(50, 1.0f), g)) CHECK(a == vec2(0));
    x.push_back({ 5, 4 });
    std::vector<vec2> a = pulls(x, std::vector<float>(51, 1.0f), g);
    CHECK_NEAR(a[50].x, -50.0 / 4, 1e-4);
    CHECK_NEAR(a[0].x, 1.0 / 4, 1e-6);
    for (vec2 p : pulls(x, std::vector<float>(51, 0.0f), g)) CHECK(p == vec2(0));       // nothing weighs anything
}

// The work for one body must grow slowly: 16 times as many bodies, and not nearly 16 times the work.
TEST_CASE(gravity_tree_saves_work) {
    Random r;
    std::vector<vec3> x;
    std::vector<float> m;
    Gravity g;
    g.G = 1; g.soft = 0.05f;
    float share[2];
    int k = 0;
    for (int n : { 1000, 16000 }) {
        cloud(r, n, x, m);
        GravityTree<vec3> tree(x, m);
        long work = 0;
        for (int i = 0; i < n; i += n / 100) { int looked = 0; tree.pull(x[i], g, i, &looked); work += looked; }
        share[k++] = float(work) / 100;
    }
    std::printf("       boxes and bodies looked at for each one: %.0f of 1,000, and %.0f of 16,000\n", share[0], share[1]);
    CHECK(share[1] < 3 * share[0] && share[1] < 0.2f * 16000);
}
