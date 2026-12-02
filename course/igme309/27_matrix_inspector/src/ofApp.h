#pragma once
#include "ofMain.h"
#include "draw.h"
#include "transform2d.h"

class ofApp : public ofBaseApp {
public:
    void setup() override;
    void draw() override;
    void keyPressed(int key) override;
    std::string octaveScript();
    void drawMatrix(const glm::mat4& m, const std::string& title, float x, float y, const glm::mat4* compare = nullptr);

    // nine numbers describe the transform; the matrices are derived from them every frame
    float params[9] = { 100, 50, 0,  30, 0, 0,  1.5f, 1.5f, 1 };      // tx ty tz | rx ry rz (deg) | sx sy sz
    const char* names[9] = { "tx", "ty", "tz", "rx", "ry", "rz", "sx", "sy", "sz" };
    int selected = 0;
    glm::vec4 testPoint{ 10, 20, 30, 1 };
    ofEasyCam cam;
    std::string status;
};
