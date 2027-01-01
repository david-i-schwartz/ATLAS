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
    float stepAt(float z) const;      // the smallest difference that the depth buffer can keep at distance z

    ofEasyCam cam;
    ofShader shader;
    ofVboMesh floor, sheet;
    bool divide = true, showDepth = false;
    float nearest = 0.01f, farthest = 100;
};
