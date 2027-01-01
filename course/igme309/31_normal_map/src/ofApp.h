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
    void makePictures();

    ofEasyCam cam;
    ofShader shader;
    ofVboMesh shapes[4];
    ofImage paintImage, normalImage;
    int shape = 0, view = 1, tiles = 2;
    float bump = 1, around = -50, up = 30;
};
