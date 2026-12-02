// Example 11 -- mvp_by_hand | Day 15 | Model, view, projection, perspective divide: the whole chain on the CPU.
#include "ofApp.h"

static const glm::vec3 CORNERS[8] = { {-50,-50,-50},{50,-50,-50},{50,50,-50},{-50,50,-50},
                                      {-50,-50, 50},{50,-50, 50},{50,50, 50},{-50,50, 50} };
static const int EDGES[12][2] = { {0,1},{1,2},{2,3},{3,0}, {4,5},{5,6},{6,7},{7,4}, {0,4},{1,5},{2,6},{3,7} };

void ofApp::setup() {
    ofSetWindowTitle("11 mvp_by_hand");
    igme::background(30);
}

void ofApp::draw() {
    float W = igme::width(), H = igme::height();
    // 1. MODEL: where the cube is in the world (spin it so the depth values move)
    glm::mat4 M = glm::rotate(glm::mat4(1), igme::now() * 0.5f, glm::vec3(0, 1, 0));
    // 2. VIEW: the world seen from the camera = the camera's frame, inverted (glm::lookAt builds the inverse directly)
    glm::mat4 V = glm::lookAt(eye, glm::vec3(0), glm::vec3(0, 1, 0));
    // 3. PROJECTION: the frustum (fov, aspect, near, far) squashed into the -1..1 cube
    glm::mat4 P = glm::perspective(glm::radians(fov), W / H, nearZ, farZ);

    glm::vec2 screen[8]; float depth[8];
    for (int i = 0; i < 8; i++) {
        glm::vec4 clip = P * V * M * glm::vec4(CORNERS[i], 1);   // right to left: model, then view, then projection
        glm::vec3 ndc  = glm::vec3(clip) / clip.w;               // the PERSPECTIVE DIVIDE: far things get smaller here
        screen[i] = { (ndc.x * 0.5f + 0.5f) * W, (1 - (ndc.y * 0.5f + 0.5f)) * H };  // NDC -1..1 -> pixels, y flipped
        depth[i]  = ndc.z;                                       // pseudodepth: -1 at near, +1 at far, NOT linear
    }
    igme::lineWidth(2);
    igme::color(255, 180, 0);
    for (auto& e : EDGES) igme::line(screen[e[0]], screen[e[1]]);
    for (int i = 0; i < 8; i++) igme::text(igme::fmt(depth[i], 3), screen[i].x + 4, screen[i].y - 4);

    if (overlay) {                       // the same cube through ofCamera: it must land on the same pixels
        cam.setPosition(eye); cam.lookAt(glm::vec3(0)); cam.setFov(fov); cam.setNearClip(nearZ); cam.setFarClip(farZ);
        cam.begin();
        igme::mult(M);
        igme::fill(false); igme::color(0, 255, 255); ofDrawBox(0, 0, 0, 100); igme::fill(true);
        cam.end();
    }
    igme::hud("orange: P*V*M and the divide, computed by hand   cyan: ofCamera   o: overlay   [ ]: near clip   up/down: fov"
              "\nnear " + igme::fmt(nearZ, 2) + "   fov " + igme::fmt(fov, 0)
              + "\nnumbers at the corners are NDC z: watch how little they differ when near is tiny (z-fighting)");
}

void ofApp::keyPressed(int key) {
    if (key == 'o') overlay = !overlay;
    if (key == '[') nearZ = std::max(nearZ * 0.5f, 0.01f);
    if (key == ']') nearZ = std::min(nearZ * 2, 500.f);
    if (key == OF_KEY_UP)   fov = std::min(fov + 5, 170.f);
    if (key == OF_KEY_DOWN) fov = std::max(fov - 5, 5.f);
}
