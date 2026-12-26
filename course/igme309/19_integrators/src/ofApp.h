#pragma once
#include "ofMain.h"
#include "draw.h"
#include "integrators.h"
#include <deque>

class ofApp : public ofBaseApp {
public:
    void setup() override;
    void update() override;
    void draw() override;
    void keyPressed(int key) override;
    void reset();
    glm::vec2 accel(glm::vec2 p);
    float energy(const igme::Body2& b);

    enum Mode { Projectile, Orbit, Spring } mode = Orbit;
    igme::Body2 bodies[4];
    float e0[4] = { 0, 0, 0, 0 };
    std::deque<glm::vec2> trails[4];
    const igme::Integrator kinds[4] = { igme::Integrator::Euler, igme::Integrator::SemiImplicit, igme::Integrator::Verlet, igme::Integrator::RK4 };
    const ofColor colors[4] = { ofColor(255, 80, 80), ofColor(255, 200, 60), ofColor(120, 220, 120), ofColor(120, 180, 255) };
    float hz = 30, acc = 0, simTime = 0;
    const float GM = 2.0e6f;
    const float K = 16, PULL = 100;                       // spring mode: stiffness per kg (1/s^2), and how far each block starts from rest (px)
    float row(int i) { return 260.f + 120 * i; }          // spring mode: one block per row
    glm::vec2 center;
};
