// Example 02 -- polyline_path | Day 4 | ofPolyline is a vector of points; ofPath is a filled shape.
#include "ofApp.h"

void ofApp::setup() {
    ofSetWindowTitle("02 polyline_path");
    igme::background(30);
    shape.setFillColor(ofColor(80, 160, 255, 160));
    shape.setStrokeColor(ofColor::white);
    shape.setStrokeWidth(2);
    shape.moveTo(700, 150);
    shape.bezierTo(900, 100, 950, 350, 760, 380);   // two control points, then the end point
    shape.curveTo(620, 300);                        // a Catmull-Rom curve THROUGH the point
    shape.curveTo(650, 180);
    shape.close();
}

void ofApp::update() {
    t += 0.2f * igme::dt();                         // 20 % of the line per second
    if (t > 1) t -= 1;
}

void ofApp::draw() {
    igme::lineWidth(2);
    if (showSmooth) { igme::color(255, 200, 0); smooth.draw(); }
    else            { igme::color(255);         line.draw();   }

    igme::color(120);                               // the vertices ARE a vector: index them like one
    for (size_t i = 0; i < line.size(); i++) igme::circle(glm::vec2(line[i]), 2);

    if (line.size() > 1) {                          // a dot at a percentage of the LENGTH, not the index
        igme::color(255, 80, 80);
        igme::circle(glm::vec2(line.getPointAtPercent(t)), 8);
    }
    shape.draw();
    igme::hud("drag: draw   s: smooth " + std::string(showSmooth ? "on" : "off") + "   c: clear"
              + "\nvertices " + ofToString(line.size()) + "   length " + igme::fmt(line.getPerimeter(), 0)
              + " px   t " + igme::fmt(t));
}

void ofApp::mouseDragged(int x, int y, int button) {
    line.addVertex(x, y);                           // push_back, in polyline clothing
    smooth = line.getSmoothed(8);
}

void ofApp::keyPressed(int key) {
    if (key == 's') showSmooth = !showSmooth;
    if (key == 'c') { line.clear(); smooth.clear(); }
}
