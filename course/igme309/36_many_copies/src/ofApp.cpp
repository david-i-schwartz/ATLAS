// Example 36 -- many_copies | after Day 25 | One box in memory, and thousands on the screen: instancing.
#include "ofApp.h"

static const std::string VERT = R"(
uniform mat4 modelViewProjectionMatrix; uniform int many, firstCopy; uniform float time;
in vec4 position; in vec3 normal;
out vec3 N, paint;
float corner(ivec2 c) {                              // random, from 0 to 1, but always the same for the same place
    uint h = uint(c.x) * 73856093u ^ uint(c.y) * 19349663u;
    h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16;
    return float(h & 65535u) / 65535.0;
}
void main() {
    int i = firstCopy + gl_InstanceID;               // the only thing that is different from copy to copy
    int side = int(ceil(sqrt(float(many)) - 0.001)); // copies in a row
    ivec2 c = ivec2(i % side, i / side);             // this one's column and row
    float cell = 2.6 / float(side), r = corner(c), tall = 0.04 + 0.6 * pow(r, 6.0);   // mostly low, and a few towers
    if (time >= 0.0) tall = 0.1 + 0.08 * sin(3.0 * time + 12.0 * length((vec2(c) + 0.5) / float(side) - 0.5));
    vec3 size = vec3(0.7 * cell, tall, 0.7 * cell);
    vec3 middle = vec3((float(c.x) + 0.5) * cell - 1.3, 0.5 * tall - 0.4, (float(c.y) + 0.5) * cell - 1.3);
    N = normal;                                      // a box's sides still face the same way when it is stretched
    paint = mix(vec3(0.07, 0.22, 0.42), vec3(0.9, 0.42, 0.1), r);
    gl_Position = modelViewProjectionMatrix * vec4(middle + position.xyz * size, 1.0);
}
)";
static const std::string FRAG = R"(
uniform vec3 toLight; in vec3 N, paint; out vec4 outputColor;
void main() { outputColor = vec4(toSRGB(paint * (0.25 + 0.75 * max(dot(normalize(N), toLight), 0.0))), 1.0); }
)";

void ofApp::setup() {
    ofSetWindowTitle("36 many_copies");
    igme::background(30);
    ofSetVerticalSync(false);                        // otherwise the fps stops at the screen's own rate
    ofSetFrameRate(0);
    cam.setNearClip(0.1f);
    cam.setFarClip(50);
    cam.setDistance(3.2f);
    cam.orbitDeg(30, -35, 3.2f);
    igme::makeShader(shader, VERT, FRAG);
    box = igme::box(glm::vec3(1));
}

void ofApp::draw() {
    ofEnableDepthTest();
    cam.begin();
    shader.begin();
    shader.setUniform1i("many", many);
    shader.setUniform1i("firstCopy", 0);
    shader.setUniform1f("time", wave ? igme::now() : -1);
    shader.setUniform3f("toLight", igme::lightDir(35, 50));
    uint64_t start = ofGetElapsedTimeMicros();
    if (once) box.drawInstanced(OF_MESH_FILL, many);         // ask the card once, for all of them
    else
        for (int i = 0; i < many; i++) {                     // or ask it once for each
            shader.setUniform1i("firstCopy", i);
            box.draw();
        }
    askMs = ofLerp(askMs, (ofGetElapsedTimeMicros() - start) / 1000.f, 0.1f);
    shader.end();
    cam.end();
    ofDisableDepthTest();
    igme::hud("+ and -: copies, now " + ofToString(many) + "   i: ask the card " + (once ? "once for all" : "once for each")
              + "\nw: wave   drag: orbit\ntime to ask: " + igme::fmt(askMs, 3) + " ms   in memory: one box, " + ofToString(box.getNumVertices()) + " vertices");
}

void ofApp::keyPressed(int key) {
    if (key == '+' || key == '=') many = std::min(many * 2, 40000);
    if (key == '-') many = std::max(many / 2, 1);
    if (key == 'i') once = !once;
    if (key == 'w') wave = !wave;
}
