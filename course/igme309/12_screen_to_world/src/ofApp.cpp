// Example 12 -- screen_to_world | Day 16 | Picking: run the projection chain backward.
#include "ofApp.h"

void ofApp::setup() {
    ofSetWindowTitle("12 screen_to_world");
    igme::background(30);
    cam.setDistance(600);
    cam.orbitDeg(0, -25, 600);          // start 25 degrees above the ground, so the grid is not seen edge-on
    for (int i = 0; i < 40; i++) pts.push_back({ ofRandom(-150, 150), ofRandom(-150, 150), ofRandom(-150, 150) });
}

void ofApp::draw() {
    ofEnableDepthTest();
    cam.begin();
    igme::grid(50, 8);
    for (size_t i = 0; i < pts.size(); i++) {
        igme::color((int)i == selected ? ofColor(255, 80, 80) : ofColor(120, 200, 255));
        igme::sphere(pts[i], (int)i == selected ? 10 : 6);
    }
    cam.end();
    ofDisableDepthTest();
    if (selected >= 0) {
        glm::vec3 s = cam.worldToScreen(pts[selected]);        // world -> pixels (+ a depth in 0..1)
        igme::color(255, 80, 80);
        igme::fill(false); igme::circle(s.x, s.y, 16); igme::fill(true);
        igme::text("world " + igme::fmt(pts[selected]) + "\nscreen (" + igme::fmt(s.x, 0) + ", " + igme::fmt(s.y, 0) + ")  depth " + igme::fmt(s.z, 3), s.x + 20, s.y);
    }
    igme::hud("click: pick the nearest point (12 px)   drag it: moves in the camera plane   drag empty space: orbit");
}

void ofApp::mousePressed(int x, int y, int button) {
    selected = -1;
    float best = 12;                                                // pick radius in pixels
    for (size_t i = 0; i < pts.size(); i++) {
        glm::vec3 s = cam.worldToScreen(pts[i]);
        float d = glm::distance(glm::vec2(s), glm::vec2(x, y));     // compare in SCREEN space: that is where the mouse lives
        if (d < best) { best = d; selected = (int)i; dragDepth = s.z; }
    }
    if (selected >= 0) { dragging = true; cam.disableMouseInput(); }   // the drag belongs to the point, not the camera
}

void ofApp::mouseDragged(int x, int y, int button) {
    if (dragging && selected >= 0)
        pts[selected] = cam.screenToWorld(glm::vec3(x, y, dragDepth));   // pixels + the old depth -> a new world point
}

void ofApp::mouseReleased(int x, int y, int button) {
    dragging = false;
    cam.enableMouseInput();
}
