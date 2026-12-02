// Example 14 -- fixed_timestep | Day 20 | Physics at a fixed dt; rendering interpolates between states.
#include "ofApp.h"

void ofApp::setup() {
    ofSetWindowTitle("14 fixed_timestep");
    igme::background(30);
}

void ofApp::step(State& s, float h) {    // one physics step of exactly h seconds, always the same h
    s.vy += 900 * h;                     // gravity, px/s^2
    s.y  += s.vy * h;
    float floorY = igme::height() - 60;
    if (s.y > floorY) { s.y = floorY; s.vy = -s.vy * 0.85f; }
}

void ofApp::update() {
    float h = 1.f / hz;
    acc += igme::dt();                   // the frame hands its time to the accumulator ...
    stepsThisFrame = 0;
    while (acc >= h) {                   // ... which spends it in whole steps of h
        prev = cur;
        step(cur, h);
        acc -= h;
        stepsThisFrame++;
    }
}

void ofApp::draw() {
    float alpha = acc / (1.f / hz);      // how far we are between the last two states, 0..1
    float y = interp ? ofLerp(prev.y, cur.y, alpha) : cur.y;
    igme::color(60);         igme::rect(0, igme::height() - 60, igme::width(), 60);
    igme::color(120);        igme::circle(igme::center().x + 120, cur.y, 24);  igme::text("last physics state", igme::center().x + 160, cur.y);
    igme::color(255, 200, 0); igme::circle(igme::center().x, y, 24);           igme::text(interp ? "rendered (interpolated)" : "rendered (no interpolation)", igme::center().x + 40, y - 30);
    igme::hud("+/-: physics rate " + igme::fmt(hz, 0) + " Hz   i: interpolation " + std::string(interp ? "on" : "off")
              + "\nsteps this frame " + ofToString(stepsThisFrame) + "   accumulator " + igme::fmt(acc * 1000, 1) + " ms   alpha " + igme::fmt(alpha));
}

void ofApp::keyPressed(int key) {
    if (key == '+' || key == '=') hz = std::min(hz * 2, 240.f);
    if (key == '-')               hz = std::max(hz / 2, 5.f);
    if (key == 'i') interp = !interp;
}
