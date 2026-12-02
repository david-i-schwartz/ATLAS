// Example 00 -- app_skeleton | Day 1 | The three files of an OF app, the loop, and dt.
#include "ofApp.h"

void ofApp::setup() {                       // runs once, before the first frame
    ofSetWindowTitle("00 app_skeleton");
    ofSetFrameRate(60);                     // a speed limit, not a promise
    igme::background(30);
}

void ofApp::update() {                      // runs every frame, BEFORE draw(): change state here
    x += speed * igme::dt();                // dt = seconds since the last frame
    if (x > igme::width()) x = 0;
    frames++;
}

void ofApp::draw() {                        // runs every frame, AFTER update(): draw state here
    igme::color(255, 200, 0);
    igme::circle(x, igme::center().y, 30);
    igme::hud("x = " + igme::fmt(x) + "   frames = " + ofToString(frames)
              + "\nspace: pause   r: reset   f: toggle 60/30 fps");
}

void ofApp::keyPressed(int key) {           // an event: called once per key press
    if (key == ' ') speed = (speed == 0) ? 120 : 0;
    if (key == 'r') x = 0;
    if (key == 'f') ofSetFrameRate(ofGetTargetFrameRate() == 60 ? 30 : 60);
}
