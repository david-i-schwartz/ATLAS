#pragma once
#include "ofMain.h"
#include "ofxGui.h"
#include "draw.h"

struct Key { float time; glm::vec2 pos; ofColor color; };

class ofApp : public ofBaseApp {
public:
    void setup() override;
    void update() override;
    void draw() override;
    void buildSheet();

    std::vector<Key> keys;              // sorted by time
    ofImage sheet;                      // a sprite sheet: 8 frames of 64x64 side by side
    ofxPanel gui;
    ofParameter<float> clock;      // "time" would shadow the C function time()
    ofParameter<bool>  playing;
    ofParameter<float> spriteFps;
};
