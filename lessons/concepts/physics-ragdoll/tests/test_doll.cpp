#include "../src/doll.h"
#include "atlas/test.h"

namespace {
const float STEP = 1.0f / 240;
// How far past its limit is the worst joint, in radians?
float past(const Doll& d) {
    float worst = 0.0f;
    for (const auto& j : d.world.joints) {
        glm::quat A = d.world.solids[j.a].q, B = d.world.solids[j.b].q;
        glm::vec3 a = A * j.axisA, b = B * j.axisB, side = A * j.sideA, sideB = B * j.sideB;
        float angle;
        if (j.kind == atlas::physics::Joint3::Ball) {
            worst = std::max(worst, std::atan2(glm::length(glm::cross(a, b)), glm::dot(a, b)) - j.bend);
            angle = atlas::physics::detail::twistOf(a, b, side, sideB).angle;
        } else angle = std::atan2(glm::dot(glm::cross(side, sideB), a), glm::dot(side, sideB));
        worst = std::max(worst, std::max(j.least - angle, angle - j.most));
    }
    return worst;
}
} // namespace

TEST_CASE(it_falls_down_the_stairs_in_one_piece) {
    Doll d;
    d.start();
    CHECK(d.gap() < 1e-5f && past(d) < 1e-3f);
    float gap = 0, over = 0, start = d.part(Doll::Hips).x.y;
    for (int i = 0; i < 240 * 8; ++i) {
        d.step(STEP);
        gap = std::max(gap, d.gap());
        over = std::max(over, past(d));
        for (int k = 0; k < Doll::Parts; ++k) CHECK(bounds(d.part(k)).lo.y > -0.05f);
    }
    CHECK(gap < 0.01f);
    CHECK(over < 0.1f);
    CHECK(d.part(Doll::Hips).x.y < start - 2.0f);
}

TEST_CASE(elbows_bend_forward_and_knees_bend_back) {
    Doll d;
    d.start();
    d.world.gravity = glm::vec3(0);
    // Bend each hinge to 1 radian, and see where the hand and the foot end up.
    for (int k : { int(Doll::ForearmL), int(Doll::ForearmR), int(Doll::ShinL), int(Doll::ShinR) })
        for (const auto& j : d.world.joints) if (j.b == d.firstPart + k) {
            const auto& a = d.world.solids[j.a];
            glm::vec3 out = d.part(k).x - (a.x + a.q * j.atA), turned = glm::angleAxis(1.0f, a.q * j.axisA) * out;
            CHECK((turned.z > 0) == (k == Doll::ForearmL || k == Doll::ForearmR));
        }
}
