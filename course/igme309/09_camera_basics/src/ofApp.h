#pragma once
#include "ofMain.h"
#include "draw.h"

class ofApp : public ofBaseApp {
public:
    void setup() override;
    void draw() override;
    void keyPressed(int key) override;
    void apply();

    ofCamera cam;
    glm::vec3 eye{ 300, 200, 400 };
    float fov = 60, nearZ = 10, farZ = 2000;
};
