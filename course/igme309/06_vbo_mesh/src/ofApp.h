#pragma once
#include "ofMain.h"
#include "draw.h"

class ofApp : public ofBaseApp {
public:
    void setup() override;
    void draw() override;
    void keyPressed(int key) override;
    void build(int n);

    ofMesh    mesh;     // vertices live in CPU memory; every draw() re-sends them to the GPU
    ofVboMesh vbo;      // the same mesh, uploaded once and kept on the GPU
    ofEasyCam cam;
    int n = 200;
    bool useVbo = true, wire = false;
    float lastMs = 0;
};
