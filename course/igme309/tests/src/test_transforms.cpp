#include "test.h"
#include "transform2d.h"

TEST_CASE(vector_form_equals_matrix_form) {
    for (int i = 0; i < 200; i++) {
        glm::vec2 t(ofRandom(-300, 300), ofRandom(-300, 300)), s(ofRandom(0.2f, 3), ofRandom(0.2f, 3)), p(ofRandom(-100, 100), ofRandom(-100, 100));
        float deg = ofRandom(-360, 360);
        CHECK(igme::nearly(igme::trsVector(p, t, deg, s), igme::applyPoint(igme::trsMatrix(t, deg, s), p), 1e-2f));
    }
}
TEST_CASE(translation_lives_in_the_last_column_and_ignores_vectors) {
    glm::mat3 T = igme::T2({ 7, -3 });
    CHECK(igme::nearly(igme::applyPoint(T, { 1, 1 }), { 8, -2 }));
    CHECK(igme::nearly(igme::applyVector(T, { 1, 1 }), { 1, 1 }));      // w = 0: a direction does not translate
}
TEST_CASE(rotations_compose_by_adding_angles_and_scales_by_multiplying) {
    CHECK(igme::nearly(igme::R2(30) * igme::R2(45), igme::R2(75)));
    CHECK(igme::nearly(igme::S2({ 2, 3 }) * igme::S2({ 4, 0.5f }), igme::S2({ 8, 1.5f })));
    CHECK(igme::nearly(igme::T2({ 1, 2 }) * igme::T2({ 3, 4 }), igme::T2({ 4, 6 })));
}
TEST_CASE(order_matters_once_mixed) {
    glm::mat3 a = igme::T2({ 100, 0 }) * igme::R2(90), b = igme::R2(90) * igme::T2({ 100, 0 });
    CHECK(!igme::nearly(a, b));
    CHECK(igme::nearly(igme::applyPoint(a, { 0, 0 }), { 100, 0 }));     // T*R: rotate first (about the origin), then move
    CHECK(igme::nearly(igme::applyPoint(b, { 0, 0 }), { 0, 100 }));     // R*T: move first, then the moved point rotates
}
TEST_CASE(decompose_round_trips) {
    for (int i = 0; i < 100; i++) {
        glm::vec2 t(ofRandom(-300, 300), ofRandom(-300, 300)), s(ofRandom(0.2f, 3), ofRandom(0.2f, 3));
        float deg = ofRandom(-179, 179);
        glm::mat3 M = igme::trsMatrix(t, deg, s);
        igme::TRS d = igme::decompose(M);
        CHECK(igme::nearly(d.t, t)); CHECK_NEAR(d.deg, deg, 0.01f); CHECK(igme::nearly(d.s, s, 1e-3f));
        CHECK(igme::nearly(igme::trsMatrix(d.t, d.deg, d.s), M));
    }
}
TEST_CASE(adding_matrices_is_not_composing) {
    glm::mat3 sum = igme::T2({ 1, 2 }) + igme::T2({ 1, 2 });
    CHECK_NEAR(sum[0][0], 2, 1e-6);                                       // the diagonal doubled: no longer a rigid transform
    CHECK(!igme::nearly(sum, igme::T2({ 2, 4 })));
}
TEST_CASE(octave_text_is_row_major) {
    glm::mat3 M(1); M[2][0] = 5;                                          // column 2, row 0: translation x
    std::string s = igme::octave(M, "M");
    CHECK(s == "M = [1.0000 0.0000 5.0000; 0.0000 1.0000 0.0000; 0.0000 0.0000 1.0000];");
}
TEST_CASE(mat4_trs_and_inverse) {
    glm::mat4 M = glm::translate(glm::mat4(1), { 3, 4, 5 }) * glm::rotate(glm::mat4(1), glm::radians(30.f), { 0, 0, 1 }) * glm::scale(glm::mat4(1), { 2, 2, 2 });
    glm::vec4 p = M * glm::vec4(1, 0, 0, 1);
    CHECK_NEAR(p.x, 3 + 2 * cos(glm::radians(30.f)), 1e-4); CHECK_NEAR(p.y, 4 + 2 * sin(glm::radians(30.f)), 1e-4); CHECK_NEAR(p.z, 5, 1e-4);
    CHECK(igme::nearly(M * glm::inverse(M), glm::mat4(1), 1e-4f));
}
TEST_CASE(camera_view_is_inverse_of_its_frame) {
    ofCamera cam; cam.setPosition(300, 200, 400); cam.lookAt(glm::vec3(0));
    CHECK(igme::nearly(cam.getModelViewMatrix(), glm::inverse(cam.getGlobalTransformMatrix()), 1e-3f));
    glm::vec3 w(10, 20, 30);
    ofRectangle view(0, 0, 1024, 768);                                     // these tests have no window, so say how big the picture is
    cam.setNearClip(10); cam.setFarClip(2000);                             // the clips every example uses
    float errNear10 = glm::distance(cam.screenToWorld(cam.worldToScreen(w, view), view), w);
    CHECK(errNear10 < 0.02f);                                             // picking is the projection run backward
    cam.setNearClip(0.1f);                                                 // the pseudodepth lesson (example 11): a tiny near clip
    float errNear01 = glm::distance(cam.screenToWorld(cam.worldToScreen(w, view), view), w);
    CHECK(errNear01 > errNear10);                                          // squeezes depth toward 1.0 and the round trip loses precision
    CHECK(errNear01 < 1.0f);                                               // (0.08 to 0.12 units in float, depending on FMA)
}
