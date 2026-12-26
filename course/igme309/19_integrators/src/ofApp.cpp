// Example 19 -- integrators | Days 28-29 | F = m a as an ODE; four ways to step it (igme/integrators.h); energy drift as the score.
#include "ofApp.h"

void ofApp::setup() { ofSetWindowTitle("19 integrators"); igme::background(30); center = igme::center(); reset(); }

void ofApp::reset() {
    simTime = 0; acc = 0;
    for (int i = 0; i < 4; i++) {
        igme::Body2& b = bodies[i]; trails[i].clear();
        if (mode == Orbit) { b.p = center + glm::vec2(250, 0); b.v = glm::vec2(0, -sqrtf(GM / 250)); }   // circular-orbit speed
        else if (mode == Spring) { b.p = glm::vec2(center.x + PULL, row(i)); b.v = glm::vec2(0); }   // the same block four times, let go from rest
        else               { b.p = glm::vec2(80, 650);          b.v = glm::vec2(260, -700); }
        e0[i] = energy(b);
    }
}

glm::vec2 ofApp::accel(glm::vec2 p) {                     // a = F / m as a function of position only
    if (mode == Projectile) return { 0, 900 };            // gravity, px/s^2, y down
    if (mode == Spring) return { -K * (p.x - center.x), 0 };   // Hooke's law, no friction: always back toward the middle
    glm::vec2 d = center - p;
    return glm::normalize(d) * (GM / glm::dot(d, d));     // inverse-square pull toward the center
}

float ofApp::energy(const igme::Body2& b) {               // kinetic + potential, per unit mass
    if (mode == Projectile) return 0.5f * glm::dot(b.v, b.v) - 900 * b.p.y;
    if (mode == Spring) return 0.5f * glm::dot(b.v, b.v) + 0.5f * K * (b.p.x - center.x) * (b.p.x - center.x);
    return 0.5f * glm::dot(b.v, b.v) - GM / glm::distance(center, b.p);
}

void ofApp::update() {                                    // the fixed-timestep loop from example 14
    float h = 1.f / hz;
    acc += igme::dt();
    auto a = [&](glm::vec2 p) { return accel(p); };
    while (acc >= h) {
        for (int i = 0; i < 4; i++) {
            igme::step(kinds[i], bodies[i], h, a);
            trails[i].push_back(bodies[i].p); if (trails[i].size() > 400) trails[i].pop_front();
        }
        acc -= h; simTime += h;
    }
}

void ofApp::draw() {
    float xExact = center.x + PULL * cosf(sqrtf(K) * simTime);   // the exact swing: x = PULL cos(w t), w = sqrt(K)
    if (mode == Orbit)           { igme::color(255, 200, 60); igme::circle(center, 12); }
    else if (mode == Projectile) { igme::color(60); igme::rect(0, 700, igme::width(), 68); }
    else {
        igme::color(90);                                  // the two lines that a real block never passes
        for (float side : { -PULL, PULL }) igme::line(glm::vec2(center.x + side, 210), glm::vec2(center.x + side, 670));
    }
    std::string report;
    for (int i = 0; i < 4; i++) {
        igme::color(colors[i]);
        if (mode == Spring) {                             // the spring, and a hollow circle at the exact place
            igme::line(glm::vec2(0, row(i)), bodies[i].p);
            igme::fill(false); igme::circle(glm::vec2(xExact, row(i)), 14); igme::fill(true);
        }
        else for (size_t j = 1; j < trails[i].size(); j++) igme::line(trails[i][j - 1], trails[i][j]);
        igme::circle(bodies[i].p, 7);
        float drift = (energy(bodies[i]) - e0[i]) / fabs(e0[i]) * 100;
        report += std::string("\n") + igme::integratorName(kinds[i]) + ": energy drift " + igme::fmt(drift, 2) + " %";
        if (mode == Projectile) {                         // closed form y = y0 + v0 t + 1/2 g t^2, so the error is measurable
            float yExact = 650 - 700 * simTime + 0.5f * 900 * simTime * simTime;
            report += "   y error " + igme::fmt(bodies[i].p.y - yExact, 1) + " px";
        }
        if (mode == Spring) report += "   x error " + igme::fmt(bodies[i].p.x - xExact, 1) + " px";
    }
    igme::hud("1: projectile   2: orbit   3: spring   +/-: physics rate " + igme::fmt(hz, 0) + " Hz   r: reset   t " + igme::fmt(simTime, 1) + " s" + report);
}

void ofApp::keyPressed(int key) {
    if (key == '1') { mode = Projectile; reset(); }
    if (key == '2') { mode = Orbit; reset(); }
    if (key == '3') { mode = Spring; reset(); }
    if (key == '+' || key == '=') { hz = std::min(hz * 2, 480.f); reset(); }
    if (key == '-')               { hz = std::max(hz / 2, 5.f); reset(); }
    if (key == 'r') reset();
}
