#pragma once
#include "ofMain.h"
#include "draw.h"

class ofApp : public ofBaseApp {
public:
    void setup() override;
    void draw() override;
    void mousePressed(int x, int y, int button) override;
    void mouseDragged(int x, int y, int button) override;
    void mouseReleased(int x, int y, int button) override;

    std::vector<glm::vec3> pts;
    int selected = -1;
    bool dragging = false;
    float dragDepth = 0;        // screen-space depth of the picked point, kept while dragging
    ofEasyCam cam;
};
