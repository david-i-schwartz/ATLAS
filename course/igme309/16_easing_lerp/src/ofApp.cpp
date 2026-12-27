// Example 16 -- easing_lerp | Day 22 | lerp is a + t(b - a); easing reshapes t; functions are values.
#include "ofApp.h"

void ofApp::setup() {
    ofSetWindowTitle("16 easing_lerp");
    igme::background(30);
    eases = {
        { "linear",     [](float t) { return t; } },
        { "easeIn",     [](float t) { return t * t; } },
        { "easeOut",    [](float t) { return 1 - (1 - t) * (1 - t); } },
        { "easeInOut",  [](float t) { return t < 0.5f ? 2 * t * t : 1 - powf(-2 * t + 2, 2) / 2; } },
        { "overshoot",  [](float t) { const float c = 1.70158f; return 1 + (c + 1) * powf(t - 1, 3) + c * powf(t - 1, 2); } },
    };
    gui.setup("tween");
    gui.setPosition(800, 20);              // away from the text in the top-left corner
    gui.add(duration.set("duration (s)", 1.5f, 0.1f, 5.f));
    gui.add(ease.set("ease index", 0, 0, (int)eases.size() - 1));
    gui.add(go.setup("go"));
    go.addListener(this, &ofApp::onGo);
}

void ofApp::onGo() { t0 = igme::now(); }

void ofApp::draw() {
    float u = (t0 < 0) ? 0 : ofClamp((igme::now() - t0) / (float)duration, 0, 1);   // raw time 0..1
    float e = eases[(int)ease].second(u);                                           // eased time 0..1
    glm::vec2 p = glm::mix(a, b, e);                                           // lerp: a + e * (b - a)

    igme::color(90);  igme::line(a, b);
    igme::color(255, 200, 0); igme::circle(p, 18);
    igme::color(120); igme::circle(a, 6); igme::circle(b, 6);

    // the easing curve itself: x = u, y = e(u)
    glm::vec2 g0(650, 650); float gs = 220;
    igme::color(70); igme::fill(false); igme::rect(g0.x, g0.y - gs, gs, gs); igme::fill(true);
    igme::color(120, 200, 255);
    for (int i = 1; i <= 60; i++) {
        float u0 = (i - 1) / 60.f, u1 = i / 60.f;
        igme::line(g0 + glm::vec2(u0 * gs, -eases[(int)ease].second(u0) * gs), g0 + glm::vec2(u1 * gs, -eases[(int)ease].second(u1) * gs));
    }
    igme::color(255, 80, 80); igme::circle(g0 + glm::vec2(u * gs, -e * gs), 6);

    gui.draw();
    igme::hud("ease: " + eases[(int)ease].first + "   u " + igme::fmt(u) + "   e(u) " + igme::fmt(e));
}
