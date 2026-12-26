// Example 21 -- collision_response | Day 31 | Momentum, impulse, restitution: circles that bounce correctly.
#include "ofApp.h"

void ofApp::setup() {
    ofSetWindowTitle("21 collision_response");
    igme::background(30);
    reset();
}

void ofApp::reset() {
    balls.clear(); collisions = 0;
    for (int i = 0; i < 14; i++) {
        Ball b;
        b.r = ofRandom(14, 40);
        b.m = b.r * b.r;                                        // mass grows with area, so big balls push small ones
        b.p = { ofRandom(60, igme::width() - 60), ofRandom(60, igme::height() - 60) };
        b.v = { ofRandom(-220, 220), ofRandom(-220, 220) };
        b.c = igme::hsb(ofRandom(255), 180, 255);
        balls.push_back(b);
    }
}

glm::vec2 ofApp::momentum() { glm::vec2 s(0); for (auto& b : balls) s += b.m * b.v; return s; }
float ofApp::kinetic()      { float s = 0;    for (auto& b : balls) s += 0.5f * b.m * glm::dot(b.v, b.v); return s; }

void ofApp::update() {
    if (paused) return;
    float h = igme::dt();
    for (auto& b : balls) {
        b.p += b.v * h;                                                     // no forces: constant velocity between hits
        if (b.p.x < b.r)                 { b.p.x = b.r;                 b.v.x = -b.v.x; }   // walls: the box is not part of
        if (b.p.x > igme::width() - b.r) { b.p.x = igme::width() - b.r; b.v.x = -b.v.x; }   // the system, so momentum changes here
        if (b.p.y < b.r)                 { b.p.y = b.r;                 b.v.y = -b.v.y; }
        if (b.p.y > igme::height() - b.r){ b.p.y = igme::height() - b.r;b.v.y = -b.v.y; }
    }
    for (size_t i = 0; i < balls.size(); i++)
        for (size_t j = i + 1; j < balls.size(); j++) {
            Ball& a = balls[i]; Ball& b = balls[j];
            glm::vec2 d = b.p - a.p;
            float dist = glm::length(d);
            if (dist >= a.r + b.r) continue;                                // detection: circles overlap
            glm::vec2 n = dist > 1e-4f ? d / dist : glm::vec2(1, 0);        // the collision normal (same center: any direction will do)
            float vn = glm::dot(b.v - a.v, n);                              // closing speed along the normal
            if (vn > 0) continue;                                           // already separating: leave it alone
            pBefore = momentum();
            float jImp = -(1 + restitution) * vn / (1 / a.m + 1 / b.m);     // the impulse (scalar), from conservation of momentum
            a.v -= jImp / a.m * n;                                          // equal and opposite, scaled by inverse mass
            b.v += jImp / b.m * n;
            float overlap = a.r + b.r - dist;                               // push apart so they do not stick
            a.p -= n * (overlap * b.m / (a.m + b.m));
            b.p += n * (overlap * a.m / (a.m + b.m));
            pAfter = momentum();
            collisions++;
        }
}

void ofApp::draw() {
    for (auto& b : balls) {
        igme::color(b.c); igme::circle(b.p, b.r);
        igme::color(0, 0, 0, 120); igme::line(b.p, b.p + b.v * 0.15f);      // velocity, scaled down
    }
    glm::vec2 P = momentum();
    igme::hud("e: restitution " + igme::fmt(restitution, 2) + "   space: pause   r: reset   collisions " + ofToString(collisions)
              + "\ntotal momentum " + igme::fmt(P) + "   |P| " + igme::fmt(glm::length(P), 0) + "   kinetic energy " + igme::fmt(kinetic(), 0)
              + "\nlast ball-ball hit: |P| before " + igme::fmt(glm::length(pBefore), 0) + "   after " + igme::fmt(glm::length(pAfter), 0)
              + "   (equal: momentum is conserved whatever e is; energy is only conserved at e = 1)");
}

void ofApp::keyPressed(int key) {
    if (key == 'e') restitution = (restitution == 1.0f) ? 0.5f : 1.0f;
    if (key == ' ') paused = !paused;
    if (key == 'r') reset();
}
