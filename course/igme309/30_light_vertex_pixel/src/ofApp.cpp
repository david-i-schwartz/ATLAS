// Example 30 -- light_vertex_pixel | Day 26 | The same light, worked out per triangle, per vertex, or per pixel.
#include "ofApp.h"

// Both shaders get this function, so the only difference is where it runs.
// It is Phong's recipe from 1975 ("Illumination for Computer Generated Pictures"): body light, and a shine that is
// strongest where a mirror would send the lamp to your eye.
static const std::string LIGHT = R"(
uniform vec3 toLight, eye, paint;
uniform float tightness;
vec3 light(vec3 N, vec3 at) {
    N = normalize(N);                                        // blended normals come out a bit short
    vec3 V = normalize(eye - at), R = reflect(-toLight, N);  // R: where a mirror sends the light
    float body = max(dot(N, toLight), 0.0);
    float shine = body > 0.0 ? pow(max(dot(R, V), 0.0), tightness) : 0.0;
    vec3 sky = mix(vec3(0.10, 0.08, 0.06), vec3(0.10, 0.14, 0.20), N.y * 0.5 + 0.5);
    return paint * (sky + 0.9 * body) + 0.5 * shine;
}
)";
static const std::string VERT = LIGHT + R"(
uniform mat4 modelMatrix, modelViewProjectionMatrix;
in vec4 position; in vec3 normal;
out vec3 at, N, cornerColor;
void main() {
    at = (modelMatrix * position).xyz;
    N = mat3(modelMatrix) * normal;
    cornerColor = light(N, at);                              // once for each vertex, and blended after
    gl_Position = modelViewProjectionMatrix * position;
}
)";
static const std::string FRAG = LIGHT + R"(
uniform int mode; uniform bool showNormals;
in vec3 at, N, cornerColor;
out vec4 outputColor;
void main() {
    vec3 n = normalize(N);
    if (mode == 1) n = normalize(cross(dFdx(at), dFdy(at))); // the same for the whole triangle
    vec3 c = mode == 2 ? cornerColor : light(n, at);         // once for each pixel, except in mode 2
    outputColor = vec4(showNormals ? n * 0.5 + 0.5 : toSRGB(c), 1.0);
}
)";

void ofApp::setup() {
    ofSetWindowTitle("30 light_vertex_pixel");
    igme::background(30);
    cam.setNearClip(0.1f);
    cam.setFarClip(50);
    cam.setDistance(3);
    igme::makeShader(shader, VERT, FRAG);
    build();
}

void ofApp::build() {
    shape = isRing ? igme::ring(0.75f, 0.35f, pieces, std::max(pieces / 2, 3)) : igme::ball(1, pieces, std::max(pieces / 2, 3));
}

void ofApp::draw() {
    ofEnableDepthTest();
    cam.begin();
    shader.begin();
    shader.setUniform3f("toLight", igme::lightDir(around, up));
    shader.setUniform3f("eye", cam.getPosition());
    shader.setUniform3f("paint", glm::vec3(0.58f, 0.07f, 0.04f));       // light, and not file numbers
    shader.setUniform1f("tightness", tightness);
    shader.setUniform1i("mode", mode);
    shader.setUniform1i("showNormals", showNormals);
    { igme::Push p; igme::rotateDeg(isRing ? 50.f : 15.f, { 1, 0, 0 }); shape.draw(); }
    shader.end();
    cam.end();
    ofDisableDepthTest();
    const char* names[] = { "", "once per triangle (flat)", "once per vertex (Gouraud)", "once per pixel (Phong)" };
    igme::hud("drag: orbit   1, 2, 3: work out the light " + std::string(names[mode]) + "\n+ and -: pieces around, now "
              + ofToString(pieces) + " (" + ofToString(shape.getNumVertices()) + " vertices)   [ and ]: tightness, now "
              + igme::fmt(tightness, 0) + "\narrows: move the light   s: shape   n: show normals");
}

void ofApp::keyPressed(int key) {
    if (key >= '1' && key <= '3') mode = key - '0';
    if (key == '+' || key == '=') { pieces = std::min(pieces * 2, 256); build(); }
    if (key == '-') { pieces = std::max(pieces / 2, 4); build(); }
    if (key == ']') tightness = std::min(tightness * 1.5f, 400.f);
    if (key == '[') tightness = std::max(tightness / 1.5f, 2.f);
    if (key == OF_KEY_LEFT) around -= 10;
    if (key == OF_KEY_RIGHT) around += 10;
    if (key == OF_KEY_UP) up = std::min(up + 10, 85.f);
    if (key == OF_KEY_DOWN) up = std::max(up - 10, -85.f);
    if (key == 's') { isRing = !isRing; build(); }
    if (key == 'n') showNormals = !showNormals;
}
