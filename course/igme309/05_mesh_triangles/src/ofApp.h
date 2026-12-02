#pragma once
#include "ofMain.h"
#include "draw.h"

class ofApp : public ofBaseApp {
public:
    void setup() override;
    void draw() override;
    void keyPressed(int key) override;
    void buildSmall();          // the DrawMethods slide: 5 vertices, 3 triangles
    void buildGrid(int n);      // n x n vertices from two loops

    ofMesh mesh;
    ofEasyCam cam;
    bool wire = false, small = true;
};
