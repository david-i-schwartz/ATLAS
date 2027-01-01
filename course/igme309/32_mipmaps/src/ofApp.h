#pragma once
#include "ofMain.h"
#include "draw.h"
#include "shaders.h"

class ofApp : public ofBaseApp {
public:
    void setup() override;
    void update() override;
    void draw() override;
    void keyPressed(int key) override;
    void setFilter(int which);

    ofEasyCam cam;
    ofShader shader;
    ofVboMesh floor;
    ofImage picture;
    int filter = 1;
    float tiles = 30, slide = 0;
    bool moving = true, showCopy = false;
};
