#pragma once
#include "ofMain.h"
#include "draw.h"

struct Particle { glm::vec2 p, v, f; bool pinned = false; };
struct Spring   { int a, b; float rest; };

class ofApp : public ofBaseApp {
public:
    void setup() override;
    void update() override;
    void draw() override;
    void keyPressed(int key) override;
    void mousePressed(int x, int y, int button) override;
    void mouseDragged(int x, int y, int button) override;
    void mouseReleased(int x, int y, int button) override;
    void buildChain();
    void buildGraph();
    void step(float h);

    std::vector<Particle> ps;
    std::vector<Spring> ss;
    float k = 200, damping = 4;
    int substeps = 4;
    bool graph = false;
    int dragged = -1;
    bool exploded = false;
};
