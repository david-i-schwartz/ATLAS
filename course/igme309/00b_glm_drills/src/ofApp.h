#pragma once
#include "ofMain.h"
#include "draw.h"

class ofApp : public ofBaseApp {
public:
    void setup() override;
    void update() override;
    void draw() override;
    void keyPressed(int key) override;

    int mode = 1;             // 1: arrows and a chase (Day 7)   2: dot and cross (Day 8)   3: a frame (Day 9)
    glm::vec2 chaser;
    float headingDeg = 30;    // the turtle's heading in mode 3
};
