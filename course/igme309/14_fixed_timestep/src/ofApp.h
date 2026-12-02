#pragma once
#include "ofMain.h"
#include "draw.h"

struct State { float y = 100, vy = 0; };

class ofApp : public ofBaseApp {
public:
    void setup() override;
    void update() override;
    void draw() override;
    void keyPressed(int key) override;
    void step(State& s, float h);

    State prev, cur;           // the last two physics states; rendering blends between them
    float acc = 0;             // leftover frame time not yet simulated
    float hz = 10;             // physics rate, deliberately low so the steps are visible
    bool interp = true;
    int stepsThisFrame = 0;
};
