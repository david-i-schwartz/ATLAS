#pragma once
#include "ofMain.h"
#include "draw.h"
#include "sat.h"

class ofApp : public ofBaseApp {
public:
    void setup() override;
    void draw() override;
    void keyPressed(int key) override;
    void drawPoly(const igme::Poly& P);
    int mode = 1;
    float angle = 0;
};
