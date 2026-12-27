#pragma once
#include "ofMain.h"
#include "draw.h"
#include <set>

class ofApp : public ofBaseApp {
public:
    void setup() override;
    void update() override;
    void draw() override;
    void keyPressed(int key) override;
    void keyReleased(int key) override;
    void mousePressed(int x, int y, int button) override;
    void mouseDragged(int x, int y, int button) override;

    ofEasyCam cam;
    bool fly = false;             // false: mouse orbits; true: WASD/QE fly, drag looks around
    std::set<int> keys;           // every key currently held (Day 23 formalizes this)
    glm::vec2 lastMouse;
};
