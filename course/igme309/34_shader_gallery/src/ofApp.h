#pragma once
#include "ofMain.h"
#include "draw.h"
#include "shaders.h"
#include "shapes.h"

class ofApp : public ofBaseApp {
public:
    void setup() override;
    void draw() override;
    void keyPressed(int key) override;

    ofEasyCam cam;
    ofShader shaders[5];              // dots, island, melted shapes, cartoon, burning
    ofVboMesh ring;
    int which = 0;
    float knob[5] = { 0.35f, 0.5f, 0.35f, 0.4f, 0.42f };       // one setting each, from 0 to 1
};
