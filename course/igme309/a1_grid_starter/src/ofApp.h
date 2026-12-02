#pragma once
#include "ofMain.h"
#include "draw.h"

#include "astar.h"

class ofApp : public ofBaseApp {
public:
    void setup() override;
    void draw() override;
    void keyPressed(int key) override;
    void mousePressed(int x, int y, int button) override;
    void mouseDragged(int x, int y, int button) override;

    igme::GridSearch search;     // the whole algorithm, in igme/astar.h: parents are indices, nothing to delete
    int cellSize = 40;
};
