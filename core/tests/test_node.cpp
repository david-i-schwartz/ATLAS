// Tests for the parts of the core that are plain math: scene nodes and number formatting.
// Expected values are worked by hand from the definitions in the comments.
#include "atlas/core.h"
#include "atlas/test.h"

TEST_CASE(node_default_is_identity) {
    atlas::Node n;
    glm::mat4 m = n.worldMatrix();
    for (int c = 0; c < 4; c++) for (int r = 0; r < 4; r++) CHECK_NEAR(m[c][r], c == r ? 1 : 0, 1e-6);
}

TEST_CASE(node_local_is_translate_rotate_scale) {
    // Scale by 2, turn 90 degrees about z, move to (10, 0, 0). The local point (1, 0, 0) becomes
    // (2, 0, 0), then (0, 2, 0), then (10, 2, 0).
    atlas::Node n;
    n.position = glm::vec3(10, 0, 0);
    n.scale = glm::vec3(2);
    n.rotateDeg(90, glm::vec3(0, 0, 1));
    glm::vec4 p = n.localMatrix() * glm::vec4(1, 0, 0, 1);
    CHECK_NEAR(p.x, 10, 1e-4); CHECK_NEAR(p.y, 2, 1e-4); CHECK_NEAR(p.z, 0, 1e-4);
}

TEST_CASE(node_child_follows_parent) {
    // The child sits 5 along the parent's x axis. Turn the parent 90 degrees about y and its x axis
    // points down world -z, so the child is at parent + (0, 0, -5).
    atlas::Node parent, child;
    parent.position = glm::vec3(100, 0, 0);
    parent.rotateDeg(90, glm::vec3(0, 1, 0));
    child.parent = &parent;
    child.position = glm::vec3(5, 0, 0);
    glm::vec3 w = child.worldPosition();
    CHECK_NEAR(w.x, 100, 1e-4); CHECK_NEAR(w.y, 0, 1e-4); CHECK_NEAR(w.z, -5, 1e-4);
    parent.position = glm::vec3(0, 7, 0);            // move the parent: the child moves with it
    w = child.worldPosition();
    CHECK_NEAR(w.x, 0, 1e-4); CHECK_NEAR(w.y, 7, 1e-4); CHECK_NEAR(w.z, -5, 1e-4);
}

TEST_CASE(node_grandchild_chains_three_levels) {
    atlas::Node a, b, c;
    a.position = glm::vec3(1, 0, 0); b.position = glm::vec3(0, 2, 0); c.position = glm::vec3(0, 0, 3);
    b.parent = &a; c.parent = &b;
    glm::vec3 w = c.worldPosition();
    CHECK_NEAR(w.x, 1, 1e-6); CHECK_NEAR(w.y, 2, 1e-6); CHECK_NEAR(w.z, 3, 1e-6);
}

TEST_CASE(node_rotations_accumulate_and_stay_unit_length) {
    atlas::Node n;
    for (int i = 0; i < 360; i++) n.rotateDeg(1, glm::vec3(0, 1, 0));     // a full turn in 360 steps
    glm::quat q = n.orientation;
    CHECK_NEAR(q.w * q.w + q.x * q.x + q.y * q.y + q.z * q.z, 1, 1e-4);
    glm::vec4 p = n.localMatrix() * glm::vec4(1, 0, 0, 1);
    CHECK_NEAR(p.x, 1, 1e-2); CHECK_NEAR(p.z, 0, 1e-2);
}

TEST_CASE(fmt_numbers_and_vectors) {
    CHECK(atlas::fmt(3.14159f) == "3.14");
    CHECK(atlas::fmt(2.0f, 0) == "2");
    CHECK(atlas::fmt(glm::vec2(1, 2.5f)) == "(1.0, 2.5)");
    CHECK(atlas::fmt(glm::vec3(-1, 0, 10)) == "(-1.0, 0.0, 10.0)");
}

TEST_CASE(fmt_matrix_prints_rows_not_columns) {
    glm::mat4 m(1.0f);
    m[3] = glm::vec4(7, 8, 9, 1);                    // the translation column
    std::string s = atlas::fmt(m);
    CHECK(s.rfind("1.00  0.00  0.00  7.00\n", 0) == 0);          // so 7 ends the first printed row
    CHECK(s.find("0.00  0.00  1.00  9.00\n") != std::string::npos);
}

TEST_CASE(special_keys_do_not_collide_with_characters) {
    CHECK(atlas::KeyBackspace > 0xFFFF);
    CHECK(atlas::KeyShift > atlas::KeyBackspace);
}

int main() { return atlas::test::run(); }
