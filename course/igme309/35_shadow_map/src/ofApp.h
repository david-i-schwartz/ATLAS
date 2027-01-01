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
    void setSize(int side);
    void drawThings(ofShader& s, bool painted);

    ofEasyCam cam;
    ofShader fromLight, shader, showMap;
    ofFbo map;
    ofVboMesh table, ball, box, ring;
    int size = 1024;
    bool soft = false;
    float bias = 0.03f, around = -40, up = 50;
    const float REACH = 2.6f;         // the light's picture covers this far from the middle, each way
};
