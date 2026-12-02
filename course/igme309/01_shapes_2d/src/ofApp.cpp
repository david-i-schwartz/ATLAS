// Example 01 -- shapes_2d | Day 3 | Primitives, fill vs outline, line width, RGB and HSB color.
#include "ofApp.h"

void ofApp::setup() {
    ofSetWindowTitle("01 shapes_2d");
    igme::background(30);
    ofSetCircleResolution(64);             // circles are polygons; this is how many sides
}

void ofApp::draw() {
    igme::fill(filled);
    igme::lineWidth(strokeWidth);

    igme::color(igme::hsb(hue, 200, 255));          // HSB: pick a hue, keep it bright
    igme::circle(200, 200, 80);

    igme::color(255, 80, 80);                       // RGB: 0..255 each
    igme::rect(350, 120, 160, 160);

    igme::color(80, 200, 255);
    igme::triangle({600, 280}, {700, 120}, {800, 280});

    igme::color(200, 255, 120);
    ofDrawEllipse(300, 500, 240, 120);              // width and height, not radius

    igme::color(255);
    for (int i = 0; i < 10; i++)                    // ten lines from one loop
        igme::line(glm::vec2(560.f, 420.f + i * 20.f), glm::vec2(860.f, 420.f + i * 20.f));

    for (int i = 0; i < 12; i++) {                  // a ring: the unit circle (day 10 names it)
        float a = i * TWO_PI / 12;
        igme::color(igme::hsb(i * 255.f / 12));
        igme::circle(glm::vec2(850, 600) + 100.f * glm::vec2(cos(a), sin(a)), 14);
    }

    igme::hud("f: fill/outline   up/down: line width " + igme::fmt(strokeWidth, 0)
              + "   left/right: hue " + igme::fmt(hue, 0));
}

void ofApp::keyPressed(int key) {
    if (key == 'f') filled = !filled;
    if (key == OF_KEY_UP)    strokeWidth = std::min(strokeWidth + 1, 12.f);
    if (key == OF_KEY_DOWN)  strokeWidth = std::max(strokeWidth - 1, 1.f);
    if (key == OF_KEY_RIGHT) hue = fmod(hue + 8, 256.f);
    if (key == OF_KEY_LEFT)  hue = fmod(hue + 248, 256.f);
}
