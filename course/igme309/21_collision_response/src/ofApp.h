#pragma once
#include "ofMain.h"
#include "draw.h"

struct Ball { glm::vec2 p, v; float r, m; ofColor c; };

class ofApp : public ofBaseApp {
public:
    void setup() override;
    void update() override;
    void draw() override;
    void keyPressed(int key) override;
    void reset();
    glm::vec2 momentum();
    float kinetic();

    std::vector<Ball> balls;
    float restitution = 1.0f;            // 1 = elastic, 0 = perfectly inelastic
    bool paused = false;
    glm::vec2 pBefore, pAfter;           // momentum around the most recent ball-ball collision
    int collisions = 0;
};
