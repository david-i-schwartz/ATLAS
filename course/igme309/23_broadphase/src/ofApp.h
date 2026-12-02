#pragma once
#include "ofMain.h"
#include "draw.h"
#include "quadtree.h"

class ofApp : public ofBaseApp {
public:
    void setup() override;
    void update() override;
    void draw() override;
    void keyPressed(int key) override;
    void reset(int n);

    std::vector<igme::Circle> objs;
    std::vector<glm::vec2> vel;
    std::vector<igme::Pair> pairs;
    std::unique_ptr<igme::QuadTree> tree;
    int method = 0;                 // 0 brute force, 1 grid, 2 quadtree
    float cell = 60;
    int capacity = 6;
    long tests = 0;
    float lastMs = 0;
};
