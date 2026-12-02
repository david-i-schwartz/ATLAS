#pragma once
#include "ofMain.h"
#include "ofxGui.h"
#include "draw.h"
#include <functional>

class ofApp : public ofBaseApp {
public:
    void setup() override;
    void draw() override;
    void onGo();                              // the button's listener

    // An easing is a function from 0..1 to 0..1. Stored as values, they can live in a vector.
    std::vector<std::pair<std::string, std::function<float(float)>>> eases;

    ofxPanel gui;
    ofParameter<float> duration;
    ofParameter<int>   ease;
    ofxButton          go;
    float t0 = -1;                            // when the tween started; -1 = not started
    glm::vec2 a{ 150, 650 }, b{ 850, 150 };
};
