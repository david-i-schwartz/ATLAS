#pragma once
#include "ofMain.h"
#include "draw.h"
#include <deque>

class ofApp : public ofBaseApp {
public:
    void setup() override;
    void draw() override;
    void keyPressed(int key) override;
    glm::vec2 position(float t);     // the whole lesson: position is a FUNCTION of time

    int mode = 1;
    std::deque<glm::vec2> trail;
};
