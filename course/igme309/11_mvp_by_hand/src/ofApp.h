#pragma once
#include "ofMain.h"
#include "draw.h"

class ofApp : public ofBaseApp {
public:
    void setup() override;
    void draw() override;
    void keyPressed(int key) override;

    glm::vec3 eye{ 250, 180, 350 };
    float fov = 60, nearZ = 10, farZ = 2000;
    bool overlay = true;      // also draw the cube through ofCamera, to check we got it right
    ofCamera cam;
};
