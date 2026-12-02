// Example 06 -- vbo_mesh | Day 14 (Day 25) | Immediate vs retained: ofMesh re-uploads, ofVboMesh stays on the GPU.
#include "ofApp.h"

void ofApp::setup() {
    ofSetWindowTitle("06 vbo_mesh");
    igme::background(30);
    ofSetVerticalSync(false);           // let the frame time show the cost
    ofSetFrameRate(0);
    cam.setDistance(600);
    build(n);
}

void ofApp::build(int n) {
    mesh.clear();
    mesh.setMode(OF_PRIMITIVE_TRIANGLES);
    float s = 400.f / (n - 1);
    for (int y = 0; y < n; y++)
        for (int x = 0; x < n; x++) {
            mesh.addVertex({ x * s - 200, y * s - 200, 25 * sin(x * 0.15f) * cos(y * 0.15f) });
            mesh.addColor(ofFloatColor::fromHsb((float)x / n, 0.6f, 1.0f));
        }
    for (int y = 0; y < n - 1; y++)
        for (int x = 0; x < n - 1; x++) {
            int i = y * n + x;
            mesh.addTriangle(i, i + 1, i + n);
            mesh.addTriangle(i + 1, i + n + 1, i + n);
        }
    vbo = ofVboMesh(mesh);               // copy the data once; from here on the GPU owns a copy
}

void ofApp::draw() {
    float t0 = ofGetElapsedTimef();
    ofEnableDepthTest();
    cam.begin();
    if (useVbo) { if (wire) vbo.drawWireframe();  else vbo.draw();  }
    else        { if (wire) mesh.drawWireframe(); else mesh.draw(); }
    cam.end();
    ofDisableDepthTest();
    lastMs = 0.9f * lastMs + 0.1f * (ofGetElapsedTimef() - t0) * 1000;   // smoothed draw time
    igme::hud(std::string("v: ") + (useVbo ? "ofVboMesh (retained)" : "ofMesh (re-sent each frame)")
              + "   w: wireframe   +/-: size\n" + ofToString(n) + " x " + ofToString(n) + " vertices   "
              + ofToString(mesh.getNumIndices() / 3) + " triangles   draw " + igme::fmt(lastMs) + " ms");
}

void ofApp::keyPressed(int key) {
    if (key == 'v') useVbo = !useVbo;
    if (key == 'w') wire = !wire;
    if ((key == '+' || key == '=') && n < 800) { n += 100; build(n); }
    if (key == '-' && n > 100)                  { n -= 100; build(n); }
}
