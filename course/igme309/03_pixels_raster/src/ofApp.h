#pragma once
#include "ofMain.h"
#include "draw.h"

class ofApp : public ofBaseApp {
public:
    void setup() override;
    void draw() override;
    void keyPressed(int key) override;
    void rebuild();

    int w = 64, h = 64;                   // resolution
    std::vector<unsigned char> rgb;       // 3 bytes per pixel, row-major: i = (y * w + x) * 3
    ofTexture tex;                        // the array, uploaded to the GPU for drawing
    bool gray = false;
};
