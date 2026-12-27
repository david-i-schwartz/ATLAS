#pragma once
#include "ofMain.h"
#include "draw.h"

class ofApp : public ofBaseApp {
public:
    void setup() override;
    void draw() override;
    void keyPressed(int key) override;
    void drawOriented(glm::vec3 at, glm::quat q, ofColor c);
    void drawLabel(glm::vec3 at, const std::string& label);

    glm::quat qA, qB;                     // two orientations to interpolate between
    float yawDeg = 0, pitchDeg = 0, rollDeg = 0;
    bool gimbal = false;                  // true: pitch pinned at 90, so yaw and roll collapse
    ofEasyCam cam;
};
