// Example 23 -- broadphase | Days 37-39 | n^2 vs grid vs quadtree (igme/quadtree.h), with the counter on screen.
#include "ofApp.h"

void ofApp::setup() { ofSetWindowTitle("23 broadphase"); igme::background(30); reset(600); }

void ofApp::reset(int n) {
    objs.clear(); vel.clear(); pairs.clear();      // pairs index into objs: never keep them across a resize
    for (int i = 0; i < n; i++) {
        igme::Circle o; o.r = ofRandom(4, 10);
        o.p = { ofRandom(o.r, igme::width() - o.r), ofRandom(o.r, igme::height() - o.r) };
        objs.push_back(o); vel.push_back({ ofRandom(-60, 60), ofRandom(-60, 60) });
    }
}

void ofApp::update() {
    float h = igme::dt();
    for (size_t i = 0; i < objs.size(); i++) {
        objs[i].p += vel[i] * h;
        if (objs[i].p.x < objs[i].r || objs[i].p.x > igme::width() - objs[i].r)  vel[i].x = -vel[i].x;
        if (objs[i].p.y < objs[i].r || objs[i].p.y > igme::height() - objs[i].r) vel[i].y = -vel[i].y;
    }
    float t0 = ofGetElapsedTimef();
    if (method == 0)      igme::bruteForcePairs(objs, pairs, &tests);
    else if (method == 1) igme::gridPairs(objs, cell, pairs, &tests);
    else                  igme::quadtreePairs(objs, ofRectangle(0, 0, igme::width(), igme::height()), capacity, pairs, &tests, &tree);
    lastMs = 0.9f * lastMs + 0.1f * (ofGetElapsedTimef() - t0) * 1000;
}

void ofApp::draw() {
    igme::color(60);
    if (method == 1) { for (float x = 0; x < igme::width(); x += cell) igme::line(glm::vec2(x, 0.f), glm::vec2(x, igme::height())); for (float y = 0; y < igme::height(); y += cell) igme::line(glm::vec2(0.f, y), glm::vec2(igme::width(), y)); }
    if (method == 2 && tree) { igme::fill(false); tree->visit([](const ofRectangle& r) { ofDrawRectangle(r); }); igme::fill(true); }
    std::vector<char> hit(objs.size(), 0);
    for (auto& p : pairs) hit[p.first] = hit[p.second] = 1;
    for (size_t i = 0; i < objs.size(); i++) { igme::color(hit[i] ? ofColor(255, 80, 80) : ofColor(120, 200, 255)); igme::circle(objs[i].p, objs[i].r); }
    const char* names[3] = { "brute force", "uniform grid", "quadtree" };
    long n = (long)objs.size();
    igme::hud(std::string("1/2/3: ") + names[method] + "   +/-: objects " + ofToString(n) + "   c/C: cell " + igme::fmt(cell, 0) + "   q/Q: capacity " + ofToString(capacity)
              + "\npair tests " + ofToString(tests) + "   (brute force would be " + ofToString(n * (n - 1) / 2) + ")   hits " + ofToString(pairs.size()) + "   " + igme::fmt(lastMs) + " ms");
}

void ofApp::keyPressed(int key) {
    if (key >= '1' && key <= '3') method = key - '1';
    if (key == '+' || key == '=') reset(std::min((int)objs.size() + 300, 3000));
    if (key == '-') reset(std::max((int)objs.size() - 300, 100));
    if (key == 'c') cell = std::max(cell - 10, 20.f);  if (key == 'C') cell += 10;
    if (key == 'q') capacity = std::max(capacity - 1, 1); if (key == 'Q') capacity++;
}
