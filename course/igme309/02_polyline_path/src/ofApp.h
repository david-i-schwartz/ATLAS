#pragma once
#include "ofMain.h"
#include "draw.h"

class ofApp : public ofBaseApp {
public:
    void setup() override;
    void update() override;
    void draw() override;
    void mouseDragged(int x, int y, int button) override;
    void keyPressed(int key) override;

    ofPolyline line;       // a std::vector of points with drawing attached
    ofPolyline smooth;
    ofPath shape;          // a filled vector shape built from segments and curves
    float t = 0;           // 0..1 along the line
    bool showSmooth = false;
};
