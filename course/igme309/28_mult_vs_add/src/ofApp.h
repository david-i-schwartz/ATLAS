#pragma once
#include "ofMain.h"
#include "draw.h"
#include "transform2d.h"

class ofApp : public ofBaseApp {
public:
    void setup() override;
    void draw() override;
    void keyPressed(int key) override;
    void drawShape(const std::vector<glm::vec2>& pts, ofColor c, bool outline);
    void drawMat3(const glm::mat3& m, const std::string& title, float x, float y);

    glm::vec2 t{ 180, 80 };     // the three numbers of one 2D transform
    float deg = 30;
    glm::vec2 s{ 1.5f, 1.0f };
    int times = 1;              // apply the transform this many times (compose)
    bool swapOrder = false;     // show R*T instead of T*R
    std::vector<glm::vec2> shape{ { 0, 0 }, { 60, 0 }, { 60, 30 }, { 90, 45 }, { 60, 60 }, { 60, 90 }, { 0, 90 } };   // an arrow-ish polygon
};
