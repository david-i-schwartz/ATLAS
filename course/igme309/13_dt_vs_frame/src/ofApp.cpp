// Example 13 -- dt_vs_frame | Day 19 | Per-frame motion changes with the frame rate; per-second motion does not.
#include "ofApp.h"

void ofApp::setup() {
    ofSetWindowTitle("13 dt_vs_frame");
    igme::background(30);
    ofSetFrameRate(60);
    startTime = igme::now();
}

void ofApp::update() {
    xa += 2;                                 // the TA-guide bug: "rotate++"
    xb += 120 * igme::dt();                  // frame-rate independent
    if (xa > igme::width()) { xa -= igme::width(); lapsA++; }
    if (xb > igme::width()) { xb -= igme::width(); lapsB++; }
}

void ofApp::draw() {
    float elapsed = igme::now() - startTime;
    igme::color(255, 80, 80);  igme::circle(xa, 300, 30);  igme::text("A: x += 2 per frame", xa - 60, 250);
    igme::color(80, 200, 255); igme::circle(xb, 500, 30);  igme::text("B: x += 120 * dt", xb - 60, 450);
    igme::hud("1: 30 fps   2: 60 fps   0: unlimited   r: reset"
              "\ntarget " + igme::fmt((float)ofGetTargetFrameRate(), 0) + " fps   elapsed " + igme::fmt(elapsed, 1) + " s"
              "\nA covers " + igme::fmt(2 * ofGetFrameRate(), 0) + " px/s right now   laps " + igme::fmt(lapsA, 0)
              + "\nB covers 120 px/s always                laps " + igme::fmt(lapsB, 0));
}

void ofApp::keyPressed(int key) {
    if (key == '1') { ofSetVerticalSync(true);  ofSetFrameRate(30); }
    if (key == '2') { ofSetVerticalSync(true);  ofSetFrameRate(60); }
    if (key == '0') { ofSetVerticalSync(false); ofSetFrameRate(0);  }   // as fast as the machine can
    if (key == 'r') { xa = xb = 0; lapsA = lapsB = 0; startTime = igme::now(); }
}
