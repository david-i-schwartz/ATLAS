// Example 35 -- shadow_map | after Day 26 | Draw the scene from the light first, and keep only the distances.
// Lance Williams, "Casting Curved Shadows on Curved Surfaces", SIGGRAPH 1978. The soft edge is percentage-closer
// filtering: Reeves, Salesin, and Cook, "Rendering Antialiased Shadows with Depth Maps", SIGGRAPH 1987.
#include "ofApp.h"

// Pass 1. Where does each corner land in the light's picture? The depth buffer does the rest, so the color is not used.
static const std::string LIGHT_VERT = R"(
uniform mat4 modelMatrix, lightMatrix; in vec4 position;
void main() { gl_Position = lightMatrix * modelMatrix * position; }
)";
static const std::string LIGHT_FRAG = "out vec4 outputColor; void main() { outputColor = vec4(1.0); }\n";

// Pass 2. Each spot asks: is anything nearer to the light than I am, in my direction?
static const std::string FRAG = R"(
uniform sampler2D shadowMap; uniform mat4 lightMatrix;
uniform vec3 toLight, paint; uniform float bias; uniform bool soft;
in vec3 at, N; out vec4 outputColor;
float lit(vec3 spot) {                                       // 1 is in the light, and 0 is in the shadow
    if (!soft) return spot.z - bias <= texture(shadowMap, spot.xy).r ? 1.0 : 0.0;
    float sum = 0.0; vec2 one = 1.0 / vec2(textureSize(shadowMap, 0));
    for (int y = -1; y <= 1; y++)
        for (int x = -1; x <= 1; x++)                        // ask nine squares, and average the nine answers
            sum += spot.z - bias <= texture(shadowMap, spot.xy + vec2(x, y) * one).r ? 1.0 : 0.0;
    return sum / 9.0;
}
void main() {
    vec3 spot = (lightMatrix * vec4(at, 1.0)).xyz * 0.5 + 0.5;   // from -1..1 to 0..1. No divide: the light is far away
    float body = max(dot(normalize(N), toLight), 0.0);
    outputColor = vec4(toSRGB(paint * (0.18 + 0.82 * body * lit(spot))), 1.0);
}
)";
static const std::string MAP_FRAG = R"(
uniform sampler2D shadowMap; uniform vec3 corner;            // corner: x, y, and how wide
in vec2 pixel; out vec4 outputColor;
void main() {
    vec2 uv = (pixel - corner.xy) / corner.z;
    outputColor = vec4(vec3(texture(shadowMap, vec2(uv.x, 1.0 - uv.y)).r), 1.0);
}
)";

void ofApp::setup() {
    ofSetWindowTitle("35 shadow_map");
    igme::background(30);
    ofDisableArbTex();
    cam.setNearClip(0.1f);
    cam.setFarClip(50);
    cam.setDistance(5);
    cam.orbitDeg(20, -35, 5);
    igme::makeShader(fromLight, LIGHT_VERT, LIGHT_FRAG);
    igme::makeShader(shader, igme::surfaceVert(), FRAG);
    igme::makeShader(showMap, igme::flatVert(), MAP_FRAG);
    table = igme::box({ 3.2f, 0.1f, 3.2f });
    ball = igme::ball(0.4f);
    box = igme::box({ 0.5f, 1, 0.5f });
    ring = igme::ring(0.42f, 0.13f);
    setSize(1024);
}

void ofApp::setSize(int side) {
    size = side;
    ofFboSettings s;
    s.width = s.height = side;
    s.useDepth = true;
    s.depthStencilAsTexture = true;                          // so that pass 2 can read it
    s.depthStencilInternalFormat = GL_DEPTH_COMPONENT24;
    s.textureTarget = GL_TEXTURE_2D;
    s.minFilter = s.maxFilter = GL_NEAREST;
    map.allocate(s);
    map.getDepthTexture().setTextureMinMagFilter(GL_NEAREST, GL_NEAREST);
}

void ofApp::drawThings(ofShader& s, bool painted) {
    auto paint = [&](float r, float g, float b) { if (painted) s.setUniform3f("paint", glm::vec3(r, g, b)); };
    paint(0.55f, 0.50f, 0.42f);
    { igme::Push p; igme::translate(glm::vec3(0, -0.65f, 0)); table.draw(); }
    paint(0.62f, 0.09f, 0.05f);
    { igme::Push p; igme::translate(glm::vec3(-0.8f, -0.2f, 0.5f)); ball.draw(); }
    paint(0.07f, 0.26f, 0.50f);
    { igme::Push p; igme::translate(glm::vec3(0.5f, -0.1f, -0.5f)); igme::rotateDeg(25, { 0, 1, 0 }); box.draw(); }
    paint(0.75f, 0.45f, 0.06f);
    { igme::Push p; igme::translate(glm::vec3(0.1f, 0.75f, 0.5f)); igme::rotateDeg(50, { 1, 0, 0 }); ring.draw(); }
}

void ofApp::draw() {
    // The light's camera: far away, so its rays are parallel, and nothing shrinks with distance.
    glm::vec3 L = igme::lightDir(around, up);
    glm::mat4 lightMatrix = glm::ortho(-REACH, REACH, -REACH, REACH, 0.f, 2 * REACH)
                          * glm::lookAt(L * REACH, glm::vec3(0), glm::vec3(0, 1, 0));
    ofEnableDepthTest();
    map.begin();
    ofClear(0, 0, 0, 255);                                   // the depth buffer too
    fromLight.begin();
    fromLight.setUniformMatrix4f("lightMatrix", lightMatrix);
    drawThings(fromLight, false);
    fromLight.end();
    map.end();

    cam.begin();
    shader.begin();
    shader.setUniformTexture("shadowMap", map.getDepthTexture(), 1);
    shader.setUniformMatrix4f("lightMatrix", lightMatrix);
    shader.setUniform3f("toLight", L);
    shader.setUniform1f("bias", bias / (2 * REACH));         // the map runs from 0 to 1, over 2 REACH
    shader.setUniform1i("soft", soft);
    drawThings(shader, true);
    shader.end();
    cam.end();
    ofDisableDepthTest();

    float w = 200, x = 12, y = igme::height() - w - 12;
    showMap.begin();
    showMap.setUniformTexture("shadowMap", map.getDepthTexture(), 1);
    showMap.setUniform3f("corner", x, y, w);
    igme::rect(x, y, w, w);
    showMap.end();
    igme::hud("drag: orbit   arrows: move the light\n1 to 5: size of the map, now " + ofToString(size) + " by " + ofToString(size)
              + "   [ and ]: bias, now " + igme::fmt(bias, 3) + "   s: soft edge " + (soft ? "on" : "off")
              + "\nbottom left: what the light sees. Dark is near");
}

void ofApp::keyPressed(int key) {
    if (key >= '1' && key <= '5') setSize(128 << (key - '1'));      // 128, 256, 512, 1024, 2048
    if (key == ']') bias = std::min(bias + 0.01f, 0.5f);
    if (key == '[') bias = std::max(bias - 0.01f, 0.f);
    if (key == 's') soft = !soft;
    if (key == OF_KEY_LEFT) around -= 10;
    if (key == OF_KEY_RIGHT) around += 10;
    if (key == OF_KEY_UP) up = std::min(up + 10, 85.f);      // straight up would leave lookAt with no "up"
    if (key == OF_KEY_DOWN) up = std::max(up - 10, 15.f);
}
