// Example 10 -- easycam_orbit | Day 15 | ofEasyCam orbits a target; fly mode moves the frame itself.
#include "ofApp.h"

void ofApp::setup() {
    ofSetWindowTitle("10 easycam_orbit");
    igme::background(30);
    cam.setDistance(500);              // orbit radius about the target (the origin by default)
    cam.orbitDeg(0, -25, 500);          // start 25 degrees above the ground, so the grid is not seen edge-on
}

void ofApp::update() {
    if (!fly) return;
    float s = 250 * igme::dt();
    if (keys.count('w')) cam.dolly(-s);   // forward along the camera's own -z
    if (keys.count('s')) cam.dolly( s);
    if (keys.count('a')) cam.truck(-s);   // sideways along its x
    if (keys.count('d')) cam.truck( s);
    if (keys.count('q')) cam.boom(-s);    // up and down along its y
    if (keys.count('e')) cam.boom( s);
}

void ofApp::draw() {
    ofEnableDepthTest();
    cam.begin();
    igme::grid(50, 12);
    for (int i = 0; i < 12; i++) {        // a ring of boxes to orbit around
        float a = i * TWO_PI / 12;
        igme::color(igme::hsb(i * 255.f / 12));
        igme::box(glm::vec3(220 * cos(a), 20, 220 * sin(a)), 40);
    }
    igme::color(255, 200, 60);
    igme::sphere(glm::vec3(0, 40, 0), 30);
    cam.end();
    ofDisableDepthTest();
    igme::hud(std::string("f: ") + (fly ? "FLY mode: WASD/QE move, drag looks around" : "ORBIT mode: drag orbits, scroll or right-drag zooms, middle-drag pans")
              + "\ncamera position " + igme::fmt(cam.getPosition()) + "   distance to target " + igme::fmt(cam.getDistance(), 0));
}

void ofApp::keyPressed(int key) {
    keys.insert(key);
    if (key == 'f') {
        fly = !fly;
        if (fly) cam.disableMouseInput(); else cam.enableMouseInput();
    }
}

void ofApp::keyReleased(int key) { keys.erase(key); }

void ofApp::mousePressed(int x, int y, int button) { lastMouse = glm::vec2(x, y); }   // so a new drag does not start with a jump

void ofApp::mouseDragged(int x, int y, int button) {
    glm::vec2 m(x, y);
    if (fly) {
        glm::vec2 d = m - lastMouse;
        cam.panDeg(-d.x * 0.3f);          // yaw: rotate about the camera's own y
        cam.tiltDeg(-d.y * 0.3f);         // pitch: about its x
    }
    lastMouse = m;
}
