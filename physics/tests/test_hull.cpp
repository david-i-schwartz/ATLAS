#include "atlas/physics/hull.h"
#include "atlas/test.h"
#include "shapes3d.h"
#include <set>

namespace {
// The three things that make a hull right: it is closed, no point sticks out, and every corner is one of the points.
void checkHull(const std::vector<vec3>& pts, const Hull& h, float slack) {
    CHECK(h.faces.size() == 2 * h.pts.size() - 4);                      // Euler's rule for a closed skin of triangles
    std::set<std::array<int, 2>> edges;
    for (auto f : h.faces) for (int k = 0; k < 3; ++k) CHECK(edges.insert({ f[k], f[(k + 1) % 3] }).second);
    for (auto e : edges) CHECK(edges.count({ e[1], e[0] }) == 1);       // each edge has a face on both sides
    float worst = 0;
    for (auto f : h.faces) {
        glm::dvec3 a(h.pts[f[0]]), n = glm::cross(glm::dvec3(h.pts[f[1]]) - a, glm::dvec3(h.pts[f[2]]) - a);
        if (glm::length(n) < 1e-9) continue;
        n = glm::normalize(n);
        for (vec3 p : pts) worst = std::max(worst, float(glm::dot(glm::dvec3(p) - a, n)));
    }
    CHECK(worst < slack);
    for (vec3 p : h.pts) CHECK(std::find(pts.begin(), pts.end(), p) != pts.end());
}
float volume(const Hull& h) {
    float v = 0;
    for (auto f : h.faces) v += glm::dot(h.pts[f[0]], glm::cross(h.pts[f[1]], h.pts[f[2]])) / 6;
    return v;
}
} // namespace

TEST_CASE(hull_2d) {
    Random r;
    for (int trial = 0; trial < 300; ++trial) {
        std::vector<vec2> pts;
        for (int i = 0; i < 3 + trial % 40; ++i) pts.push_back(trial % 3 ? anywhere<vec2>(r, 2) : glm::round(anywhere<vec2>(r, 2)));
        Polygon h = hull(pts);
        if (h.pts.size() < 3) continue;                                 // all in one line
        for (std::size_t k = 0; k < h.pts.size(); ++k) {
            vec2 a = h.pts[k], e = h.pts[(k + 1) % h.pts.size()] - a, after = h.pts[(k + 2) % h.pts.size()] - a;
            CHECK(e.x * after.y - e.y * after.x > 0);                   // it always turns left
            for (vec2 p : pts) CHECK(e.x * (p - a).y - e.y * (p - a).x > -1e-5f);        // and every point is inside
        }
    }
    CHECK(hull(std::vector<vec2>{ { 0, 0 }, { 1, 1 }, { 2, 2 }, { 3, 3 } }).pts.size() == 2);
    CHECK(hull(std::vector<vec2>{ { 1, 1 }, { 1, 1 } }).pts.size() == 1);
}

TEST_CASE(hull_3d) {
    Random r;
    for (int trial = 0; trial < 120; ++trial) {
        std::vector<vec3> pts;
        vec3 squash(1, trial % 5 == 1 ? 0.001f : 1, 1), c = trial % 7 == 2 ? vec3(100, -50, 20) : vec3(0);
        for (int i = 0; i < 5 + trial; ++i) {
            vec3 p = anywhere<vec3>(r, 1);
            if (trial % 5 == 2) p = glm::normalize(p);                  // all of them are corners
            if (trial % 5 == 3) p = glm::round(p * 2.0f) * 0.5f;        // a grid: many in one plane, and some twice
            pts.push_back(c + p * squash);
        }
        checkHull(pts, hull(pts), trial % 7 == 2 ? 1e-4f : 3e-5f);
    }
}

TEST_CASE(hull_3d_known_shapes) {
    std::vector<vec3> grid;                                             // a cube of 7 by 7 by 7 points, and turned
    glm::quat q = glm::angleAxis(0.7f, glm::normalize(vec3(1, 2, 3)));
    for (int i = 0; i < 343; ++i) grid.push_back(vec3(i % 7, i / 7 % 7, i / 49) / 6.0f);
    Hull cube = hull(grid);
    checkHull(grid, cube, 1e-6f);
    CHECK(cube.pts.size() == 8 && cube.faces.size() == 12);
    CHECK_NEAR(volume(cube), 1, 1e-5);
    for (vec3& p : grid) p = q * p;
    cube = hull(grid);
    checkHull(grid, cube, 1e-5f);
    CHECK_NEAR(volume(cube), 1, 1e-4);

    std::vector<vec3> ball;
    for (int i = 0; i < 1000; ++i) {                                    // evenly over a sphere
        float z = 1 - 2 * (float(i) + 0.5f) / 1000, a = 2.3999632f * float(i), s = std::sqrt(1 - z * z);
        ball.push_back({ s * std::cos(a), s * std::sin(a), z });
    }
    Hull round = hull(ball);
    checkHull(ball, round, 1e-5f);
    CHECK(round.pts.size() == 1000);
    CHECK_NEAR(volume(round), 4.18879, 0.05);

    std::vector<vec3> flat{ { 0, 0, 1 }, { 1, 0, 1 }, { 0, 1, 1 }, { 1, 1, 1 }, { 0.5f, 0.5f, 1 } };
    CHECK(hull(flat).faces.empty() && hull(flat).pts == flat);
    CHECK(hull(std::vector<vec3>(9, vec3(2))).faces.empty() && hull(std::vector<vec3>()).pts.empty());
}
