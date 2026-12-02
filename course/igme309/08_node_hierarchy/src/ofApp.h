#pragma once
#include "ofMain.h"
#include "draw.h"

class ofApp : public ofBaseApp {
public:
    void setup() override;
    void update() override;
    void draw() override;
    void keyPressed(int key) override;
    void drawNode(ofNode& n, float r, ofColor c);

    ofNode sun, planet, moon;     // a frame is an origin plus axes; a node is a frame with a parent
    ofEasyCam cam;
};
