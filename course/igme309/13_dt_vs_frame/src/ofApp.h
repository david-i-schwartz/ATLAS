#pragma once
#include "ofMain.h"
#include "draw.h"

class ofApp : public ofBaseApp {
public:
    void setup() override;
    void update() override;
    void draw() override;
    void keyPressed(int key) override;

    float xa = 0;              // A: moves 2 pixels per FRAME
    float xb = 0;              // B: moves 120 pixels per SECOND
    float startTime = 0;
    float lapsA = 0, lapsB = 0;
};
