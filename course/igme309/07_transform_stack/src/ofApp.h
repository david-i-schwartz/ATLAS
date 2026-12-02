#pragma once
#include "ofMain.h"
#include "draw.h"

class ofApp : public ofBaseApp {
public:
    void setup() override;
    void draw() override;
    void keyPressed(int key) override;
    void drawBox(ofColor c, bool outline);

    bool spin = true;
    float angle = 0;      // degrees
};
