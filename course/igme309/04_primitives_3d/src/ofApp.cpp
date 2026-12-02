// Example 04 -- primitives_3d | Day 13 | 3D primitives, a Shape base class, a scene of unique_ptr.
#include "ofApp.h"

void ofApp::setup() {
    ofSetWindowTitle("04 primitives_3d");
    igme::background(30);
    cam.setDistance(420);
    light.setPointLight();
    light.setPosition(200, 300, 400);
    scene.push_back(std::make_unique<Box>     (glm::vec3(-220, 0, 0), ofColor(255, 120,  80)));
    scene.push_back(std::make_unique<Sphere>  (glm::vec3(-110, 0, 0), ofColor(120, 200, 255)));
    scene.push_back(std::make_unique<Ico>     (glm::vec3(   0, 0, 0), ofColor(180, 255, 120)));
    scene.push_back(std::make_unique<Cylinder>(glm::vec3( 110, 0, 0), ofColor(255, 220,  90)));
    scene.push_back(std::make_unique<Plane>   (glm::vec3( 220, 0, 0), ofColor(220, 160, 255)));
}

void ofApp::draw() {
    ofEnableDepthTest();                 // without this, later shapes paint over nearer ones
    cam.begin();
    if (lit && !wire) { ofEnableLighting(); light.enable(); }
    for (auto& s : scene) s->draw(wire); // one call, five kinds: polymorphism
    light.disable();
    ofDisableLighting();
    igme::axes(80);
    cam.end();
    ofDisableDepthTest();                // 2D text goes on top

    std::string names;
    for (auto& s : scene) names += s->name() + "  ";
    igme::hud("drag: orbit   scroll: zoom   w: wireframe   l: light\nscene: " + names
              + "\ninside a camera, y points UP (in plain 2D OF it points down)");
}

void ofApp::keyPressed(int key) {
    if (key == 'w') wire = !wire;
    if (key == 'l') lit = !lit;
}
