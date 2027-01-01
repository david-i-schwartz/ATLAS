#pragma once
#include "ofMain.h"
#include "draw.h"
#include "shaders.h"
#include "shapes.h"

struct Material { std::string name; ofColor base; float metal, rough; };

class ofApp : public ofBaseApp {
public:
    void setup() override;
    void draw() override;
    void keyPressed(int key) override;
    void drawOne(const glm::vec3& at, float size, float metal, float rough);

    ofEasyCam cam;
    ofShader shader;
    ofVboMesh ball, ring;
    std::vector<Material> materials;
    Material m;
    bool chart = false, isRing = false, tone = true, curve = true;
    int view = 0;
    float around = 40, up = 40, sun = 4, sky = 0.8f;
};
