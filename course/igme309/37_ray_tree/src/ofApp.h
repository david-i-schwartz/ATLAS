#pragma once
#include "ofMain.h"
#include "draw.h"
#include "rays.h"

class ofApp : public ofBaseApp {
public:
    void setup() override;
    void draw() override;
    void keyPressed(int key) override;
    void mousePressed(int x, int y, int button) override;
    void build(int count);
    void race();                      // the same rays both ways, with a stopwatch

    ofEasyCam cam;
    ofLight light;
    std::vector<igme::Ball> balls;
    igme::Tree tree;
    igme::Ray ray{ { -300, 60, 200 }, glm::normalize(glm::vec3(300, -50, -190)) };
    int level = 3;
    std::string raceText = "t: race 2000 rays, with and without the tree";
};
