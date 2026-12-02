// Example 05 -- mesh_triangles | Day 14 | Vertex array + index array = ofMesh. Triangles are the only primitive.
#include "ofApp.h"

void ofApp::setup() {
    ofSetWindowTitle("05 mesh_triangles");
    igme::background(30);
    cam.setDistance(500);
    buildSmall();
}

void ofApp::buildSmall() {
    mesh.clear();
    mesh.setMode(OF_PRIMITIVE_TRIANGLES);
    std::vector<glm::vec3>    v = { {2,4,0}, {4,8,0}, {6,6,0}, {7,3,0}, {5,3,0} };     // vertex array
    std::vector<ofFloatColor> c = { {1,0,0}, {0,1,0}, {0,0,1}, {1,1,0}, {1,0,1} };     // one color per vertex
    for (size_t i = 0; i < v.size(); i++) {
        mesh.addVertex((v[i] - glm::vec3(4.5f, 5.5f, 0)) * 40.f);                      // centered and scaled
        mesh.addColor(c[i]);
    }
    ofIndexType idx[] = { 0,1,2,  0,2,4,  4,2,3 };                                       // index array: 3 triangles
    for (auto i : idx) mesh.addIndex(i);
    small = true;
}

void ofApp::buildGrid(int n) {
    mesh.clear();
    mesh.setMode(OF_PRIMITIVE_TRIANGLES);
    float s = 300.f / (n - 1);
    for (int y = 0; y < n; y++)
        for (int x = 0; x < n; x++) {
            float z = 20 * sin(x * 0.6f) * cos(y * 0.6f);
            mesh.addVertex({ x * s - 150, y * s - 150, z });
            mesh.addColor(ofFloatColor::fromHsb((float)(x + y) / (2 * n), 0.7f, 1.0f));
        }
    for (int y = 0; y < n - 1; y++)
        for (int x = 0; x < n - 1; x++) {
            int i = y * n + x;                       // the same index math as the pixel example
            mesh.addTriangle(i, i + 1, i + n);       // two triangles per cell
            mesh.addTriangle(i + 1, i + n + 1, i + n);
        }
    small = false;
}

void ofApp::draw() {
    ofEnableDepthTest();
    cam.begin();
    if (wire) mesh.drawWireframe(); else mesh.draw();
    igme::color(255);
    glDisable(GL_DEPTH_TEST);
    mesh.drawVertices();
    cam.end();
    ofDisableDepthTest();
    if (small)                                       // label the vertices with their indices
        for (size_t i = 0; i < mesh.getNumVertices(); i++) {
            glm::vec3 s = cam.worldToScreen(mesh.getVertex(i));
            igme::text("v" + ofToString(i), s.x + 6, s.y - 6);
        }
    igme::hud("1: five vertices   2: 10x10 grid   w: wireframe\nvertices " + ofToString(mesh.getNumVertices())
              + "   indices " + ofToString(mesh.getNumIndices()) + "   triangles " + ofToString(mesh.getNumIndices() / 3));
}

void ofApp::keyPressed(int key) {
    if (key == '1') buildSmall();
    if (key == '2') buildGrid(10);
    if (key == 'w') wire = !wire;
}
