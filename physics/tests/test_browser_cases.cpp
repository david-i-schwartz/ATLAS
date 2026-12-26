// Runs the cases in tests/cases/, whose answers came from Game Physics Tutorial's own JavaScript.
// So the browser scenes and this library are held to the same numbers.
#include "atlas/physics/bounce2d.h"
#include "atlas/physics/steps.h"
#include "atlas/test.h"
#include <fstream>
#include <sstream>
using namespace atlas::physics;
using glm::vec2;

namespace {
// Each line that does not start with # is one case: numbers with spaces between them.
std::vector<std::vector<float>> load(const std::string& name) {
    std::ifstream in(std::string(ATLAS_CASES) + name);
    std::vector<std::vector<float>> all;
    for (std::string line; std::getline(in, line);) {
        if (line.empty() || line[0] == '#') continue;
        std::istringstream s(line);
        std::vector<float> row;
        for (float x; s >> x;) row.push_back(x);
        all.push_back(row);
    }
    return all;
}
// want: touches (0 or 1), n.x, n.y, depth
void compare(const std::optional<Hit>& got, const float* want) {
    CHECK(bool(got) == (want[0] == 1.0f));
    if (!got || want[0] != 1.0f) return;
    CHECK_NEAR(got->n.x, want[1], 1e-3);
    CHECK_NEAR(got->n.y, want[2], 1e-3);
    CHECK_NEAR(got->depth, want[3], 1e-4);
}
} // namespace

TEST_CASE(browser_overlap_cases) {
    auto circles = load("circle-circle.txt"), mixed = load("circle-box.txt"), boxes = load("box-box.txt");
    CHECK(circles.size() == 100 && mixed.size() == 100 && boxes.size() == 200);
    for (auto& c : circles) compare(overlap(Circle{ { c[0], c[1] }, c[2] }, Circle{ { c[3], c[4] }, c[5] }), &c[6]);
    for (auto& c : mixed) compare(overlap(Circle{ { c[0], c[1] }, c[2] }, Box{ { c[3], c[4] }, { c[5], c[6] } }), &c[7]);
    for (auto& c : boxes)
        compare(overlap(Box{ { c[0], c[1] }, { c[2], c[3] }, c[4] }, Box{ { c[5], c[6] }, { c[7], c[8] }, c[9] }), &c[10]);
}

TEST_CASE(browser_step_cases) {
    auto rows = load("steps.txt");
    CHECK(rows.size() == 36);
    for (auto& c : rows) {
        int system = int(c[0]), rule = int(c[1]), count = int(c[3]);
        float dt = 1.0f / c[2], GM = c[8];
        auto accel = [&](vec2 p) {
            if (system == 0) return p * -16.0f;                    // a block on a spring
            if (system == 1) return vec2(0.0f, -9.81f);            // a thrown ball
            float d = glm::length(p);
            return p * (-GM / (d * d * d));                        // a ship around a planet
        };
        vec2 x(c[4], c[5]), v(c[6], c[7]);
        for (int i = 0; i < count; ++i) {
            if (rule == 0) stepEuler(x, v, dt, accel);
            if (rule == 1) stepSemiImplicitEuler(x, v, dt, accel);
            if (rule == 2) stepVerlet(x, v, dt, accel);
            if (rule == 3) stepRK4(x, v, dt, accel);
        }
        float size = std::max(1.0f, std::max(std::abs(c[9]), std::abs(c[10])));
        CHECK_NEAR(x.x, c[9], 1e-3 * size);
        CHECK_NEAR(x.y, c[10], 1e-3 * size);
    }
}
