// Example 37 -- ray_tree | after Day 39 | Boxes inside boxes: how a ray finds one ball among hundreds.
#include "ofApp.h"

void ofApp::setup() {
    ofSetWindowTitle("37 ray_tree");
    igme::background(30);
    cam.setDistance(520);
    light.setPointLight();
    light.setPosition(300, 400, 500);
    build(300);
}

void ofApp::build(int count) {
    balls.clear();
    for (int i = 0; i < count; i++)
        balls.push_back({ { ofRandom(-200, 200), ofRandom(-120, 120), ofRandom(-120, 120) }, ofRandom(4, 12) });
    tree.build(balls);
}

void ofApp::draw() {
    std::vector<int> visited;
    igme::Found slow = igme::askEveryBall(ray, balls), quick = tree.find(ray, &visited);

    ofEnableDepthTest();
    cam.begin();
    ofEnableLighting();
    light.enable();
    for (size_t i = 0; i < balls.size(); i++) {
        igme::color((int)i == quick.ball ? ofColor(255, 220, 60) : ofColor(90, 130, 170));
        igme::sphere(balls[i].at, balls[i].r);
    }
    light.disable();
    ofDisableLighting();
    igme::fill(false);
    for (size_t i = 0; i < tree.nodes.size(); i++) {         // one level of boxes; the ones that the ray looked into are orange
        const igme::Tree::Node& n = tree.nodes[i];
        if (n.level != level) continue;
        bool in = std::find(visited.begin(), visited.end(), (int)i) != visited.end();
        igme::color(in ? ofColor(255, 140, 40) : ofColor(110, 110, 110));
        glm::vec3 size = n.box.hi - n.box.lo, mid = (n.box.lo + n.box.hi) * 0.5f;
        ofDrawBox(mid, size.x, size.y, size.z);
    }
    igme::fill(true);
    igme::color(255, 255, 255);
    igme::line(ray.from, ray.from + ray.dir * (quick.ball < 0 ? 1000.f : quick.t));
    cam.end();
    ofDisableDepthTest();

    igme::hud("click: shoot a ray from the eye (then drag to see it from the side)\nUP and DOWN: level of boxes, now " + ofToString(level)
              + "   + and -: balls, now " + ofToString(balls.size())
              + "\nasking every ball: " + ofToString(slow.askedBalls) + " questions\nwith the tree: " + ofToString(quick.askedBoxes) + " boxes and "
              + ofToString(quick.askedBalls) + " balls   " + (slow.ball == quick.ball ? "same answer: " : "DIFFERENT ANSWER: ")
              + (quick.ball < 0 ? "nothing" : "ball " + ofToString(quick.ball)) + "\n" + raceText);
}

void ofApp::mousePressed(int x, int y, int) {
    glm::vec3 eye = cam.getPosition();
    ray = { eye, glm::normalize(cam.screenToWorld(glm::vec3(x, y, 0.5f)) - eye) };   // example 12's screen to world
}

void ofApp::race() {
    std::vector<igme::Ray> rays;
    for (int i = 0; i < 2000; i++) {
        glm::vec3 from(ofRandom(-400, 400), ofRandom(-400, 400), 500), to(ofRandom(-200, 200), ofRandom(-120, 120), 0);
        rays.push_back({ from, glm::normalize(to - from) });
    }
    int a = 0, b = 0;
    uint64_t t0 = ofGetElapsedTimeMicros();
    for (auto& r : rays) a += igme::askEveryBall(r, balls).ball;
    uint64_t t1 = ofGetElapsedTimeMicros();
    for (auto& r : rays) b += tree.find(r).ball;
    uint64_t t2 = ofGetElapsedTimeMicros();
    raceText = "t: 2000 rays. Every ball: " + igme::fmt((t1 - t0) / 1000.f) + " ms   tree: " + igme::fmt((t2 - t1) / 1000.f) + " ms"
             + (a == b ? "" : "   THE ANSWERS DIFFER");
}

void ofApp::keyPressed(int key) {
    if (key == OF_KEY_UP) level = std::min(level + 1, 12);
    if (key == OF_KEY_DOWN) level = std::max(level - 1, 0);
    if (key == '+' || key == '=') build(std::min((int)balls.size() * 2, 2400));
    if (key == '-') build(std::max((int)balls.size() / 2, 1));
    if (key == 't') race();
}
