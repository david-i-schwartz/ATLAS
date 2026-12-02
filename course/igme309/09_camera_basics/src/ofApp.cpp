// Example 09 -- camera_basics | Day 15 | A camera is a frame; the view matrix is that frame inverted.
#include "ofApp.h"

void ofApp::setup() {
    ofSetWindowTitle("09 camera_basics");
    igme::background(30);
    apply();
}

void ofApp::apply() {
    cam.setPosition(eye);                  // the camera's frame: where it is ...
    cam.lookAt(glm::vec3(0, 0, 0));        // ... and which way it faces (up = +y by default)
    cam.setFov(fov);                       // vertical field of view, degrees
    cam.setNearClip(nearZ);                // nothing closer than this is drawn
    cam.setFarClip(farZ);                  // nothing farther either
}

void ofApp::draw() {
    ofEnableDepthTest();
    cam.begin();                           // from here on, coordinates are world coordinates, y up
    igme::grid(50, 10);
    igme::axes(120);
    igme::color(255, 160, 60);  igme::box(glm::vec3(0, 40, 0), 80);
    igme::color(80, 200, 255);  igme::box(glm::vec3(200, 25, -150), 50);
    igme::color(180, 255, 120); igme::sphere(glm::vec3(-180, 30, 120), 30);
    cam.end();
    ofDisableDepthTest();

    glm::mat4 view = cam.getModelViewMatrix();                              // what OF uses
    glm::mat4 inv  = glm::inverse(cam.getGlobalTransformMatrix());          // the camera frame, inverted
    bool same = true;
    for (int c = 0; c < 4; c++) for (int r = 0; r < 4; r++) if (fabs(view[c][r] - inv[c][r]) > 1e-3f) same = false;

    igme::hud("WASD/QE: move eye   up/down: fov   [ ]: near clip   r: reset"
              "\neye " + igme::fmt(eye) + "   fov " + igme::fmt(fov, 0) + "   near " + igme::fmt(nearZ, 0) + "   far " + igme::fmt(farZ, 0)
              + "\nview matrix (OF):\n" + igme::fmt(view)
              + "inverse of the camera's own transform:\n" + igme::fmt(inv)
              + std::string("they match: ") + (same ? "yes" : "no"));
}

void ofApp::keyPressed(int key) {
    float s = 20;
    if (key == 'w') eye.z -= s;  if (key == 's') eye.z += s;
    if (key == 'a') eye.x -= s;  if (key == 'd') eye.x += s;
    if (key == 'q') eye.y -= s;  if (key == 'e') eye.y += s;
    if (key == OF_KEY_UP)   fov = std::min(fov + 5, 170.f);
    if (key == OF_KEY_DOWN) fov = std::max(fov - 5, 5.f);
    if (key == '[') nearZ = std::max(nearZ * 0.5f, 0.01f);
    if (key == ']') nearZ = std::min(nearZ * 2, 500.f);
    if (key == 'r') { eye = { 300, 200, 400 }; fov = 60; nearZ = 10; farZ = 2000; }
    apply();
}
