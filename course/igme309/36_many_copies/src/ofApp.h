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
    ofShader shader;
    ofVboMesh box;
    int many = 2500;
    bool once = true, wave = false;
    float askMs = 0;
};
