#pragma once
#include "ofMain.h"
#include "draw.h"
#include <set>

struct Item { glm::vec2 p; float r; ofColor c; bool confirmed = false; };

class ofApp : public ofBaseApp {
public:
    void setup() override;
    void update() override;
    void draw() override;
    void keyPressed(int key) override;
    void keyReleased(int key) override;
    void mousePressed(int x, int y, int button) override;
    void mouseDragged(int x, int y, int button) override;
    void mouseReleased(int x, int y, int button) override;
    bool held(int key) { return keys.count(key) > 0; }

    std::set<int> keys;           // POLLING: which keys are down right now (events fill it, update reads it)
    glm::vec2 player;
    std::vector<Item> items;      // the scene (Day 13's vector, in 2D)
    int selected = -1;
    bool dragging = false;
    glm::vec2 dragOffset;
    std::string lastEvent;
};
