// Example 29 -- depth_and_perspective | Day 25 | Two jobs the graphics card does for every pixel, and how each can go wrong.
#include "ofApp.h"

static const std::string VERT = R"(
uniform mat4 modelViewProjectionMatrix;
in vec4 position; in vec2 texcoord;
out vec2 uv;                    // blended with the distance taken into account (the default)
noperspective out vec2 flatUV;  // blended evenly across the screen, as if nothing were farther away
void main() { uv = flatUV = texcoord; gl_Position = modelViewProjectionMatrix * position; }
)";
static const std::string FRAG = R"(
uniform bool divide, showDepth, checks;
uniform vec3 paint;
in vec2 uv; noperspective in vec2 flatUV;
out vec4 outputColor;
void main() {
    vec2 cell = floor((divide ? uv : flatUV) * vec2(8.0, 40.0));
    vec3 c = checks ? mix(vec3(0.16, 0.2, 0.26), vec3(0.8, 0.78, 0.7), mod(cell.x + cell.y, 2.0)) : paint;
    outputColor = vec4(showDepth ? vec3(gl_FragCoord.z) : c, 1.0);      // z is the number that the depth buffer keeps
}
)";

void ofApp::setup() {
    ofSetWindowTitle("29 depth_and_perspective");
    igme::background(30);
    cam.setDistance(9);
    cam.orbitDeg(0, -10, 9);
    igme::makeShader(shader, VERT, FRAG);
    floor.setMode(OF_PRIMITIVE_TRIANGLES);                              // one big rectangle: two triangles, 8 wide and 40 long
    glm::vec3 corner[] = { {-4, -1, 4}, {4, -1, 4}, {4, -1, -36}, {-4, -1, -36} };
    glm::vec2 uv[] = { {0, 0}, {1, 0}, {1, 1}, {0, 1} };
    for (int i = 0; i < 4; i++) { floor.addVertex(corner[i]); floor.addTexCoord(uv[i]); }
    floor.addTriangle(0, 1, 2);
    floor.addTriangle(0, 2, 3);
    sheet = igme::tile(6);
}

// depth(z) = far (z - near) / (z (far - near)). Its slope at z is far near / (z z (far - near)), and one step is 1 / 2^24.
float ofApp::stepAt(float z) const { return z * z * (farthest - nearest) / (farthest * nearest * 16777216.f); }

void ofApp::draw() {
    const float GAP = 0.003f;                                           // the orange sheet is this much in front of the blue one
    cam.setNearClip(nearest);
    cam.setFarClip(farthest);
    ofEnableDepthTest();
    cam.begin();
    shader.begin();
    shader.setUniform1i("divide", divide);
    shader.setUniform1i("showDepth", showDepth);
    shader.setUniform1i("checks", true);
    shader.setUniform3f("paint", 1, 1, 1);
    floor.draw();
    shader.setUniform1i("checks", false);
    {
        igme::Push both;                                                // both sheets turn together, so they stay GAP apart
        igme::translate(glm::vec3(0, 2, -30));
        igme::rotateDeg(40, { 0.3f, 1, 0 });
        shader.setUniform3f("paint", glm::vec3(0.2f, 0.45f, 0.9f));
        { igme::Push p; igme::translate(glm::vec3(1, -0.5f, -GAP)); sheet.draw(); }   // blue first: in a tie, the first one stays
        shader.setUniform3f("paint", glm::vec3(0.95f, 0.5f, 0.15f));
        { igme::Push p; igme::translate(glm::vec3(-1, 0.5f, 0)); sheet.draw(); }
    }
    shader.end();
    cam.end();
    ofDisableDepthTest();

    float z = glm::distance(cam.getPosition(), glm::vec3(0, 2, -30));
    igme::hud("drag: orbit   scroll: zoom   p: perspective blend " + std::string(divide ? "on" : "OFF, look at the floor")
              + "   d: show depth\n1, 2, 3: nearest distance drawn, now " + igme::fmt(nearest)
              + "\nthe two sheets are " + igme::fmt(GAP, 3) + " apart, " + igme::fmt(z, 1) + " away. One step of depth there is "
              + igme::fmt(stepAt(z), 5) + (stepAt(z) > GAP ? "  (too big: they fight)" : ""));
}

void ofApp::keyPressed(int key) {
    if (key == 'p') divide = !divide;
    if (key == 'd') showDepth = !showDepth;
    if (key == '1') nearest = 0.01f;
    if (key == '2') nearest = 0.1f;
    if (key == '3') nearest = 1;
}
