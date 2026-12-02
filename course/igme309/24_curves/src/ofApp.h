#pragma once
#include "ofMain.h"
#include "ofxGui.h"
#include "draw.h"
#include "curves.h"

class ofApp : public ofBaseApp {
public:
    void setup() override;
    void draw() override;
    void keyPressed(int key) override;
    void mousePressed(int x, int y, int button) override;
    void mouseDragged(int x, int y, int button) override;
    void mouseReleased(int x, int y, int button) override;

    glm::vec2 bezierAt(float t, bool drawScaffold);     // de Casteljau from igme/curves.h, with the scaffold drawn by a lambda

    int mode = 1;
    std::vector<glm::vec2> ctrl;             // 2D control points (4 for Bezier, 6 for the splines)
    glm::vec3 patch[4][4];                   // 4x4 control grid for the surface
    int dragged = -1;
    ofEasyCam cam;
    ofxPanel gui;
    ofParameter<float> t;
    ofParameter<bool>  scaffold;
};
