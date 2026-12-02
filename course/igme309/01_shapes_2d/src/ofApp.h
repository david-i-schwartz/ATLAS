#pragma once
#include "ofMain.h"
#include "draw.h"

class ofApp : public ofBaseApp {
public:
    void setup() override;
    void draw() override;
    void keyPressed(int key) override;

    bool filled = true;        // members: survive between frames (Day 2)
    float hue = 0;             // 0..255 in OF's HSB
    float strokeWidth = 2;
};
