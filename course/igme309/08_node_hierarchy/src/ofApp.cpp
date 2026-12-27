// Example 08 -- node_hierarchy | Day 12 | ofNode: local vs global, parents and children.
#include "ofApp.h"

void ofApp::setup() {
    ofSetWindowTitle("08 node_hierarchy");
    igme::background(30);
    cam.setDistance(520);
    cam.orbitDeg(0, -25, 520);          // start 25 degrees above the ground, so the grid is not seen edge-on
    planet.setParent(sun);                 // planet's position is now measured in the SUN's frame
    planet.setPosition(160, 0, 0);
    moon.setParent(planet);                // and the moon's in the PLANET's frame
    moon.setPosition(50, 0, 0);
}

void ofApp::update() {
    sun.rotateDeg(20 * igme::dt(), glm::vec3(0, 1, 0));     // each node spins in its OWN frame;
    planet.rotateDeg(90 * igme::dt(), glm::vec3(0, 1, 0));  // children ride along automatically
}

void ofApp::drawNode(ofNode& n, float r, ofColor c) {
    n.transformGL();                       // multiply the node's GLOBAL matrix onto the stack
    igme::color(c);
    igme::sphere(glm::vec3(0), r);         // so drawing at the origin draws AT the node
    igme::axes(r * 1.6f);
    n.restoreTransformGL();
}

void ofApp::draw() {
    ofEnableDepthTest();
    cam.begin();
    igme::grid(50, 8);
    drawNode(sun, 30, ofColor(255, 200, 60));
    drawNode(planet, 14, ofColor(80, 160, 255));
    drawNode(moon, 6, ofColor(220));
    igme::color(120);
    igme::line(sun.getGlobalPosition(), planet.getGlobalPosition());
    igme::line(planet.getGlobalPosition(), moon.getGlobalPosition());
    cam.end();
    ofDisableDepthTest();
    igme::hud("WASD: move the sun (the moon follows)   drag: orbit the camera"
              "\nmoon local  " + igme::fmt(moon.getPosition()) + "   (never changes)"
              "\nmoon global " + igme::fmt(moon.getGlobalPosition()) + "   (= planet matrix * sun matrix * local)");
}

void ofApp::keyPressed(int key) {
    float s = 20;
    if (key == 'w') sun.move(0, 0, -s);
    if (key == 's') sun.move(0, 0,  s);
    if (key == 'a') sun.move(-s, 0, 0);
    if (key == 'd') sun.move( s, 0, 0);
}
