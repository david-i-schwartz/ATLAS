// Example 15 -- parametric_motion | Day 19 | x(t), y(t): circle, sine, Lissajous, spiral, and the wheel of doom.
#include "ofApp.h"

void ofApp::setup() {
    ofSetWindowTitle("15 parametric_motion");
    igme::background(30);
}

glm::vec2 ofApp::position(float t) {
    glm::vec2 c = igme::center();
    switch (mode) {
    case 1: return c + 200.f * glm::vec2(cos(t), sin(t));                             // circle, 1 rad/s
    case 2: return { fmod(t * 120, igme::width()), c.y + 120 * sin(t * 3) };          // sine wave scrolling right
    case 3: return c + glm::vec2(260 * sin(3 * t), 180 * sin(2 * t));                 // Lissajous 3:2
    case 4: { float r = fmod(t * 25, 300.f); return c + r * glm::vec2(cos(t * 3), sin(t * 3)); }   // spiral
    }
    return c;
}

void ofApp::draw() {
    float t = igme::now();
    if (mode <= 4) {
        glm::vec2 p = position(t);
        trail.push_back(p);
        if (trail.size() > 300) trail.pop_front();           // a deque: cheap to drop from the front
        igme::color(90);
        for (size_t i = 1; i < trail.size(); i++) igme::line(trail[i - 1], trail[i]);
        igme::color(255, 200, 0);
        igme::circle(p, 14);
    } else {                                                  // 5: the spinning wheel of doom
        const int n = 8;
        for (int i = 0; i < n; i++) {
            float phase = i * TWO_PI / n;                     // each dot is the same function, shifted in time
            float a = t * 2 + phase;
            float pulse = 0.5f + 0.5f * sin(a);               // 0..1, chases around the ring
            glm::vec2 p = igme::center() + 120.f * glm::vec2(cos(phase), sin(phase));
            igme::color(255, 255, 255, 60 + 195 * pulse);
            igme::circle(p, 8 + 12 * pulse);
        }
    }
    igme::hud("1: circle   2: sine   3: Lissajous   4: spiral   5: wheel of doom\nt = " + igme::fmt(t, 2) + " s   (position is computed from t; nothing is accumulated)");
}

void ofApp::keyPressed(int key) {
    if (key >= '1' && key <= '5') { mode = key - '0'; trail.clear(); }
}
