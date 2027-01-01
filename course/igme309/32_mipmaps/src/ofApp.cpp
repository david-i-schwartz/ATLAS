// Example 32 -- mipmaps | Day 27 | Far away, one pixel covers hundreds of texels. Which color should it get?
#include "ofApp.h"

static const std::string FRAG = R"(
uniform sampler2D picture; uniform float tiles, slide, side; uniform bool showCopy; uniform int filterKind;
in vec2 uv; out vec4 outputColor;
// How many texels does one pixel cover? Level 0 is one, 1 is two, 2 is four, and so on. The card does this by itself.
float level(vec2 t) {
    return clamp(log2(max(length(dFdx(t)), length(dFdy(t))) * side), 0.0, log2(side));
}
void main() {
    vec2 t = uv * vec2(tiles) + vec2(0.0, slide);
    vec3 c = texture(picture, t).rgb;
    if (showCopy) {
        float k = filterKind < 3 ? 0.0 : filterKind == 3 ? floor(level(t) + 0.5) : level(t);     // which copy, as a color
        c = 0.5 + 0.45 * cos(6.2832 * (k / 9.0 * 0.85 + vec3(0.0, 0.67, 0.33)));
    }
    outputColor = vec4(c, 1.0);
}
)";

void ofApp::setup() {
    ofSetWindowTitle("32 mipmaps");
    igme::background(120);
    ofDisableArbTex();                                  // mipmaps need the usual kind of texture
    cam.setNearClip(0.1f);
    cam.setFarClip(200);
    cam.setDistance(10);
    cam.orbitDeg(8, -7, 10);
    igme::makeShader(shader, igme::surfaceVert(), FRAG);

    floor.setMode(OF_PRIMITIVE_TRIANGLES);
    glm::vec3 corner[] = { {-60, -1, 8}, {60, -1, 8}, {60, -1, -112}, {-60, -1, -112} };
    glm::vec2 uv[] = { {0, 0}, {1, 0}, {1, 1}, {0, 1} };
    for (int i = 0; i < 4; i++) { floor.addVertex(corner[i]); floor.addNormal({ 0, 1, 0 }); floor.addTexCoord(uv[i]); }
    floor.addTriangle(0, 1, 2);
    floor.addTriangle(0, 2, 3);

    ofPixels p;                                         // 8 by 8 checks, with two colors
    p.allocate(256, 256, OF_PIXELS_RGB);
    for (int y = 0; y < 256; y++)
        for (int x = 0; x < 256; x++)
            p.setColor(x, y, (x / 32 + y / 32) % 2 ? ofColor(240, 235, 220) : ofColor(40, 70, 110));
    picture.setFromPixels(p);
    picture.getTexture().setTextureWrap(GL_REPEAT, GL_REPEAT);
    picture.getTexture().generateMipmap();              // 128, 64, 32, and so on, down to 1. All together, 1/3 more memory
    setFilter(1);
}

void ofApp::setFilter(int which) {
    filter = which;
    const int shrink[] = { GL_NEAREST, GL_LINEAR, GL_LINEAR_MIPMAP_NEAREST, GL_LINEAR_MIPMAP_LINEAR };
    picture.getTexture().setTextureMinMagFilter(shrink[which - 1], which == 1 ? GL_NEAREST : GL_LINEAR);
}

void ofApp::update() { if (moving) slide = ofWrap(slide + 0.15f * igme::dt(), 0, 1); }

void ofApp::draw() {
    ofEnableDepthTest();
    cam.begin();
    shader.begin();
    shader.setUniformTexture("picture", picture.getTexture(), 1);
    shader.setUniform1f("tiles", tiles);
    shader.setUniform1f("slide", slide);
    shader.setUniform1f("side", (float)picture.getWidth());
    shader.setUniform1i("showCopy", showCopy);
    shader.setUniform1i("filterKind", filter);
    floor.draw();
    shader.end();
    cam.end();
    ofDisableDepthTest();
    const char* names[] = { "", "the nearest texel", "blend 4 texels", "mipmaps, one copy", "mipmaps, blend 2 copies" };
    igme::hud("1 to 4: read the picture with " + std::string(names[filter]) + "\nSPACE: slide the floor   + and -: tiles, now "
              + igme::fmt(tiles, 0) + "   c: show which copy, as a color\nwatch the far edge while it slides");
}

void ofApp::keyPressed(int key) {
    if (key >= '1' && key <= '4') setFilter(key - '0');
    if (key == ' ') moving = !moving;
    if (key == '+' || key == '=') tiles = std::min(tiles + 10, 120.f);
    if (key == '-') tiles = std::max(tiles - 10, 10.f);
    if (key == 'c') showCopy = !showCopy;
}
