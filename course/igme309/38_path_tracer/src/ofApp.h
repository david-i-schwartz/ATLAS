#pragma once
#include "ofMain.h"
#include "draw.h"
#include "paths.h"

class ofApp : public ofBaseApp {
public:
    void setup() override;
    void update() override;
    void draw() override;
    void keyPressed(int key) override;
    void startOver();
    void traceRow(int y);             // one more path for every pixel in this row

    static const int SIDE = 192;      // the picture is this many pixels wide and high
    igme::Room room;
    std::vector<glm::vec3> sum;       // all the light found so far, for each pixel
    ofPixels pixels;
    ofTexture picture;
    int paths = 0, bounces = 5, threads = 1;
    bool aim = true;
    float turn = 0;                   // degrees
};
