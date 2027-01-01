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
    void build();

    ofEasyCam cam;
    ofShader shader;
    ofVboMesh shape;
    int mode = 2, pieces = 16;        // mode 1: one normal per triangle, 2: per vertex, 3: per pixel
    bool isRing = false, showNormals = false;
    float tightness = 40, around = 35, up = 35;
};
